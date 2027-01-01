#include "KzFabrikPorts.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzFabrikPortsQA,"Niete.FabrikPorts",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzFabrikPortsQA::RunTest(const FString&)
{
    using namespace Kz;
    constexpr int32 C=12*BX+13;
    for(int32 T:{WOfen,WNiete,WPlatte,WTraeger})for(int32 D=0;D<4;++D)
    {
        FKzStand S;S.Netz();S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);
        if(!TestTrue(TEXT("Place actual producer"),S.BaueM(T,C,D)))return false;
        const int32 I=S.MaschineBei(C);
        const auto A=KzPorts::MaschinenAuslaesse(S,I);
        if(!TestTrue(TEXT("One visible outlet before connecting"),A.Num()==1))return false;
        const auto P=A[0];
        TestTrue(TEXT("Outlet rotates with real machine socket"),P.D==D&&P.bFrei&&!P.bVerbunden&&P.Innen==KzPorts::Nachbar(C,D)&&P.Aussen==KzPorts::Nachbar(C,D,2));
        TestTrue(TEXT("Outlet is inside footprint, first band is outside"),S.MaschineBei(P.Innen)==I&&S.MaschineBei(P.Aussen)<0);
        const int32 Ziel=KzPorts::Nachbar(C,D,5); TArray<int32> Route;
        if(!TestTrue(TEXT("Explicit visible outlet creates route"),S.Weg(P.Innen,Ziel,Route)&&Route.Num()>0))return false;
        TestTrue(TEXT("First band is adjacent, oriented away from machine"),Route[0]/8==P.Aussen&&Route[0]%8==D+1);
        int32 Art=-1,Von=-1,Dreh=-1;
        TestTrue(TEXT("Existing network format preserves selected outlet"),BauNetzLesen(BauNetzKodieren(BaBand,P.Innen),Ziel,Art,Von,Dreh)&&Art==BaBand&&Von==P.Innen);
        TestTrue(TEXT("Connected outlet builds"),S.BaueBand(P.Innen,Ziel));
        const auto B=KzPorts::MaschinenAuslaesse(S,I);
        TestTrue(TEXT("Connected outlet retained at actual position"),B.Num()==1&&B[0].bVerbunden&&B[0].Innen==P.Innen&&B[0].Aussen==P.Aussen);
        const uint32 Nr=S.NetzNr;const FKzZahl Geld=S.Geld;
        TestTrue(TEXT("Rotate connected machine in place"),S.Schieb(C,C,(D+1)%4)&&S.NetzNr==Nr&&S.Geld.Num()==Geld.Num());
        const auto Legacy=KzPorts::MaschinenAuslaesse(S,I);
        TestTrue(TEXT("Existing route does not move after rotation"),Legacy.Num()==1&&Legacy[0].D==D&&Legacy[0].Aussen==P.Aussen);
        FKzStand Loaded;
        TestTrue(TEXT("Existing save format round trip"),Loaded.Laden(S.Packen())&&Loaded.NetzNr==S.NetzNr&&KzPorts::MaschinenAuslaesse(Loaded,I).Num()==1);
    }
    for(int32 T:{WErz,WKohle})
    {
        FKzStand S;S.Netz();S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);
        const int32 Roh=Kz::AderY[T==WErz?0:2]*BX+Kz::AderX;
        if(!TestTrue(TEXT("Place fixed raw producer"),S.BaueM(T,Roh)))return false;
        const auto A=KzPorts::MaschinenAuslaesse(S,S.MaschineBei(Roh));
        if(!TestTrue(TEXT("Raw producer has west outlet"),A.Num()==1&&A[0].D==2&&A[0].bFrei))return false;
        TArray<int32> Route;
        const int32 Ziel=KzPorts::Nachbar(Roh,2,5);
        TestTrue(TEXT("Raw outlet route starts with correct direction"),S.Weg(A[0].Innen,Ziel,Route)&&Route.Num()>0&&Route[0]/8==A[0].Aussen&&Route[0]%8==3);
    }
    for(int32 D=0;D<4;++D)
    {
        FKzStand S;S.Netz();S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);S.Band[C]=5;
        const int32 Eingang=KzPorts::Nachbar(C,(D+2)%4);
        S.Band[Eingang]=D+1;S.Netz();
        TestTrue(TEXT("Splitter entrance follows real incoming belt"),KzPorts::WeichenEinlaesse(S,C)==uint8(1u<<((D+2)%4)));
        const uint8 Ports=KzPorts::WeichenEinlaesse(S,C);
        int32 N=0;for(int32 Q=0;Q<4;++Q)if(!(Ports&(1u<<Q)))++N;
        TestEqual(TEXT("One inlet leaves three clearly marked outlets"),N,3);
        for(int32 Q=0;Q<4;++Q)if(!(Ports&(1u<<Q)))
        {
            TArray<int32> Route;const int32 Ziel=KzPorts::Nachbar(C,Q,4);
            if(!TestTrue(TEXT("Buildable path from distributor mouth"),S.Weg(C,Ziel,Route)&&Route.Num()>0))return false;
            const int32 F=Route[0]/8;
            int32 Dir=-1;for(int32 E=0;E<4;++E)if(F==KzPorts::Nachbar(C,E))Dir=E;
            TestTrue(TEXT("Splitter chooses a marked exit and first cell is straight"),Dir>=0&&!(Ports&(1u<<Dir))&&Route[0]%8==Dir+1);
        }
    }
    return true;
}
#endif
