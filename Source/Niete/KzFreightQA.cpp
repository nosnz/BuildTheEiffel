#include "KzLogik.h"
#include "KzWelt.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzFreightRideQA,"Niete.FreightRide",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzFreightRideQA::RunTest(const FString&)
{
    using namespace Kz;
    const FVector M=AKzWelt::MineO(), P=M+FVector(.24,.24,-4);
    FKzStand S;S.GartenNeu(4);S.Netz();S.Ger[GFrachtLift]=1;
    const int32 C=S.MineColumn(.24,.24),W=FKzStand::MineWidthCells;
    for(int32 J=-4;J<=4;++J)for(int32 I=-4;I<=4;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});
    FKzZahl Korb[2]={S.KorbMax()*.25,S.KorbMax()*.25};
    const double Last=(Korb[0]+Korb[1]).Num();
    const auto Gesamt=[&](const FKzStand& Q){return (Q.Fracht[0]+Q.Fracht[1]+Q.Fuhre[1][0]+Q.Fuhre[1][1]+Korb[0]+Korb[1]).Num();};
    const auto Eq=[&](double A,double B){return FMath::IsNearlyEqual(A,B,1e-8);};
    TestTrue("Cannot load without a cage arrival",S.FrachtLaden(Korb,P).M==0&&Eq(Gesamt(S),Last));
    TestTrue("H calls empty cage",S.FrachtRufen(P)&&S.FrachtPhase==FKzStand::FrachtRunter&&Eq(S.FrachtKorbZ(),.25));
    TestTrue("Calls are distinct from loading",!S.FrachtRufen(P)&&S.FrachtLaden(Korb,P).M==0&&(S.Fracht[0]+S.Fracht[1]).M==0&&Eq(Gesamt(S),Last));
    S.FrachtTick(S.FrachtDauer*.35f);
    TestTrue("Visible descent, no cargo transfer",S.FrachtKorbZ()<.25&&S.FrachtKorbZ()>S.FrachtOrt.Z&&Eq((Korb[0]+Korb[1]).Num(),Last));
    FKzStand Down;TestTrue("Save/load mid descent",Down.Laden(S.Packen())&&Down.FrachtPhase==FKzStand::FrachtRunter&&Eq(Down.FrachtRest,S.FrachtRest));
    const FVector L=S.FrachtOrt-M;
    const int32 Target=S.MineColumn(L.X,L.Y);
    const auto Original=S.MineAir[Target];S.MineAir[Target]={FIntPoint(2,8)};
    const float Halt=S.FrachtKorbZ(),Left=S.FrachtRest;
    S.FrachtTick(1.f);TestTrue("Blocked cage holds exact height/time",S.FrachtBlockiert()&&Eq(Halt,S.FrachtKorbZ())&&Eq(Left,S.FrachtRest));
    S.MineAir[Target]=Original;S.FrachtTick(S.FrachtDauer+1);
    TestTrue("Arrived at real bottom",S.FrachtPhase==FKzStand::FrachtUnten&&Eq(S.FrachtKorbZ(),S.FrachtOrt.Z));
    TestTrue("Far or different depth cannot load",S.FrachtLaden(Korb,P+FVector(5,0,0)).M==0&&S.FrachtLaden(Korb,P+FVector(0,0,1.3)).M==0);
    TestTrue("Wrong place cannot recall",!S.FrachtRueckruf(M+FVector(20,30,0)));
    FKzStand Empty=S;TestTrue("Nearby rim can recall empty cage",Empty.FrachtRueckruf(Empty.FrachtBasis)&&Empty.FrachtPhase==FKzStand::FrachtHoch);
    Empty.FrachtTick(Empty.FrachtDauer+1);TestTrue("Empty return safe",Empty.FrachtPhase==FKzStand::FrachtOben&&(Empty.Fracht[0]+Empty.Fracht[1]).M==0);
    TestTrue("Second H beside cage loads once",S.FrachtLaden(Korb,P).M>0&&(Korb[0]+Korb[1]).M==0&&S.FrachtPhase==FKzStand::FrachtHoch&&Eq(Gesamt(S),Last));
    TestTrue("Repeated H cannot duplicate",S.FrachtLaden(Korb,P).M==0&&Eq(Gesamt(S),Last));
    TestTrue("Loading creates upward movement",Eq(S.FrachtKorbZ(),S.FrachtOrt.Z));
    S.FrachtTick(.3f);
    FKzStand Up;TestTrue("Save/load preserves loaded ascent",Up.Laden(S.Packen())&&Up.FrachtPhase==FKzStand::FrachtHoch&&Eq(Up.FrachtKorbZ(),S.FrachtKorbZ())&&Eq(Gesamt(Up),Last));
    // Remove only the new phase field, recompute actual checksum, reproduce prior NIETE 1 save.
    FString Legacy=S.Packen();
    const int32 Start=Legacy.Find(TEXT("FrachtState "));const int32 End=Legacy.Find(TEXT("\n"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
    Legacy.RemoveAt(Start,End-Start+1);Legacy=Legacy.Left(Legacy.Find(TEXT("Ende "),ESearchCase::CaseSensitive,ESearchDir::FromEnd));
    Legacy+=FString::Printf(TEXT("Ende %u\n"),FCrc::StrCrc32(*Legacy));
    FKzStand Old;TestTrue("Prior save migrating loaded ascent conserves material",Old.Laden(Legacy)&&Old.FrachtPhase==FKzStand::FrachtHoch&&Eq(Gesamt(Old),Last)&&!Old.bFrachtAutoMine);
    S.MineAir[Target]={FIntPoint(2,8)};const float Auf=S.FrachtKorbZ();S.FrachtTick(1.f);
    TestTrue("Blocked ascent retains material and height",Eq(S.FrachtKorbZ(),Auf)&&Eq(Gesamt(S),Last));
    S.MineAir[Target]=Original;S.bFrachtAutoMine=false;S.FrachtTick(S.FrachtDauer+1);
    TestTrue("Arrived at surface, absent car keeps cargo",S.FrachtPhase==FKzStand::FrachtOben&&Eq((S.Fracht[0]+S.Fracht[1]).Num(),Last)&&(S.Fuhre[1][0]+S.Fuhre[1][1]).M==0);
    const FVector WagenAlt=AKzWelt::WagenO[1];
    S.bFrachtAutoMine=true;AKzWelt::WagenO[1]=M+FVector(18,-60,.02);S.FrachtTick(.1f);
    TestTrue("Car on distant road does not magically receive ore",Eq((S.Fracht[0]+S.Fracht[1]).Num(),Last));
    AKzWelt::WagenO[1]=M+FVector(11.5,-4,.02);S.Fuhre[1][0]=S.AutoMax();S.FrachtTick(.1f);
    TestTrue("Full car cannot consume freight",Eq((S.Fracht[0]+S.Fracht[1]).Num(),Last));
    S.Fuhre[1][0]=FKzZahl();S.FrachtTick(.1f);
    TestTrue("Parked van automatically accepts available cargo",(S.Fracht[0]+S.Fracht[1]).M==0&&Eq((S.Fuhre[1][0]+S.Fuhre[1][1]).Num(),Last));
    TestTrue("No source duplication",Eq(Gesamt(S),Last));
    AKzWelt::WagenO[1]=WagenAlt;
    // Refilling removes obsolete excavation but not material already in the cage.
    Up.GartenNeu(8);TestTrue("New mine keeps load at safe surface",Up.FrachtPhase==FKzStand::FrachtOben&&Eq((Up.Fracht[0]+Up.Fracht[1]).Num(),Last));
    return true;
}
#endif