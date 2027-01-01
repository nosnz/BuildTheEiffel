// Read-only real-save migration QA. Supply copies in a unique dedicated QA user directory.
#include "KzLogik.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzLegacyReal118QA,"Niete.LegacyReal118",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzLegacyReal118QA::RunTest(const FString&)
{
    FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());FPaths::NormalizeDirectoryName(Dir);
    if(!Dir.Contains(TEXT("/LumenQA/"))&&!Dir.Contains(TEXT("/QA118-20261229/"))){AddError(TEXT("LegacyReal118 requires a dedicated LumenQA or QA118-20261229 userdir containing read-only copied Spielstaende"));return false;}
    auto Equal=[](const FKzZahl& A,const FKzZahl& B){return A.M==B.M&&A.E==B.E;};
    bool OK=true;
    for(int32 Slot=1;Slot<=2;++Slot)
    {
        const FString File=Dir/TEXT("Spielstaende")/FString::Printf(TEXT("Turm%d.txt"),Slot);
        FString Raw;bool Has=FFileHelper::LoadFileToString(Raw,*File);
        OK&=TestTrue(FString::Printf(TEXT("Slot %d copied file readable"),Slot),Has);if(!Has)continue;
        OK&=TestFalse(TEXT("Real legacy save contains no 1.18 parcel metadata"),Raw.Contains(TEXT("\nMinePlots ")));
        FKzStand A;if(!TestTrue(TEXT("Real legacy file parses"),A.Laden(Raw))){OK=false;continue;}
        OK&=TestTrue(TEXT("One free original parcel, no newly hired staff"),A.MinePlotActive==1&&A.MinePlotCount==1&&A.HandStaffCount==0&&A.HandStaffJob[0]==-1&&A.HandStaffJob[1]==-1);
        FKzStand B;if(!TestTrue(TEXT("Migrated pack parses again"),B.Laden(A.Packen()))){OK=false;continue;}
        bool Core=Equal(A.Geld,B.Geld)&&Equal(A.Teile,B.Teile)&&A.Turm==B.Turm&&A.Abschnitt==B.Abschnitt&&A.Gesetzt==B.Gesetzt&&A.Zeug==B.Zeug&&A.Tut==B.Tut;
        for(int32 I=0;I<Kz::SkillCount;++I)Core&=A.SkillRanks[I]==B.SkillRanks[I];
        for(int32 I=0;I<Kz::GeraetZahl;++I)Core&=A.Ger[I]==B.Ger[I];
        for(int32 I=0;I<Kz::WerkZahl;++I)Core&=A.L[I]==B.L[I];
        for(int32 I=0;I<2;++I)Core&=A.Train[I]==B.Train[I]&&A.TrainXP[I]==B.TrainXP[I]&&A.WerkZelle[I]==B.WerkZelle[I]&&A.WerkDreh[I]==B.WerkDreh[I];
        OK&=TestTrue(TEXT("Money progression skills equipment and hand station placement unchanged"),Core);
        bool Stock=true;for(int32 I=0;I<6;++I)Stock&=Equal(A.Lager[I],B.Lager[I]);
        for(int32 I=0;I<2;++I){Stock&=Equal(A.KorbSicherung[I],B.KorbSicherung[I]);for(int32 J=0;J<2;++J)Stock&=Equal(A.Fuhre[I][J],B.Fuhre[I][J]);}
        bool Machines=A.Masch.Num()==B.Masch.Num();for(int32 I=0;Machines&&I<A.Masch.Num();++I){const auto& X=A.Masch[I];const auto& Y=B.Masch[I];Machines&=X.T==Y.T&&X.L==Y.L&&X.X==Y.X&&X.Y==Y.Y&&X.Dreh==Y.Dreh&&Equal(X.Aus,Y.Aus);for(int32 J=0;J<6;++J)Machines&=Equal(X.Ein[J],Y.Ein[J]);}
        OK&=TestTrue(TEXT("Stock basket truck and machine buffers exact"),Stock&&Machines);
        const FString Before=A.MinePlotCapture();
        OK&=TestTrue(TEXT("Terrain, deposits, mine lights and freight unchanged"),!Before.IsEmpty()&&B.MinePlotCapture()==Before&&A.GSaat==B.GSaat&&A.MineAirHash()==B.MineAirHash()&&A.GartenRest()==B.GartenRest());
        B.Geld=B.Geld+B.MinePlotPrice();const FKzZahl Cash=B.Geld,Price=B.MinePlotPrice();
        if(TestTrue(TEXT("Buy second parcel using in-memory test cash"),B.MinePlotSelect(2,true))){
            const auto New=B.MinePlotCapture();OK&=TestTrue(TEXT("Archive original exactly and debit only price"),B.MinePlotArchive[0]==Before&&Equal(B.Geld,Cash-Price));
            OK&=TestTrue(TEXT("Return to exact first parcel, no extra charge"),B.MinePlotSelect(1,false)&&B.MinePlotCapture()==Before&&B.MinePlotArchive[1]==New&&Equal(B.Geld,Cash-Price));
            FKzStand R;OK&=TestTrue(TEXT("In-memory two-parcel save round trip preserves both"),R.Laden(B.Packen())&&R.MinePlotCapture()==Before&&R.MinePlotArchive[1]==New);
        }else OK=false;
        FString After;OK&=TestTrue(TEXT("Original copied legacy file remains byte-identical text"),FFileHelper::LoadFileToString(After,*File)&&After==Raw);
    }
    return OK;
}
#endif
