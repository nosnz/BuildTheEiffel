#pragma once
#include "CoreMinimal.h"
// Per-person training progression, independent of the shared factory state.
// Host keeps the historical Train/TrainXP arrays on disk for old solo saves.
struct FKzPlayerTraining {
 int32 Level[2]={},XP[2]={};
 static constexpr int32 MaxRank=25,MaxGuests=256;
 static bool HexKey(const FString& S,int32 Digits){
  if(S.Len()!=Digits)return false;
  for(TCHAR C:S)if(!((C>='0'&&C<='9')||(C>='a'&&C<='f')||(C>='A'&&C<='F')))return false;
  return true;
 }
 static int32 Goal(int32 Rank){return 90+20*FMath::Clamp(Rank,0,MaxRank);}
 static int32 Add(int32& Rank,int32& Progress,int32 Amount){
  if(Amount<=0||Rank>=MaxRank)return 0;
  Progress+=FMath::Clamp(Amount,0,500);int32 N=0;
  while(Rank<MaxRank&&Progress>=Goal(Rank)){Progress-=Goal(Rank);++Rank;++N;}
  if(Rank>=MaxRank)Progress=0;return N;
 }
 bool Valid() const {for(int32 I=0;I<2;++I)if(Level[I]<0||Level[I]>MaxRank||XP[I]<0||XP[I]>=Goal(Level[I])||(Level[I]==MaxRank&&XP[I]!=0))return false;return true;}
 int32 Award(int32 Art,int32 Amount){return Art>=0&&Art<2?Add(Level[Art],XP[Art],Amount):0;}
};
// Replay identical elapsed time and button state on the authoritative host.
// 17 bits represent 0..120000 microseconds; remaining 5 encode input/allow state.
namespace KzTrainWire {
 constexpr int32 TimeBits=17,TimeMask=(1<<TimeBits)-1,MaxTime=120000,MaxFrames=64;
 inline int32 Frame(float Dt,bool W,bool S,bool Lift,bool Escape,bool Allowed){
  const int32 T=FMath::Clamp(FMath::RoundToInt(FMath::Clamp(Dt,0.f,.12f)*1000000.f),0,MaxTime);
  const int32 Flags=(W?1:0)|(S?2:0)|(Lift?4:0)|(Escape?8:0)|(Allowed?16:0);
  return T|(Flags<<TimeBits);
 }
 inline bool Decode(int32 F,float& Dt,uint8& Flags){
  if(F<0||(F>>TimeBits)>31||(F&TimeMask)>MaxTime)return false;
  Dt=(F&TimeMask)/1000000.f;Flags=(uint8)(F>>TimeBits);return true;
 }
}
