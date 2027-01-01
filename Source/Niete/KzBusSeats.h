#pragma once
#include "CoreMinimal.h"
namespace KzBusSeats {
constexpr int32 Max=8;
inline int32 Find(const TArray<int32>& Seats,int32 Id) {return Id>=0?Seats.Find(Id):INDEX_NONE;}
inline int32 Reserve(TArray<int32>& Seats,int32 Id) {
 if(Id<0||Seats.Num()!=Max)return INDEX_NONE;
 int32 I=Find(Seats,Id);if(I!=INDEX_NONE)return I;
 I=Seats.Find(INDEX_NONE);if(I!=INDEX_NONE)Seats[I]=Id;return I;
}
inline bool Promote(TArray<int32>& Seats) {
 if(Seats.Num()!=Max||Seats[0]!=INDEX_NONE)return false;
 for(int32 I=1;I<Seats.Num();++I)if(Seats[I]>=0){Seats[0]=Seats[I];Seats[I]=INDEX_NONE;return true;}return false;
}
inline int32 Occupied(const TArray<int32>& Seats) {
 int32 N=0;for(int32 Id:Seats)if(Id>=0)++N;return N;
}
}
