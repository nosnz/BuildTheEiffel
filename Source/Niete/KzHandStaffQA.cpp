#include "KzLogik.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzHandStaffQA,"Niete.HandStaff",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzHandStaffQA::RunTest(const FString&)
{
    using namespace Kz;
    FKzStand S;S.Netz();S.Geld=FKzZahl(2000);
    TestFalse("Reject out-of-order hire",S.HandStaffHire(1));TestTrue("Hire first staffer",S.HandStaffHire(0));TestTrue("First price charged exactly",FMath::IsNearlyEqual(S.Geld.Num(),1400.,1e-8));
    TestFalse("Duplicate old slot rejected",S.HandStaffHire(0));TestTrue("Hire second staffer",S.HandStaffHire(1));TestTrue("Second price charged once",FMath::IsNearlyEqual(S.Geld.Num(),500.,1e-8));
    TestFalse("Third hire requires funds",S.HandStaffHire(2));TestFalse("Reject unknown recipe",S.HandStaffAssign(0,999));
    TestTrue("Assign furnace",S.HandStaffAssign(0,WOfen));TestTrue("Two workers per furnace",S.HandStaffAssign(1,WOfen));TestTrue("Assign workbench",S.HandStaffAssign(1,WNiete));
    TestTrue("Multiple staffers at same bench",S.HandStaffAssign(0,WPlatte));TestTrue("Reassign furnace",S.HandStaffAssign(0,WOfen));
    TestTrue("Unassign second for isolated furnace check",S.HandStaffAssign(1,-1));
    S.Lager[4]=FKzZahl(10);S.Lager[5]=FKzZahl(10);S.Lager[0]=FKzZahl();S.Griffe=12;S.Schwung=.8;S.HandRausch=4;
    S.HandStaffTick(2.5f);const double Iron=S.Lager[0].Num();
    TestTrue("Furnace makes real iron",Iron>0);
    TestTrue("Exact ore consumption",FMath::IsNearlyEqual(10-S.Lager[4].Num(),Iron*Bedarf(WOfen,4),1e-8));
    TestTrue("Exact coal consumption",FMath::IsNearlyEqual(10-S.Lager[5].Num(),Iron*Bedarf(WOfen,5),1e-8));
    TestEqual("No player Griffe credit",S.Griffe,12.);TestEqual("No combo alteration",S.Schwung,.8);TestEqual("No golden boost alteration",S.HandRausch,4.);
    TestEqual("Worker status successful",S.HandStaffStatus[0],1);TestTrue("Worker pulse issued",S.HandStaffPulse[0]>0);
    S.Lager[4]=FKzZahl();const double IronOld=S.Lager[0].Num();S.HandStaffTick(2.5f);TestEqual("No ore means no more iron",S.Lager[0].Num(),IronOld);TestEqual("Blocked status",S.HandStaffStatus[0],2);
    for(int32 Job:{WNiete,WPlatte,WTraeger})
    {
        FKzStand A=S;A.HandStaffAssign(0,-1);A.HandStaffAssign(1,Job);A.Lager[0]=FKzZahl(10);for(int32 I=1;I<4;++I)A.Lager[I]=FKzZahl();
        A.HandStaffTick(2.5f);const double Made=A.Lager[Job].Num();TestTrue("Workbench makes selected component",Made>0);
        TestTrue("Selected recipe consumes exactly required iron",FMath::IsNearlyEqual(10-A.Lager[0].Num(),Made*Bedarf(Job,0),1e-8));
        for(int32 I=1;I<4;++I)if(I!=Job)TestEqual("No wrong workbench output",A.Lager[I].M,0.);
    }
    FKzStand Full=S;Full.HandStaffAssign(0,-1);Full.HandStaffAssign(1,WNiete);Full.Lager[0]=FKzZahl(10);Full.Lager[1]=Full.Platz();
    Full.HandStaffTick(2.5f);TestEqual("Output full stops input consumption",Full.Lager[0].Num(),10.);TestEqual("Storage full status",Full.HandStaffStatus[1],3);
    S.HandStaffAssign(1,WTraeger);const int32 Original=S.HandStaffJob[1];S.WerkDreh[1]=2;
    TestEqual("Rotated station keeps its assignment",S.HandStaffJob[1],Original);
    FKzStand Disk;TestTrue("Staff save loads",Disk.Laden(S.Packen()));TestEqual("Staff count saved",Disk.HandStaffCount,2);TestEqual("Job saved",Disk.HandStaffJob[1],(int32)WTraeger);
    FKzStand Guest;TestTrue("Staff snapshot loads",Guest.Laden(S.Packen(nullptr,true),true));Guest.bSpiegel=true;
    TestFalse("Guest logic cannot hire",Guest.HandStaffHire(2));TestFalse("Guest logic cannot directly assign",Guest.HandStaffAssign(0,-1));const double GuestIron=Guest.Lager[0].Num();Guest.HandStaffTick(10);TestEqual("Guest never crafts independently",Guest.Lager[0].Num(),GuestIron);
    return true;
}
#endif
