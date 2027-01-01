#include "KzWelt.h"
#include "KzParis.h"
#include "KzTurm.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace
{
// Intersect a segment with an oriented part box in metres. The caller expands by the body radius.
bool SegmentBox(const AKzWelt::FModulKontakt& K,const FVector& A,const FVector& B,double Radius,double& Eintritt,double& Austritt)
{
    const FVector P=K.Dreh.UnrotateVector(A-K.Mitte), D=K.Dreh.UnrotateVector(B-A), H=K.Halb+FVector(Radius);
    Eintritt=0; Austritt=1;
    for(int32 I=0;I<3;++I){
        if(FMath::Abs(D[I])<1e-8){if(FMath::Abs(P[I])>H[I])return false;continue;}
        double U=(-H[I]-P[I])/D[I],V=(H[I]-P[I])/D[I];if(U>V)Swap(U,V);
        Eintritt=FMath::Max(Eintritt,U);Austritt=FMath::Min(Austritt,V);if(Eintritt>Austritt)return false;
    }
    return true;
}
}
void AKzWelt::ModulKontaktAdd(const FTransform& X,bool bPlatte)
{
    // Same visible mesh and transform as ZeigModul; no target ghosts or already installed parts.
    constexpr double Sz=100.0/W;
    const int32 Art=bPlatte?0:1;const UStaticMesh* Mesh=Frei.IsValidIndex(Art)&&Frei[Art]?Frei[Art]->GetStaticMesh():nullptr;if(!Mesh)return;
    const FBox B=Mesh->GetBoundingBox();FModulKontakt K;
    K.Mitte=X.TransformPosition(B.GetCenter())/Sz;K.Halb=(X.GetScale3D().GetAbs()*B.GetExtent())/Sz;
    K.Dreh=X.GetRotation();K.Bounds=FBox(-K.Halb,K.Halb).TransformBy(FTransform(K.Dreh,K.Mitte));
    if(!K.Bounds.IsValid||K.Bounds.Max.Z<-.05||K.Bounds.Min.Z>40)return;
    ModulKontakte.Add(K);
}
bool AKzWelt::ModulBlockiert(const FVector& Fuss,float Radius,float Hoehe) const
{
    const double R=FMath::Min((double)Radius,(double)Hoehe*.5);
    const FVector U=Fuss+FVector(0,0,R), V=Fuss+FVector(0,0,FMath::Max((double)Hoehe-R,R));
    for(const auto& K:ModulKontakte){
        if(K.Bounds.Max.Z<=Fuss.Z+.025||K.Bounds.Min.Z>=Fuss.Z+Hoehe-.01||Fuss.X<K.Bounds.Min.X-Radius||Fuss.X>K.Bounds.Max.X+Radius||Fuss.Y<K.Bounds.Min.Y-Radius||Fuss.Y>K.Bounds.Max.Y+Radius)continue;
        double A,B;if(SegmentBox(K,U,V,Radius,A,B))return true;
    }
    return false;
}
bool AKzWelt::ModulSchieb(FVector2D& ZielP,const FVector& Von,float Radius,float Hoehe) const
{
    if(!ModulKontakte.Num())return false;
    const FVector2D Urspruenglich=ZielP; FVector2D P(Von);
    auto IstFrei=[&](const FVector2D& Q){return !ModulBlockiert(FVector(Q,Von.Z),Radius,Hoehe);};
    if(!IstFrei(P)){
        // A newly assembled piece or low crane load can appear over a standing player.
        // Nearest clear point, rather than a permanently trapped avatar; the car may only move out naturally.
        if(IstFrei(ZielP))return false;
        if(Hoehe>1.6f){ZielP=P;return true;}
        bool Gefunden=false;
        for(double R=.25;R<=12&&!Gefunden;R+=.25)for(int32 I=0;I<32;++I){const double W0=I*2*PI/32;const FVector2D Q=P+FVector2D(FMath::Cos(W0),FMath::Sin(W0))*R;if(IstFrei(Q)){ZielP=Q;Gefunden=true;break;}}
        if(!Gefunden)ZielP=P;return true;
    }
    const FVector2D D=ZielP-P;const int32 N=FMath::Clamp(FMath::CeilToInt32(D.Size()/.10),1,256);const FVector2D Schritt=D/N;
    for(int32 I=0;I<N;++I){
        const FVector2D Q=P+Schritt;if(IstFrei(Q)){P=Q;continue;}
        const FVector2D X(P.X+Schritt.X,P.Y),Y(P.X,P.Y+Schritt.Y);
        if(FMath::Abs(Schritt.X)>=FMath::Abs(Schritt.Y)){if(IstFrei(X))P=X;if(IstFrei(FVector2D(P.X,P.Y+Schritt.Y)))P.Y+=Schritt.Y;}
        else{if(IstFrei(Y))P=Y;if(IstFrei(FVector2D(P.X+Schritt.X,P.Y)))P.X+=Schritt.X;}
    }
    ZielP=P;return !P.Equals(Urspruenglich,.0001);
}
float AKzWelt::ModulBoden(const FVector2D& P,float FussZ,float Untergrund) const
{
    float BodenZ=Untergrund;const FVector Von(P,FussZ+.025),Bis(P,Untergrund-.01);
    if(Bis.Z>=Von.Z)return BodenZ;
    for(const auto& K:ModulKontakte){
        if(K.Bounds.Min.Z>Von.Z||K.Bounds.Max.Z<BodenZ||P.X<K.Bounds.Min.X||P.X>K.Bounds.Max.X||P.Y<K.Bounds.Min.Y||P.Y>K.Bounds.Max.Y)continue;
        double A,B;if(SegmentBox(K,Von,Bis,0,A,B)){const float Z=(float)FMath::Lerp(Von.Z,Bis.Z,A);if(Z<=FussZ+.025f)BodenZ=FMath::Max(BodenZ,Z);}
    }
    return BodenZ;
}
bool AKzWelt::KameraHindernis(const FKzStand& S,const FVector& P,float Radius,bool bM,bool bEigenAuto) const
{
    if(P.ContainsNaN())return true;
    const FVector2D XY(P);FVector2D Q=XY;
    auto Box=[&](FVector Mitte,FVector Halb){const FVector D=(P-Mitte).GetAbs();return D.X<Halb.X+Radius&&D.Y<Halb.Y+Radius&&D.Z<Halb.Z+Radius;};
    if(bM){
        const FVector L=P-MineO();
        if(L.X<8.f){if(S.MineVoxelMode()){if(!S.MineFits(L.X,L.Y,L.Z-Radius,2*Radius,Radius))return true;}else if(L.Z<S.GartenZ(L.X,L.Y)+Radius)return true;}
        else if(L.Z<(L.X>14&&L.X<16?.14f:0.f)+Radius)return true;
        if(L.Z<2.2+Radius&&FMath::Abs(L.X-8.7)<.08+Radius&&(FMath::Abs(L.Y-3.75)<7.3+Radius||FMath::Abs(L.Y+9.6)<1.5+Radius))return true;
        for(float Y:{21.f,-31.f})if(Box(MineO()+FVector(21.6,Y,1.4),FVector(.85,2.1,1.4)))return true;
    }else{
        if(StadtK==0){if(P.Z<FKzParis::Get().Boden(XY)+Radius)return true;FKzParis::Get().Schieb(Q,P.Z,Radius);if(!Q.Equals(XY,.01))return true;}
        if(ModulBlockiert(P-FVector(0,0,Radius),Radius,2*Radius))return true;
        if(Box(FVector(0,0,1.5),FVector(1.2,1.2,1.5)))return true;
        for(const FKzMaschine& Ma:S.Masch)if(Ma.T!=Kz::WMontage&&Box(FVector(Kz::ZellOrt(Ma.Y*Kz::BX+Ma.X),3),FVector(2.55,2.55,3)))return true;
        for(int32 C:S.Dampf)if(Box(FVector(Kz::ZellOrt(C),1.2),FVector(.9,.9,1.2)))return true;
        // Station interiors are open above the bench/forge. Protect their actual canopy height separately.
        for(int32 H=0;H<FKzStand::HandWerkMax;++H)if(S.HatHandWerk(H)){
            const FRotator D(0,S.WerkDreh[H]*90.f,0);const FVector F=D.UnrotateVector(P-S.HandWerkOrt(H));
            auto Local=[&](FVector C,FVector E){const FVector V=F-C;return FMath::Abs(V.X)<=E.X+Radius&&FMath::Abs(V.Y)<=E.Y+Radius&&FMath::Abs(V.Z)<=E.Z+Radius;};
            if(H&1){if(Local(FVector(0,0,.65),FVector(1.45,.75,.65))||Local(FVector(0,.61,1.65),FVector(1.45,.15,.65)))return true;for(float X:{-2.436f,0.f,2.436f})for(float Y:{-2.43f,2.43f})if(!(X==0&&Y<0)&&Local(FVector(X,Y,1.65),FVector(.14,.14,1.65)))return true;if(Local(FVector(0,0,3.69),FVector(2.68,2.72,.35)))return true;}
            else{if(Local(FVector(0,0,.60),FVector(1.4,1.10,.60)))return true;const double Hx=FMath::Max(FMath::Abs(F.X),FMath::Abs(F.Y));if(Hx<1.17+Radius&&Hx>.20-Radius&&FMath::Abs(F.Z-(2.125+FMath::Clamp((1.117-Hx)/.877,0.,1.)*.95))<Radius+.08)return true;if(Local(FVector(0,0,3.6),FVector(.26,.26,.56)))return true;}
        }
        if(S.Turm||S.Anteil()>.001)for(int32 I=0;I<4;++I)if(Box(FVector(I&1?47.07:-47.07,I&2?47.07:-47.07,2.4),FVector(17,17,2.4)))return true;
        // Installed tower lattice: lazy spatial cells of actual rendered mesh bounds, not an opaque tower-wide cube.
        if(TeileN>0&&FMath::Abs(P.X)<85&&FMath::Abs(P.Y)<85&&P.Z<335){
            static TArray<FModulKontakt> TurmKontaktTeile;static TMap<FIntVector,TArray<int32>> Karte;const FKzTurm& Turm=FKzTurm::Get();
            const int32 Anzahl=FMath::Min(TeileN,Turm.Teile.Num());constexpr double Sz=100.0/W;
            auto Zelle=[](const FVector& A){return FIntVector(FMath::FloorToInt32(A.X/5),FMath::FloorToInt32(A.Y/5),FMath::FloorToInt32(A.Z/5));};
            for(int32 I=TurmKontaktTeile.Num();I<Anzahl;++I){
                const FTransform T=Turm.Lage(I);const UStaticMesh* M=Turm.Teile[I].bPlatte?(Platten?Platten->GetStaticMesh():nullptr):(Traeger?Traeger->GetStaticMesh():nullptr);
                FModulKontakt K;const FBox B=M?M->GetBoundingBox():FBox(FVector(-50),FVector(50));K.Mitte=T.TransformPosition(B.GetCenter())/Sz;K.Halb=T.GetScale3D().GetAbs()*B.GetExtent()/Sz;K.Dreh=T.GetRotation();K.Bounds=FBox(-K.Halb,K.Halb).TransformBy(FTransform(K.Dreh,K.Mitte));TurmKontaktTeile.Add(K);
                const FIntVector A=Zelle(K.Bounds.Min-FVector(.4)),E=Zelle(K.Bounds.Max+FVector(.4));
                for(int32 X=A.X;X<=E.X;++X)for(int32 Y=A.Y;Y<=E.Y;++Y)for(int32 Z=A.Z;Z<=E.Z;++Z)Karte.FindOrAdd(FIntVector(X,Y,Z)).Add(I);
            }
            if(const auto* Liste=Karte.Find(Zelle(P)))for(int32 I:*Liste)if(I<Anzahl){double A,B;if(SegmentBox(TurmKontaktTeile[I],P,P,Radius,A,B))return true;}
        }
    }
    if(P.Z<2.4+Radius&&LagerSchieb(Q,Radius))return true;
    if(bEigenAuto){const FVector C=WagenO[bM];const FVector L=FRotator(0,WagenG[bM],0).UnrotateVector(P-C);if(L.Z>-Radius&&L.Z<1.94+Radius&&FMath::Abs(L.X+.18)<2.01+Radius&&FMath::Abs(L.Y)<.95+Radius)return true;}
    if(bHaenger){const FVector H=HaengO[bM];const FVector L=FRotator(0,HaengG[bM],0).UnrotateVector(P-H);if(L.Z>-Radius&&L.Z<1.1+Radius&&FMath::Abs(L.X)<1.05+Radius&&FMath::Abs(L.Y)<.85+Radius)return true;}
    return false;
}
FVector AKzWelt::KameraSweep(const FKzStand& S,const FVector& Anker,const FVector& Wunsch,float Radius,bool bM,bool bEigenAuto,bool bStartInnen) const
{
    const int32 N=FMath::Clamp(FMath::CeilToInt32(FVector::Distance(Anker,Wunsch)/.14),1,256);
    FVector Letzt=Anker;bool bFrei=!KameraHindernis(S,Anker,Radius,bM,bEigenAuto);
    for(int32 I=1;I<=N;++I){const FVector P=FMath::Lerp(Anker,Wunsch,(double)I/N);if(KameraHindernis(S,P,Radius,bM,bEigenAuto)){if(bFrei||!bStartInnen)break;continue;}Letzt=P;bFrei=true;}
    if(bFrei)return Letzt;
    // A hook can be inside the carried lattice; if no clear straight ray, try a small nearby safe offset.
    if(bStartInnen){for(double R:{.4,1.,2.,4.})for(int32 I=0;I<12;++I){const double A=I*2*PI/12;const FVector P=Wunsch+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,R*.25);if(!KameraHindernis(S,P,Radius,bM,bEigenAuto))return P;}}
    return Anker;
}
