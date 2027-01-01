// Purchaseable, independently persisted mine parcels. Only the active parcel runs simulation.
// Archive data never enters routine LAN snapshots; only bounded plot metadata and active geometry do.
#include "KzLogik.h"
#include "KzWelt.h"
#include "Misc/Base64.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"

namespace
{
constexpr int32 PlotMagic=0x4d504c31; // MPL1
constexpr int32 PlotRecordMax=100000;
bool ValidCargo(const FKzZahl& Q){return FMath::IsFinite(Q.M)&&FMath::IsFinite(Q.E)&&Q.M>=0&&Q.M<=10;}
bool ValidLocal(const FVector& V){return !V.ContainsNaN()&&FMath::Abs(V.X)<=100&&FMath::Abs(V.Y)<=100&&V.Z>=-501&&V.Z<=8;}
FVector LocalFracht(const FVector& V,const FVector& Default){const FVector M=AKzWelt::MineO();const FVector Q=V-M;return ValidLocal(Q)?Q:Default;}
void ArchiveVector(FArchive& Ar,FVector& V){double X=0,Y=0,Z=0;if(!Ar.IsLoading()){X=V.X;Y=V.Y;Z=V.Z;}Ar<<X<<Y<<Z;if(Ar.IsLoading())V=FVector(X,Y,Z);}
bool DecodePlot(const FString& Text,FKzStand& T)
{
    if(Text.IsEmpty()||Text.Len()>PlotRecordMax)return false;
    TArray<uint8> B;if(!FBase64::Decode(Text,B)||B.Num()<20||B.Num()>PlotRecordMax)return false;
    FMemoryReader Ar(B,true);
    int32 Magic=0,Seed=0,Count=0;Ar<<Magic<<Seed;
    if(Ar.IsError()||Magic!=PlotMagic||Seed<1||Seed>1000000000)return false;
    T.GSaat=Seed;
    for(uint16& D:T.Tief){Ar<<D;if(Ar.IsError()||D>Kz::GTief)return false;}
    Ar<<Count;if(Ar.IsError()||Count<1||Count>256)return false;
    TArray<FKzKnolle> Poses;Poses.Reserve(Count);
    for(int32 I=0;I<Count;++I){
        FKzKnolle K;Ar<<K.X<<K.Y<<K.Z<<K.Z0<<K.Gr<<K.W<<K.N<<K.N0;
        if(Ar.IsError()||!FMath::IsFinite(K.X)||!FMath::IsFinite(K.Y)||!FMath::IsFinite(K.Z)||!FMath::IsFinite(K.Z0)||!FMath::IsFinite(K.Gr)
           ||K.X< -14||K.X>8||FMath::Abs(K.Y)>11||K.Z< -501||K.Z>3||K.Z0< -501||K.Z0>3||K.Gr<=0||K.Gr>3||K.W>1||K.N0<1||K.N0>1000||K.N<0||K.N>K.N0)return false;
        Poses.Add(K);
    }
    int32 AirSize=0;Ar<<AirSize;if(Ar.IsError()||AirSize<0||AirSize>FKzStand::MineMaxSpans*6||AirSize%6)return false;
    TArray<uint8> Air;Air.SetNumUninitialized(AirSize);if(AirSize)Ar.Serialize(Air.GetData(),AirSize);
    if(Ar.IsError()||(AirSize&&!T.MineAirLoad(FBase64::Encode(Air))))return false;
    T.Knollen=MoveTemp(Poses); // keep exact fallen deposit position, not a reconstruction from height
    int32 Lamps=0;Ar<<Lamps;if(Ar.IsError()||Lamps<0||Lamps>16)return false;
    for(int32 I=0;I<Lamps;++I){FVector Q;ArchiveVector(Ar,Q);if(Ar.IsError()||!ValidLocal(Q))return false;T.MinenLampen.Add(AKzWelt::MineO()+Q);}
    for(FKzZahl& Q:T.Fracht){Ar<<Q.M<<Q.E;if(Ar.IsError()||!ValidCargo(Q))return false;}
    FVector Local,Base;ArchiveVector(Ar,Local);ArchiveVector(Ar,Base);
    uint8 Auto=0;Ar<<T.FrachtRest<<T.FrachtDauer<<T.FrachtPhase<<Auto;
    if(Ar.IsError()||Ar.Tell()!=B.Num()||!ValidLocal(Local)||!ValidLocal(Base)||Auto>1||T.FrachtPhase<0||T.FrachtPhase>3||
       !FMath::IsFinite(T.FrachtDauer)||!FMath::IsFinite(T.FrachtRest)||T.FrachtRest<0||T.FrachtDauer<0||T.FrachtDauer>600||T.FrachtRest>T.FrachtDauer)return false;
    if(T.FrachtPhase==FKzStand::FrachtRunter||T.FrachtPhase==FKzStand::FrachtHoch){if(T.FrachtRest<=0||T.FrachtDauer<=0)return false;}
    else if(T.FrachtRest!=0||T.FrachtDauer!=0)return false;
    T.FrachtOrt=AKzWelt::MineO()+Local;T.FrachtBasis=AKzWelt::MineO()+Base;T.bFrachtAutoMine=Auto!=0;
    return true;
}
void InstallPlot(FKzStand& Live,FKzStand& P)
{
    Live.GSaat=P.GSaat;FMemory::Memcpy(Live.Tief,P.Tief,sizeof(Live.Tief));Live.Knollen=MoveTemp(P.Knollen);Live.MineAir=MoveTemp(P.MineAir);++Live.GNr;
    Live.MinenLampen.RemoveAll([](const FVector& Q){return Q.X>4000;});
    Live.MinenLampen.Append(P.MinenLampen); // construction lamps stay in place
    for(int32 I=0;I<2;++I)Live.Fracht[I]=P.Fracht[I];
    Live.FrachtOrt=P.FrachtOrt;Live.FrachtBasis=P.FrachtBasis;Live.FrachtRest=P.FrachtRest;Live.FrachtDauer=P.FrachtDauer;Live.FrachtPhase=P.FrachtPhase;Live.bFrachtAutoMine=P.bFrachtAutoMine;
    Live.MineWorkClock=Live.MineHaulClock=0;Live.EdelFund=FKzZahl();
}
}

FKzZahl FKzStand::MinePlotPrice() const
{
    return MinePlotCount<MinePlotMax?FKzZahl(1500.*FMath::Pow(2.2,(double)FMath::Max(0,MinePlotCount-1))):FKzZahl();
}
float FKzStand::MinePlotRest(int32 Id) const
{
    if(Id<1||Id>MinePlotCount)return 0;
    return Id==MinePlotActive?GartenRest():FMath::Clamp(MinePlotRestCache[Id-1],0.f,1.f);
}
int32 FKzStand::MinePlotLampTotal() const
{
    int32 Count=MinenLampen.Num();
    for(int32 I=1;I<=MinePlotCount;++I)if(I!=MinePlotActive)Count+=FMath::Clamp(MinePlotLampCache[I-1],0,16);
    return Count;
}
FString FKzStand::MinePlotCapture() const
{
    if(Knollen.IsEmpty()||Knollen.Num()>256)return FString();
    TArray<uint8> B;FMemoryWriter Ar(B,true);
    int32 Magic=PlotMagic,Seed=GSaat;Ar<<Magic<<Seed;
    for(uint16 D:Tief)Ar<<D;
    int32 Count=Knollen.Num();Ar<<Count;
    for(const FKzKnolle& Source:Knollen){FKzKnolle K=Source;Ar<<K.X<<K.Y<<K.Z<<K.Z0<<K.Gr<<K.W<<K.N<<K.N0;}
    TArray<uint8> Air;const FString Enc=MineAirPack();if(!Enc.IsEmpty()&&!FBase64::Decode(Enc,Air))return FString();
    int32 AirSize=Air.Num();Ar<<AirSize;if(AirSize)Ar.Serialize(Air.GetData(),AirSize);
    TArray<FVector> Lamps;for(const FVector& Q:MinenLampen)if(Q.X>4000)Lamps.Add(Q-AKzWelt::MineO());
    int32 LampCount=Lamps.Num();Ar<<LampCount;for(FVector& Q:Lamps)ArchiveVector(Ar,Q);
    for(const FKzZahl& Source:Fracht){FKzZahl Q=Source;Ar<<Q.M<<Q.E;}
    FVector Local=LocalFracht(FrachtOrt,FVector(7.5,-6,0)),Base=LocalFracht(FrachtBasis,FVector(8.7,-6,0));
    ArchiveVector(Ar,Local);ArchiveVector(Ar,Base);
    float Rest=FrachtRest,Dauer=FrachtDauer;int32 Phase=FrachtPhase;uint8 Auto=bFrachtAutoMine?1:0;Ar<<Rest<<Dauer<<Phase<<Auto;
    if(Ar.IsError())return FString();return FBase64::Encode(B);
}
bool FKzStand::MinePlotRestore(const FString& Data)
{
    FKzStand P;if(!DecodePlot(Data,P))return false;InstallPlot(*this,P);return true;
}
bool FKzStand::MinePlotReadArchive(int32 Id,const FString& Data)
{
    if(Id<1||Id>MinePlotCount||Id==MinePlotActive||!MinePlotArchive[Id-1].IsEmpty())return false;
    FKzStand P;if(!DecodePlot(Data,P))return false;
    MinePlotArchive[Id-1]=Data;MinePlotRestCache[Id-1]=P.GartenRest();MinePlotLampCache[Id-1]=P.MinenLampen.Num();
    return true;
}
bool FKzStand::MinePlotValidate(bool bNetz) const
{
    if(MinePlotCount<1||MinePlotCount>MinePlotMax||MinePlotActive<1||MinePlotActive>MinePlotCount||MinePlotSeedBase<0||MinePlotSeedBase>1000000000)return false;
    if(!bNetz){for(int32 Id=1;Id<=MinePlotMax;++Id){const bool Need=Id<=MinePlotCount&&Id!=MinePlotActive;if(Need==MinePlotArchive[Id-1].IsEmpty())return false;}}
    if(MinePlotLampTotal()>16)return false;
    return true;
}
FString FKzStand::MinePlotPack(bool bNetz) const
{
    FString Out=FString::Printf(TEXT("MinePlots %d %d %d"),MinePlotActive,MinePlotCount,MinePlotSeedBase);
    int32 ActiveLamps=0;for(const FVector& Q:MinenLampen)ActiveLamps+=Q.X>4000;
    for(int32 Id=1;Id<=MinePlotCount;++Id)Out+=FString::Printf(TEXT(" %.9g %d"),(double)MinePlotRest(Id),Id==MinePlotActive?ActiveLamps:MinePlotLampCache[Id-1]);
    Out+=TEXT("\n");
    if(!bNetz){
        const FString Record=MinePlotCapture();if(!Record.IsEmpty())Out+=TEXT("MinePlotActive ")+Record+TEXT("\n");
        for(int32 Id=1;Id<=MinePlotCount;++Id)if(Id!=MinePlotActive&&!MinePlotArchive[Id-1].IsEmpty())Out+=FString::Printf(TEXT("MinePlotArchive %d %s\n"),Id,*MinePlotArchive[Id-1]);
    }else if(!Knollen.IsEmpty()){
        Out+=TEXT("MinePlotPoses");for(const FKzKnolle& K:Knollen)Out+=FString::Printf(TEXT(" %.9g"),(double)K.Z);Out+=TEXT("\n");
    }
    return Out;
}
bool FKzStand::MinePlotSelect(int32 Id,bool bPurchase)
{
    if(bSpiegel||MinePlotActive<1||MinePlotCount<1||MinePlotCount>MinePlotMax||Id<1)return false;
    if(!bPurchase&&Id==MinePlotActive)return true;
    const bool bNew=bPurchase&&Id==MinePlotCount+1&&MinePlotCount<MinePlotMax;
    if(bPurchase&&!bNew)return false;
    if(!bPurchase&&(Id>MinePlotCount||MinePlotArchive[Id-1].IsEmpty()))return false;
    const FKzZahl Price=MinePlotPrice();if(bNew&&(Price.M<=0||!(Geld>=Price)))return false;
    const FString Prior=MinePlotCapture();FKzStand Check;if(!DecodePlot(Prior,Check))return false;
    FKzStand Next;
    const int32 Base=MinePlotSeedBase>0?MinePlotSeedBase:GSaat;
    if(bNew){
        // stable independent seed; never reroll on a rejected or duplicate purchase.
        const int32 Seed=1+int32((int64(Base)+int64(Id-1)*104729-1)%1000000000);
        Next.GartenNeu(Seed);if(Next.Knollen.IsEmpty())return false;
    }else if(!DecodePlot(MinePlotArchive[Id-1],Next))return false;
    const float Rest=GartenRest();int32 Lamps=0;for(const FVector& Q:MinenLampen)Lamps+=Q.X>4000;
    // No live mutation, price deduction or archived-state eviction until the whole target record is staged.
    MinePlotArchive[MinePlotActive-1]=Prior;MinePlotRestCache[MinePlotActive-1]=Rest;MinePlotLampCache[MinePlotActive-1]=Lamps;
    if(bNew){Geld=Geld-Price;++MinePlotCount;}
    MinePlotSeedBase=Base;MinePlotActive=Id;MinePlotArchive[Id-1].Reset();MinePlotRestCache[Id-1]=0;MinePlotLampCache[Id-1]=0;
    InstallPlot(*this,Next);bFrachtAutoMine=false;return true;
}
void FKzStand::MinePlotCopyPersistent(const FKzStand& From)
{
    MinePlotActive=From.MinePlotActive;MinePlotCount=From.MinePlotCount;MinePlotSeedBase=From.MinePlotSeedBase;
    for(int32 I=0;I<MinePlotMax;++I){MinePlotArchive[I]=From.MinePlotArchive[I];MinePlotRestCache[I]=From.MinePlotRestCache[I];MinePlotLampCache[I]=From.MinePlotLampCache[I];}
    MinenLampen=From.MinenLampen;const FString Data=From.MinePlotCapture();if(!Data.IsEmpty())MinePlotRestore(Data);bFrachtAutoMine=false;
}
