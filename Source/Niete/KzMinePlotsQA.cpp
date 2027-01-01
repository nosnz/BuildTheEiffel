#include "KzLogik.h"
#include "KzWelt.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzMinePlotsQA,"Niete.MinePlots",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzMinePlotsQA::RunTest(const FString&)
{
    using namespace Kz;
    FKzStand A;A.GartenNeu(4);A.Netz();A.Geld=FKzZahl(100000);A.Ger[GLampe]=2;A.Ger[GFrachtLift]=1;
    const FVector Origin=AKzWelt::MineO();
    const int32 Col=A.MineColumn(0,0);A.MineAir.Add(Col,{FIntPoint(0,4),FIntPoint(8,12)});
    A.Tief[20*GN+20]=7;A.Knollen[0].N--;A.Knollen[0].Z=-.986f;
    A.MinenLampen.Add(Origin+FVector(0,0,-2));A.MinenLampen.Add(FVector(100,0,0));
    A.Fracht[0]=FKzZahl(.4567);A.Fracht[1]=FKzZahl(.2345);A.FrachtOrt=Origin+FVector(.25,.25,-2);A.FrachtBasis=Origin+FVector(8.7,-6,0);
    A.FrachtPhase=FKzStand::FrachtHoch;A.FrachtDauer=2.2f;A.FrachtRest=1.1f;A.bFrachtAutoMine=false;
    A.Fuhre[1][0]=FKzZahl(.1122);A.Lager[5]=FKzZahl(8.9);A.KorbSicherung[1]=FKzZahl(.27);
    const FString P1=A.MinePlotCapture();const FKzZahl Cash=A.Geld,Price=A.MinePlotPrice(),Pickup=A.Fuhre[1][0],Coal=A.Lager[5];
    if(!TestTrue("Purchase next independent plot",A.MinePlotSelect(2,true)))return false;
    TestEqual("One additional parcel",A.MinePlotCount,2);TestEqual("New active parcel",A.MinePlotActive,2);
    TestTrue("Only exact price deducted",FMath::IsNearlyEqual(A.Geld.Num(),(Cash-Price).Num(),.00001));
    TestEqual("Old plot archived byte-for-byte",A.MinePlotArchive[0],P1);
    TestTrue("Virgin new seed and terrain",A.GSaat!=4&&!A.MineVoxelMode());
    TestEqual("Construction lamp remains in place",A.MinenLampen.Num(),1);
    TestEqual("Inactive mine lamp still consumes purchased capacity",A.MinePlotLampTotal(),2);
    TestEqual("Cargo belongs to prior parcel, not duplicated in new",A.Fracht[0].M,0.);
    TestEqual("Pickup inventory is global and unchanged",A.Fuhre[1][0].Num(),Pickup.Num());
    TestEqual("Central stock remains untouched",A.Lager[5].Num(),Coal.Num());
    const double Cash2=A.Geld.Num();TestFalse("Duplicate purchase cannot charge again",A.MinePlotSelect(2,true));
    TestEqual("Duplicate purchase leaves money",A.Geld.Num(),Cash2);
    A.Grabe(1,1,0);A.Knollen[2].N--;const FString P2=A.MinePlotCapture();
    if(!TestTrue("Revisit first parcel for free",A.MinePlotSelect(1,false)))return false;
    TestEqual("Revisited parcel exact terrain/deposits/lamps/freight",A.MinePlotCapture(),P1);
    TestEqual("Other parcel archived",A.MinePlotArchive[1],P2);
    TestEqual("Revisit costs nothing",A.Geld.Num(),Cash2);
    TestEqual("Shared vehicle stock not copied or lost",A.Fuhre[1][0].Num(),Pickup.Num());
    TestTrue("Exact freight cargo reappears",FMath::IsNearlyEqual(A.Fracht[0].Num(),.4567,1e-10));
    TestEqual("Original freight phase",A.FrachtPhase,(int32)FKzStand::FrachtHoch);
    FKzStand Disk;TestTrue("Multi-plot disk save loads",Disk.Laden(A.Packen()));TestEqual("Disk active id",Disk.MinePlotActive,1);
    TestEqual("Disk active parcel exact",Disk.MinePlotCapture(),P1);TestEqual("Disk archive exact",Disk.MinePlotArchive[1],P2);
    TestTrue("Disk can revisit second parcel",Disk.MinePlotSelect(2,false));TestEqual("Second plot unchanged after loading",Disk.MinePlotCapture(),P2);
    FKzStand Guest;const FString Net=A.Packen(nullptr,true);
    TestFalse("Network omits inactive records",Net.Contains(TEXT("MinePlotArchive ")));
    TestTrue("Network metadata/active terrain load",Guest.Laden(Net,true));Guest.bSpiegel=true;
    TestEqual("Guest sees owned parcel count",Guest.MinePlotCount,2);TestEqual("Guest sees active parcel",Guest.MinePlotActive,1);
    TestEqual("Guest active air hash",Guest.MineAirHash(),A.MineAirHash());TestEqual("Guest exact active deposit Z",Guest.Knollen[0].Z,A.Knollen[0].Z);
    TestFalse("Guest cannot purchase or replace authority plot",Guest.MinePlotSelect(3,true));
    TestFalse("Guest cannot restore inactive plot",Guest.MinePlotSelect(2,false));
    FKzStand Broken=A;Broken.MinePlotArchive[1]=TEXT("broken");const FString Before=Broken.MinePlotCapture();const double BeforeGeld=Broken.Geld.Num();
    TestFalse("Malformed archive refuses switch",Broken.MinePlotSelect(2,false));TestEqual("Corrupt switch leaves active parcel",Broken.MinePlotCapture(),Before);TestEqual("Corrupt switch leaves funds",Broken.Geld.Num(),BeforeGeld);
    FKzStand Empty;Empty.GartenNeu(7);for(FKzKnolle& K:Empty.Knollen)K.N=0;const FString Exhausted=Empty.MinePlotCapture();Empty.Fahre(true);Empty.Fahre(false);Empty.Fahre(true);Empty.bFrachtAutoMine=false;
    TestEqual("Leaving and returning never refills depleted parcel",Empty.MinePlotCapture(),Exhausted);
    Empty.Geld=FKzZahl();TestFalse("No money no purchase",Empty.MinePlotSelect(2,true));TestEqual("Rejected purchase leaves exhausted record",Empty.MinePlotCapture(),Exhausted);
    // Migrate old NIETE 1 saves that predate parcels without inventing purchased land.
    FKzStand LegacySource;LegacySource.GartenNeu(21);LegacySource.Netz();LegacySource.Knollen[0].N--;
    FString Old;TArray<FString> Lines;LegacySource.Packen().ParseIntoArrayLines(Lines);
    for(const FString& L:Lines)if(!L.StartsWith(TEXT("MinePlot"))&&!L.StartsWith(TEXT("HandStaff"))&&!L.StartsWith(TEXT("Ende ")))Old+=L+TEXT("\n");
    Old+=FString::Printf(TEXT("Ende %u\n"),FCrc::StrCrc32(*Old));FKzStand Legacy;TestTrue("Legacy old save valid",Legacy.Laden(Old));
    TestEqual("Legacy free first parcel",Legacy.MinePlotCount,1);TestEqual("Legacy seed retained",Legacy.GSaat,21);
    TestEqual("Legacy deposit progress stays",Legacy.GartenRest(),LegacySource.GartenRest());
    return true;
}
#endif
