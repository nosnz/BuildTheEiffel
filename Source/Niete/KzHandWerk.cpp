// Buildable manual station slots. The two starter slots retain their identities in existing saves.
#include "KzLogik.h"
using namespace Kz;

int32 FKzStand::HandWerkErstes(int32 Art) const
{
    if(Art<0||Art>1)return -1;
    for(int32 H=Art;H<HandWerkMax;H+=2)if(HatHandWerk(H))return H;
    return -1;
}
int32 FKzStand::HandWerkFrei(int32 Art) const
{
    if(Art<0||Art>1)return -1;
    for(int32 H=Art;H<HandWerkMax;H+=2)if(!HatHandWerk(H))return H;
    return -1;
}
FVector FKzStand::HandWerkOrt(int32 H) const
{
    return HatHandWerk(H)?FVector(ZellOrt(WerkZelle[H]),0):FVector(10000,10000,-1000);
}
FKzZahl FKzStand::HandWerkPreis(int32 H) const
{
    // Starter stations are free to replace (even at zero money). Additional slots
    // cost a fixed amount and refund exactly that; deleting the starter never pays.
    return FKzZahl(H>=2&&H<HandWerkMax?((H&1)?350.:500.):0.);
}
bool FKzStand::BaueHandWerk(int32 Art,int32 C,int32 Dreh)
{
    if(Art<0||Art>1||Dreh<0||Dreh>3)return false;
    const int32 H=HandWerkFrei(Art);
    if(H<0||!PasstHandWerk(H,C))return false;
    const FKzZahl P=HandWerkPreis(H);
    if(!(Geld>=P))return false;
    Geld=Geld-P;WerkZelle[H]=C;WerkDreh[H]=Dreh;Netz();return true;
}
bool FKzStand::ReissHandWerk(int32 H)
{
    if(!HatHandWerk(H))return false;
    Geld=Geld+HandWerkPreis(H);
    // Employees are retained, but become unassigned; no free recipes from a removed station.
    for(int32 I=0;I<HandStaffCount;++I)if(HandStaffPlace[I]==H)
    {HandStaffPlace[I]=HandStaffJob[I]=-1;HandStaffClock[I]=HandStaffSwing[I]=0;HandStaffStatus[I]=0;}
    WerkZelle[H]=-1;WerkDreh[H]=0;Netz();return true;
}
bool FKzStand::HandWerkValid() const
{
    for(int32 H=0;H<HandWerkMax;++H)
    {
        if(WerkZelle[H]<-1||WerkZelle[H]>=BX*BY||WerkDreh[H]<0||WerkDreh[H]>3)return false;
        if(!HatHandWerk(H))continue;
        // Pre-1.16 defaults can have generated belts crossing their original footprint. Preserve
        // that historical load allowance ONLY for both unchanged legacy starter stations.
        if(!PasstHandWerk(H,WerkZelle[H])&&!(H<2&&WerkZelle[0]==WerkZelle0&&WerkZelle[1]==WerkZelle1))return false;
    }
    return true;
}
