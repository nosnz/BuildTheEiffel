#include "KzLogik.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzMineWorkerAssignmentsQA,"Niete.MineWorkerAssignments",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzMineWorkerAssignmentsQA::RunTest(const FString&)
{
    using namespace Kz;
    FKzStand A; A.GartenNeu(4); A.Netz();
    TestFalse("Cannot assign unhired worker",A.MineWorkerSet(0,1));
    A.SkillRanks[SKMineWorkers]=5;
    for(int32 I=0;I<5;++I)TestEqual("Default both",A.MineWorkerModes[I],0);
    TestFalse("Reject negative slot",A.MineWorkerSet(-1,1));
    TestFalse("Reject too large slot",A.MineWorkerSet(5,1));
    TestFalse("Reject invalid mode",A.MineWorkerSet(0,3));
    const int32 Modes[5]={0,1,2,1,2};
    for(int32 I=0;I<5;++I)TestTrue("Assign individually",A.MineWorkerSet(I,Modes[I]));
    int32 Targets[5];A.MineWorkerTargets(Targets);
    for(int32 I=0;I<5;++I){
        TestEqual("Visual and production target agree",A.MineWorkerTarget(I),Targets[I]);
        if(!TestTrue("Worker target exists",A.Knollen.IsValidIndex(Targets[I])))return false;
        if(Modes[I])TestEqual("Worker never targets wrong material",(int32)A.Knollen[Targets[I]].W,Modes[I]-1);
        for(int32 J=0;J<I;++J)TestTrue("Reserve separate deposits when available",Targets[I]!=Targets[J]);
    }
    FKzStand B=A;B.SkillRanks[SKMineWorkers]=1;B.MineWorkerSet(0,1);B.MineAutomationTick(2.5f);
    TestTrue("Ore worker extracts actual ore",B.Fuhre[1][0].M>0);
    TestEqual("Ore worker never produces coal",B.Fuhre[1][1].M,0.);
    FKzStand C=A;C.SkillRanks[SKMineWorkers]=1;C.MineWorkerSet(0,2);C.MineAutomationTick(2.5f);
    TestTrue("Coal worker extracts actual coal",C.Fuhre[1][1].M>0);
    TestEqual("Coal worker never produces ore",C.Fuhre[1][0].M,0.);
    for(FKzKnolle& K:C.Knollen)if(K.W==1)K.N=0;
    TestEqual("Worker idles instead of switching material",C.MineWorkerTarget(0),-1);
    const double Ore=C.Fuhre[1][0].M;C.MineAutomationTick(2.5f);
    TestEqual("No coal deposits does not generate ore",C.Fuhre[1][0].M,Ore);
    FKzStand Loaded;TestTrue("Worker assignment survives save/load or multiplayer snapshot",Loaded.Laden(A.Packen()));
    for(int32 I=0;I<5;++I)TestEqual("Assignment persists",Loaded.MineWorkerModes[I],Modes[I]);
    Loaded.bSpiegel=true;const FString Snapshot=Loaded.Packen();Loaded.MineAutomationTick(10);
    TestEqual("Guest never mines independently",Loaded.Packen(),Snapshot);
    FString Old=A.Packen();const int32 Start=Old.Find(TEXT("MineWorkerModes "));const int32 End=Old.Find(TEXT("\n"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
    if(!TestTrue("Assignment line present",Start>=0&&End>Start))return false;
    Old.RemoveAt(Start,End-Start+1);Old=Old.Left(Old.Find(TEXT("Ende "),ESearchCase::CaseSensitive,ESearchDir::FromEnd));Old+=FString::Printf(TEXT("Ende %u\n"),FCrc::StrCrc32(*Old));
    FKzStand Legacy;TestTrue("Old saves remain valid",Legacy.Laden(Old));
    for(int32 I=0;I<5;++I)TestEqual("Old save workers default both",Legacy.MineWorkerModes[I],0);
    return true;
}
#endif
