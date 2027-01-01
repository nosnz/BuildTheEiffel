#include "KzLogik.h"
#include "KzTurm.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzHandFactoryQA,"Niete.HandFactoryQA",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzHandFactoryQA::RunTest(const FString&)
{
    using namespace Kz;
    auto Close=[](double A,double B){return FMath::Abs(A-B)<=1.e-7*FMath::Max(1.,FMath::Max(FMath::Abs(A),FMath::Abs(B)));};
    FKzStand Base;Base.Netz();Base.bKranFrei=true;Base.Zeug=(1<<ZeugZahl)-1;
    for(int32 I=0;I<6;++I)Base.Lager[I]=FKzZahl(I==0||I>3?10:4);
    // Exactly every tool against every work type, including assembly, ore and coal.
    for(int32 I=0;I<WerkZahl;++I){FKzStand Plain=Base;const FKzZahl R=Plain.Handgriff(I,0);TestTrue(FString::Printf(TEXT("Starter works at target %d"),I),R.M>0);
        for(int32 Z=0;Z<ZeugZahl;++Z){FKzStand S=Base;const FKzZahl Money=S.Geld,X=S.Handgriff(I,Z);const FString Label=FString::Printf(TEXT("Tool %d target %d"),Z,I);TestTrue(Label+TEXT(" yield"),X.M>0&&R.M>0&&Close(X.Num()/R.Num(),Zeug[Z].F[I<5?I:0]));TestTrue(Label+TEXT(" finite"),FMath::IsFinite(X.Num()));
            if(I==WMontage){TestTrue(Label+TEXT(" assembly credit"),Close((S.Teile-Base.Teile).Num(),X.Num())&&Close((S.Geld-Money).Num(),(X*S.Lohn()).Num()));}
            else {const int32 W=WareVon(I);TestTrue(Label+TEXT(" output stock"),Close((S.Lager[W]-Base.Lager[W]).Num(),X.Num()));for(int32 K=0;K<6;++K)if(Bedarf(I,K)>0)TestTrue(Label+TEXT(" ingredient debit"),Close((Base.Lager[K]-S.Lager[K]).Num(),X.Num()*Bedarf(I,K)));}
        }
    }
    FKzStand Guard;Guard.Netz();Guard.Lager[0]=FKzZahl(10);const double Gr=Guard.Griffe;
    TestTrue(TEXT("Locked hammer cannot work"),Guard.Handgriff(WNiete,1).M==0&&Guard.Griffe==Gr);
    TestTrue(TEXT("Bad tool and target rejected"),Guard.Handgriff(WNiete,-1).M==0&&Guard.Handgriff(WerkZahl,0).M==0&&Guard.Handgriff(-1,0).M==0&&Guard.Handgriff(WNiete,ZeugZahl).M==0&&Guard.Griffe==Gr);
    FKzStand Empty;Empty.Netz();const FKzZahl Money=Empty.Geld;TestTrue(TEXT("No ore/coal, no iron"),Empty.Handgriff(WOfen).M==0&&Empty.Lager[0].M==0);TestTrue(TEXT("No iron, no rivets"),Empty.Handgriff(WNiete).M==0&&Empty.Lager[1].M==0);TestTrue(TEXT("No parts, no montage revenue"),Empty.Handgriff(WMontage).M==0&&Close(Empty.Geld.Num(),Money.Num()));
    FKzStand Full=Base;Full.Lager[1]=Full.Platz()*2;const FKzZahl Iron=Full.Lager[0];TestTrue(TEXT("Full output blocks hand craft without spending iron"),Full.Arbeite(WNiete,FKzZahl(1)).M==0&&Close(Full.Lager[0].Num(),Iron.Num()));
    FKzStand F;F.Netz();F.Geld=FKzZahl(1e6);const int32 Of=21*BX+19,Pr=13*BX+12;TestFalse(TEXT("Progression locks furnace at start"),F.BaueM(WOfen,Of));F.Teile=FKzZahl(100);
    const FKzZahl G0=F.Geld,Cost=F.PreisNeu(WOfen);TestTrue(TEXT("Furnace buy debits exact price"),F.BaueM(WOfen,Of)&&Close((G0-F.Geld).Num(),Cost.Num()));TestFalse(TEXT("Overlapping machine rejected"),F.BaueM(WPlatte,Of));TestTrue(TEXT("Build press"),F.BaueM(WNiete,Pr));
    const int32 O=F.MaschineBei(Of),P=F.MaschineBei(Pr);TestTrue(TEXT("Machine indices distinct"),O>=1&&P>=1&&O!=P);if(O<1||P<1||O==P)return false;
    F.Lager[4]=FKzZahl(8);F.Lager[5]=FKzZahl(4);const FKzZahl Ore=F.Lager[4],Coal=F.Lager[5];TestTrue(TEXT("Manual furnace feeding"),F.Fuell(O));TestTrue(TEXT("Manual ore and coal conserved"),Close((F.Lager[4]+F.Masch[O].Ein[4]).Num(),Ore.Num())&&Close((F.Lager[5]+F.Masch[O].Ein[5]).Num(),Coal.Num()));
    F.Masch[O].Ein[4]=FKzZahl();F.Masch[O].Ein[5]=FKzZahl();F.Masch[O].Aus=FKzZahl(2);F.Masch[P].Ein[0]=FKzZahl();F.Masch[P].Aus=FKzZahl();
    TArray<int32> Route;TestFalse(TEXT("Path out-of-range start"),F.Weg(BX*BY+5,Pr,Route));TestFalse(TEXT("Path out-of-range end"),F.Weg(Of,BX*BY+5,Route));TestTrue(TEXT("Conveyor furnace to press"),F.BaueBand(Of,Pr));
    for(int32 I=0;I<180;++I)F.Fliess(.1);const double Stock=F.Masch[O].Aus.Num()+F.Masch[P].Ein[0].Num()+F.Masch[P].Aus.Num()*Bedarf(WNiete,0);
    TestTrue(TEXT("Conveyor actually moves iron into press"),F.Masch[O].Aus.Num()<2.&&F.Masch[P].Aus.M>0);TestTrue(TEXT("Conveyor and press conserve iron mass"),Close(Stock,2.));
    FKzStand Refund;Refund.Netz();Refund.Teile=FKzZahl(100);Refund.Geld=FKzZahl(1e6);const FKzZahl Before=Refund.Geld;TestTrue(TEXT("Place refund test furnace"),Refund.BaueM(WOfen,Of));const FKzZahl After=Refund.Geld;const int32 Oi=Refund.MaschineBei(Of);if(Oi>=1){Refund.Masch[Oi].Aus=FKzZahl(2);Refund.Masch[Oi].Ein[4]=FKzZahl(3);TestTrue(TEXT("Move machine without extra charge"),Refund.Schieb(Of,21*BX+15)&&Close(Refund.Geld.Num(),After.Num()));TestTrue(TEXT("Demolition refund and materials returned"),Refund.Reiss(21*BX+15)&&Close(Refund.Geld.Num(),Before.Num())&&Close(Refund.Lager[0].Num(),2.)&&Close(Refund.Lager[4].Num(),3.));}
    FKzStand Move;Move.Netz();Move.Geld=FKzZahl(10000);Move.Teile=FKzZahl(100);Move.Lager[0]=FKzZahl(7);const FKzZahl Cash=Move.Geld;
    FString OldText=Move.Packen();const int32 Start=OldText.Find(TEXT("WerkZellen ")),End=OldText.Find(TEXT("Ende "));if(Start>=0&&End>Start){FString Prefix=OldText.Left(Start)+OldText.Mid(OldText.Find(TEXT("\n"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start)+1,End-OldText.Find(TEXT("\n"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start)-1);OldText=Prefix+FString::Printf(TEXT("Ende %u\n"),FCrc::StrCrc32(*Prefix));FKzStand Legacy;TestTrue(TEXT("Existing 1.14 snapshot without station fields loads"),Legacy.Laden(OldText)&&Legacy.WerkZelle[0]==FKzStand::WerkZelle0&&Legacy.WerkZelle[1]==FKzStand::WerkZelle1);}
    const int32 OldForge=Move.WerkZelle[0],OldBench=Move.WerkZelle[1],NewForge=10*BX+16,NewBench=32*BX+15;
    TestTrue(TEXT("Default workshop coordinates preserved"), Move.AktOrt(0)==FVector(114,-16,0)&&Move.AktOrt(1)==FVector(114,16,0));
    TestTrue(TEXT("Move forge and workbench for free"),Move.Schieb(OldForge,NewForge)&&Move.Schieb(OldBench,NewBench)&&Close(Move.Geld.Num(),Cash.Num())&&Close(Move.Lager[0].Num(),7));
    TestTrue(TEXT("Moved anchors map all bench recipes"),Move.AktOrt(1)==Move.AktOrt(2)&&Move.AktOrt(2)==Move.AktOrt(3)&&Move.AktOrt(0)==FVector(ZellOrt(NewForge),0));
    TestTrue(TEXT("Old footprint released and new footprint reserved"),!Move.Gesperrt(OldForge%BX,OldForge/BX)&&Move.Gesperrt(NewForge%BX,NewForge/BX)&&!Move.PasstM(WOfen,NewForge));
    TestFalse(TEXT("Station cannot overlap other station"),Move.Schieb(NewForge,NewBench));TestFalse(TEXT("Station cannot overlap fixed ramp"),Move.Schieb(NewForge,4*BX+AderX));TestFalse(TEXT("Station cannot straddle grid"),Move.Schieb(NewForge,0));
    TestTrue(TEXT("Old station site now buildable"),Move.BaueM(WOfen,OldForge));const int32 Auto=Move.MaschineBei(OldForge);TestTrue(TEXT("Automatic furnace remains relocatable"),Auto>0&&Move.Schieb(OldForge,21*BX+17));
    TestTrue(TEXT("Compatible machine belt can be built"),Move.BaueM(WNiete,21*BX+11)&&Move.BaueBand(21*BX+17,21*BX+11));TestFalse(TEXT("Incompatible reverse recipe prevented"),Move.BaueBand(21*BX+11,21*BX+17));
    FKzStand Loaded;TestTrue(TEXT("Relocation save and network snapshot round trip"),Loaded.Laden(Move.Packen())&&Loaded.WerkZelle[0]==NewForge&&Loaded.WerkZelle[1]==NewBench&&Loaded.NetzNr==Move.NetzNr&&Loaded.Linien.Num()==Move.Linien.Num());
    FKzStand Tower;Tower.Netz();Tower.Teile=Tower.Soll();Tower.Abschnitt=10;Tower.bHalt=true;Tower.Gesetzt=FKzTurm::Get().Teile.Num()-1;const FKzZahl TMoney=Tower.Geld;TestFalse(TEXT("Cannot open tower without final module"),Tower.Schneide(1));TestTrue(TEXT("Incomplete opening gives no money"),Close(Tower.Geld.Num(),TMoney.Num()));++Tower.Gesetzt;const FKzZahl Bonus=Tower.FeierLohn();TestTrue(TEXT("Ribbon opens completed tower once"),Tower.Schneide(1)&&Tower.bSchnitt&&Close((Tower.Geld-TMoney).Num(),Bonus.Num()));TestFalse(TEXT("Double ribbon reward blocked"),Tower.Schneide(1));Tower.bHalt=false;TestTrue(TEXT("Next tower resets completion state"),(Tower.Pruefe()&2)&&Tower.Turm==1&&Tower.Gesetzt==0&&Tower.Teile.M==0&&!Tower.bSchnitt);
    UE_LOG(LogTemp,Display,TEXT("KZ HAND FACTORY QA 49 tool-target combinations, crafting, stock conservation, valid/invalid paths, refunds and opening tested"));return true;
}
#endif
