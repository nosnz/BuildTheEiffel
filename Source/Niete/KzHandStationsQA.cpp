#include "KzLogik.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzHandStationsQA,"Niete.HandStations",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzHandStationsQA::RunTest(const FString&)
{
    using namespace Kz;
    FKzStand S;S.Netz();S.Geld=FKzZahl();
    const int32 F=S.WerkZelle[0],B=S.WerkZelle[1];
    TestTrue("Remove starter bench",S.ReissHandWerk(1));TestTrue("Remove starter forge",S.ReissHandWerk(0));TestEqual("No starter demolition windfall",S.Geld.Num(),0.);
    TestFalse("No free manual recipe without workbench",S.Handgriff(WNiete).M>0);
    FKzStand Empty;TestTrue("Absent stations save/load",Empty.Laden(S.Packen()));TestFalse("Absent forge persisted",Empty.HatHandWerk(0));TestFalse("Absent workbench persisted",Empty.HatHandWerk(1));
    TestTrue("Free starter rebuild",S.BaueHandWerk(0,F,2));TestTrue("Free bench rebuild",S.BaueHandWerk(1,B,1));TestEqual("Starter can be replaced without money",S.Geld.Num(),0.);
    S.Geld=FKzZahl(100000);const int32 Extra=29*BX+16;TestFalse("Cannot overlap starter",S.BaueHandWerk(1,B,0));TestFalse("Cannot build outside grid",S.BaueHandWerk(1,-99,0));
    const double Cash=S.Geld.Num();TestTrue("Build extra bench",S.BaueHandWerk(1,Extra,3));TestEqual("Extra bench costs exactly 350",S.Geld.Num(),Cash-350.);
    for(int32 I=0;I<4;++I)TestTrue("Hire additional staff",S.HandStaffHire(I));
    for(int32 I=0;I<3;++I)TestTrue("Assign three workers at same bench",S.HandStaffAssign(I,FKzStand::HandStaffCode(1,WNiete)));
    TestFalse("Reject fourth at same bench",S.HandStaffAssign(3,FKzStand::HandStaffCode(1,WNiete)));TestFalse("Reject wrong recipe",S.HandStaffAssign(3,FKzStand::HandStaffCode(3,WOfen)));
    TestTrue("Fourth assigned to separate bench",S.HandStaffAssign(3,FKzStand::HandStaffCode(3,WNiete)));
    S.Lager[0]=S.Platz()*.5;S.Lager[1]=FKzZahl();const double Iron=S.Lager[0].Num();S.HandStaffTick(2.5f);
    TestTrue("Multiple staff produce real stock",S.Lager[1].Num()>0);TestTrue("No phantom resource production",FMath::IsNearlyEqual(Iron-S.Lager[0].Num(),S.Lager[1].Num()*Bedarf(WNiete,0),1e-8));for(int32 I=0;I<4;++I)TestEqual("All four workers actually processed",S.HandStaffStatus[I],1);
    FKzStand Disk;TestTrue("Physical stations and hires roundtrip",Disk.Laden(S.Packen()));TestEqual("Extra cell roundtrip",Disk.WerkZelle[3],Extra);TestEqual("Extra rotation roundtrip",Disk.WerkDreh[3],3);TestEqual("Worker location roundtrip",Disk.HandStaffPlace[3],3);TestEqual("Same bench staff persisted",Disk.HandStaffAt(1),3);
    FKzStand Guest;TestTrue("Network snapshot physical assignment",Guest.Laden(S.Packen(nullptr,true),true));Guest.bSpiegel=true;TestEqual("Guest sees extra bench",Guest.WerkZelle[3],Extra);TestEqual("Guest sees third worker same bench",Guest.HandStaffPlace[2],1);TestFalse("Guest cannot independently assign",Guest.HandStaffAssign(2,-1));
    TestTrue("Move and rotate extra bench",S.Schieb(Extra,Extra-2,2));TestEqual("Move keeps staff on actual bench",S.HandStaffPlace[3],3);TestEqual("Extra rotation changed",S.WerkDreh[3],2);
    const double Before=S.Geld.Num();TestTrue("Tear down extra bench",S.ReissHandWerk(3));TestEqual("Demolition refunds exact build cost",S.Geld.Num(),Before+350.);TestEqual("Worker retained but unassigned",S.HandStaffCount,4);TestEqual("Worker no longer crafts there",S.HandStaffJob[3],-1);TestEqual("Worker physical station cleared",S.HandStaffPlace[3],-1);
    TestTrue("Reassign freed worker",S.HandStaffAssign(3,FKzStand::HandStaffCode(0,WOfen)));TestTrue("Final validated state",S.HandStaffValidate()&&S.HandWerkValid());
    return true;
}
#endif
