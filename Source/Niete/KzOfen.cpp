#include "KzWelt.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMesh.h"

// Decorative effect only. Shared atlas, independent phases, at most four nearby furnaces plus the field forge.
// Mesh coordinates use real authored centimetres; root is non-unit scale W.
void AKzWelt::OfenBild(const FKzStand& S, float Dt)
{
    constexpr int32 Capacity=5, Cards=3;
    OfenHandPuls=FMath::Max(0.f,OfenHandPuls-Dt);
    if(!OfenVersucht)
    {
        OfenVersucht=true;
        auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/KZ/VFX/M_OfenFlamme.M_OfenFlamme"));
        if(!Mat||!Plane) return; // extraction/import pending: no bright substitute
        for(int32 I=0;I<Capacity;++I)
        {
            for(int32 J=0;J<Cards;++J)
            {
                auto* C=NewObject<UStaticMeshComponent>(this);
                C->SetStaticMesh(Plane); C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetVisibility(false);
                C->RegisterComponent();
                auto* M=UMaterialInstanceDynamic::Create(Mat,C); C->SetMaterial(0,M);
                OfenFlammen.Add(C); OfenFlammenM.Add(M);
            }
            auto* L=NewObject<UPointLightComponent>(this);
            L->SetupAttachment(RootComponent); L->SetMobility(EComponentMobility::Movable);
            L->SetIntensityUnits(ELightUnits::Candelas); L->SetLightColor(FLinearColor(1.f,.32f,.075f));
            L->SetSourceRadius(12.f); L->SetAttenuationRadius(115.f); L->SetCastShadows(false);
            L->SetLightingChannels(true,false,false); L->SetIndirectLightingIntensity(0); L->SetVolumetricScatteringIntensity(0);
            L->SetVisibility(false); L->RegisterComponent(); OfenLichter.Add(L);
        }
    }
    if(OfenLichter.Num()!=Capacity) return;
    struct FOrt { FVector P; float A; float Scale; bool Hand; int32 Key; double Dist; float Yaw; };
    TArray<FOrt> Orte;
    const FVector Cam=Kamera->GetComponentLocation();
    if(!bMine)
    {
        auto Add=[&](FVector P,float A,float Scale,bool Hand,int32 Key,float Yaw)
        {
            const double Dist=FVector::DistSquared(P,Cam);
            if(Dist< FMath::Square(2200.)) Orte.Add({P,A,Scale,Hand,Key,Dist,Yaw});
        };
        // Field forge: ring of embers at z=1.0m around crucible, below hood at 2.125m.
        for(int32 H=0;H<FKzStand::HandWerkMax;H+=2)if(S.HatHandWerk(H)){const float HandYaw=S.WerkDreh[H]*90.f;float Pulse=OfenHandPulsSlot==H?OfenHandPuls:0.f;for(int32 I=0;I<S.HandStaffCount;++I)if(S.HandStaffPlace[I]==H)Pulse=FMath::Max(Pulse,S.HandStaffSwing[I]);Add((S.HandWerkOrt(H)+FRotator(0,HandYaw,0).RotateVector(FVector(.1,-.05,1.08)))*100.f, .33f+.67f*FMath::Clamp(Pulse,0.f,1.f),1.f,true,-1-H,HandYaw);}
        for(int32 I=1;I<S.Masch.Num();++I)
        {
            const auto& M=S.Masch[I];
            if(M.T!=Kz::WOfen||!MAkt.IsValidIndex(I)||MAkt[I]<.04f) continue;
            const FTransform T=MaschLage(M.T,Kz::ZellOrt(M.Y*Kz::BX+M.X),M.L,M.Dreh);
            // Only small flames inside hot tapping opening; no large outside fire on a blast furnace.
            Add(T.TransformPosition(FVector(118,0,40))*W,FMath::Clamp(MAkt[I],0.f,1.f),float(T.GetScale3D().X*W),false,M.Y*Kz::BX+M.X,M.Dreh*90.f);
        }
    }
    Orte.Sort([](const FOrt&A,const FOrt&B){return A.Dist<B.Dist;});
    for(int32 I=0;I<Capacity;++I)
    {
        const bool b=Orte.IsValidIndex(I); auto* L=OfenLichter[I].Get();
        L->SetVisibility(b);
        for(int32 J=0;J<Cards;++J) OfenFlammen[I*Cards+J]->SetVisibility(b && (Orte[I].Hand||J==0));
        if(!b) continue;
        const auto& O=Orte[I]; const float Phase=Uhr*2.7f+float(O.Key%71)*.737f;
        const float Puls=.8f+.17f*FMath::Sin(Phase*2.8f)+.06f*FMath::Sin(Phase*8.17f);
        L->SetWorldLocation(O.P+FVector(0,0,O.Hand?14.f:7.f));
        L->SetIntensity((O.Hand?12.f:5.f)*O.A*Puls);
        for(int32 J=0;J<(O.Hand?Cards:1);++J)
        {
            // Fixed crossed cards encircle rather than intersect the crucible; no billboards that follow gaze.
            const float Yaw=O.Yaw+(O.Hand?float(J)*120.f:90.f);
            const float Ang=FMath::DegreesToRadians(Yaw);
            const float Height=O.Hand?(24.f+18.f*O.A):27.f*O.Scale;
            const float Width=O.Hand?30.f:42.f*O.Scale;
            const FVector Offset=O.Hand?FVector(FMath::Cos(Ang)*28.f,FMath::Sin(Ang)*28.f,Height/2.f):FRotator(0,O.Yaw,0).RotateVector(FVector(2.f,0,Height/2.f));
            auto* C=OfenFlammen[I*Cards+J].Get();
            // Plane lies in XY; roll vertical, then rotate around world up.
            C->SetWorldLocationAndRotation(O.P+Offset,FRotator(0,Yaw,90));
            C->SetWorldScale3D(FVector(Width/100.f,Height/100.f,1.f));
            auto* M=OfenFlammenM[I*Cards+J].Get();
            M->SetScalarParameterValue(TEXT("Frame"),FMath::Fmod(Uhr*24.f+17.f*J+3.414f*float(O.Key%71)+64.f,64.f));
            M->SetScalarParameterValue(TEXT("Heat"),.38f+.62f*O.A);
        }
    }
}