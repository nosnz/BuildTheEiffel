// Independent purchased staff for the two existing hand-workstations.
// Uses the same resource-conserving recipes as player labor, never awards player combo or free resources.
#include "KzLogik.h"
using namespace Kz;

FKzZahl FKzStand::HandStaffPrice() const
{
    return HandStaffCount<HandStaffMax?FKzZahl(600.*FMath::Pow(1.5,(double)FMath::Max(0,HandStaffCount))):FKzZahl();
}
int32 FKzStand::HandStaffAt(int32 H,int32 Ohne) const
{
    int32 N=0;for(int32 I=0;I<HandStaffCount&&I<HandStaffMax;++I)if(I!=Ohne&&HandStaffPlace[I]==H)++N;return N;
}
bool FKzStand::HandStaffValidate() const
{
    if(HandStaffCount<0||HandStaffCount>HandStaffMax)return false;
    for(int32 I=0;I<HandStaffMax;++I)
    {
        const int32 Job=HandStaffJob[I],H=HandStaffPlace[I];
        if(Job < -1 || Job>3 || (I>=HandStaffCount&&(Job!=-1||H!=-1)))return false;
        if(Job==-1){if(H!=-1)return false;continue;}
        if(!HatHandWerk(H)||HandStaffStation(Job)!=(H&1)||HandStaffAt(H)>HandStaffCapacity(H))return false;
    }
    return true;
}
bool FKzStand::HandStaffHire(int32 Slot)
{
    if(bSpiegel||Slot!=HandStaffCount||HandStaffCount<0||HandStaffCount>=HandStaffMax)return false;
    const FKzZahl Price=HandStaffPrice();if(Price.M<=0||!(Geld>=Price))return false;
    Geld=Geld-Price;HandStaffPlace[Slot]=HandStaffJob[Slot]=-1;HandStaffStatus[Slot]=0;HandStaffClock[Slot]=HandStaffSwing[Slot]=0;++HandStaffCount;
    return true;
}
bool FKzStand::HandStaffAssign(int32 Slot,int32 Code)
{
    if(bSpiegel||Slot<0||Slot>=HandStaffCount||Slot>=HandStaffMax||Code< -1||Code>=4+HandWerkMax*4)return false;
    int32 Job=Code,H=-1;
    if(Code>=4){H=(Code-4)/4;Job=(Code-4)%4;}
    else if(Job>=0)
    {
        // Old command shape (recipe only): retain current physical station when possible,
        // otherwise choose the first existing station with a free staff position.
        int32 Art=HandStaffStation(Job);const int32 Current=HandStaffPlace[Slot];
        if(HatHandWerk(Current)&&(Current&1)==Art&&HandStaffAt(Current,Slot)<HandStaffCapacity(Current))H=Current;
        for(int32 Q=Art;H<0&&Q<HandWerkMax;Q+=2)if(HatHandWerk(Q)&&HandStaffAt(Q,Slot)<HandStaffCapacity(Q))H=Q;
    }
    if(Job>=0&&(!HatHandWerk(H)||HandStaffStation(Job)!=(H&1)||HandStaffAt(H,Slot)>=HandStaffCapacity(H)))return false;
    if(HandStaffJob[Slot]==Job&&HandStaffPlace[Slot]==H)return true;
    HandStaffJob[Slot]=Job;HandStaffPlace[Slot]=H;HandStaffClock[Slot]=0;HandStaffSwing[Slot]=0;HandStaffStatus[Slot]=0;
    return true;
}
int32 FKzStand::HandStaffNextJob(int32 Slot) const
{
    if(Slot<0||Slot>=HandStaffCount||Slot>=HandStaffMax)return -1;
    TArray<int32> Jobs;Jobs.Add(-1);
    // Bench recipes are independently selectable at each physical bench.
    for(int32 H=0;H<HandWerkMax;++H)if(HatHandWerk(H)&&HandStaffAt(H,Slot)<HandStaffCapacity(H))
    {if(H&1){for(int32 J=1;J<=3;++J)Jobs.Add(HandStaffCode(H,J));}else Jobs.Add(HandStaffCode(H,WOfen));}
    const int32 Current=HandStaffJob[Slot]<0?-1:HandStaffCode(HandStaffPlace[Slot],HandStaffJob[Slot]);
    const int32 At=Jobs.Find(Current);return Jobs[(At+1)%Jobs.Num()];
}
void FKzStand::HandStaffTick(float Dt)
{
    if(!FMath::IsFinite(Dt)||Dt<=0)return;Dt=FMath::Min(Dt,10.f);
    for(float& V:HandStaffSwing)V=FMath::Max(0.f,V-Dt);
    if(bSpiegel||!HandStaffValidate())return;
    constexpr float Cadence=2.5f;
    for(int32 I=0;I<HandStaffCount;++I)
    {
        const int32 Job=HandStaffJob[I];
        if(Job<0){HandStaffClock[I]=HandStaffSwing[I]=0;HandStaffStatus[I]=0;continue;}
        HandStaffClock[I]=FMath::Min(HandStaffClock[I]+Dt,4*Cadence);
        for(int32 Cycle=0;Cycle<4&&HandStaffClock[I]>=Cadence;++Cycle)
        {
            HandStaffClock[I]-=Cadence;
            // Rate derives from persistent production upgrades, not the player's recent tool
            // swings, temporary golden boost, or hand-training combo. Staff is slower than
            // active manual labor at first; crafting and automation can still complement it.
            const double OldSchwung=Schwung,OldGold=HandRausch;Schwung=HandRausch=0;
            const FKzZahl Amount=Griff(Job)*.70;
            Schwung=OldSchwung;HandRausch=OldGold;
            // The very same Arbeite transaction checks Lager input recipes and real output
            // capacity. No Handgriff means no player Griffe, combo, XP or phantom trade.
            const uint8 OldStau=Stau[Job];const FKzZahl Produced=Arbeite(Job,Amount);const uint8 Block=Stau[Job];Stau[Job]=OldStau;
            if(Produced.M>0){HandStaffStatus[I]=1;HandStaffSwing[I]=.65f;++HandStaffPulse[I];}
            else {HandStaffStatus[I]=Block==2?3:2;HandStaffSwing[I]=0;HandStaffClock[I]=0;break;} // no queued free work after blocked periods
        }
    }
}
