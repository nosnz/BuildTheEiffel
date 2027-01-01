#include "KzWelt.h"
#include "KzTurm.h"
#include "KzParis.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

static constexpr int32 FreiMax[8] = { 900, 130, 260, 200, 200, 260, 220, 220 }; // Block, Turmtraeger, Barren, Niete, Platte, Traeger
static const TCHAR* FreiNetz[8] = { TEXT("SM_Block"), TEXT("SM_Traeger"), TEXT("SM_I0"), TEXT("SM_I1"), TEXT("SM_I2"), TEXT("SM_I3"), TEXT("SM_G_Erz"), TEXT("SM_G_Kohle") };
// Original game tool IDs stay stable; the new meshes keep the old grip sockets.
static FString ArtZeugNetz(int32 I)
{
 FString Original=Kz::ZeugNetz(I),Neu;
 if(I==0)Neu=TEXT("SM_PH_CrossPein");
 if(I>=Kz::ZeugZahl){const int32 Stufe=(I-Kz::ZeugZahl)/2;const bool bPick=((I-Kz::ZeugZahl)&1)!=0;
  if(bPick?Stufe<2:Stufe<4)Original=FString(bPick?TEXT("SM_Z_ArtP"):TEXT("SM_Z_ArtS"))+(Stufe?FString::FromInt(Stufe):FString());
  if(bPick?Stufe<2:Stufe<3)Neu=FString(bPick?TEXT("SM_PH_Pick"):TEXT("SM_PH_Spade"))+FString::FromInt(Stufe);
 }
 // New UV-mapped CC0 tool meshes share the existing handle axis and grip pivot.
 // Before the asset import, keep the old hand/world/shadow meshes alive.
 if(!Neu.IsEmpty()&&FPackageName::DoesPackageExist(TEXT("/Game/KZ/Modelle/")+Neu))return Neu;
 return Original;
}
static constexpr float Vorn = 0, BasisZ = 2.9624f; // Blickseite; log10(917 cm) = Massstab der Szene
static constexpr float M2S = 100 / AKzWelt::W, WerkGr = .17f, LeuteGr = .147f, MenschGr = 1 / AKzWelt::W, HandGr = .56f; // Meter in Szene; Werke und Leute in Menschengroesse
static float Glatt(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3 - 2 * T); }
static FLinearColor Hex(const TCHAR* H) { return FLinearColor(FColor::FromHex(H)); }
static float Streu(int32 I) { return FMath::Frac(FMath::Sin(I * 12.9898f) * 43758.547f); }

FLinearColor AKzWelt::Farbe(int32 N)
{
	static const TCHAR* F[] = { TEXT("F2762E"), TEXT("F6C12D"), TEXT("2FA7A0"), TEXT("E4572E"), TEXT("4C7BD9"), TEXT("F0A03C"), TEXT("6BB04A"), TEXT("D9548C"), TEXT("38B0D9"), TEXT("9A6BE0") };
	const FLinearColor C = Hex(F[N % 10]); if (N < 10) return C; FLinearColor H = C.LinearRGBToHSV(); H.R = FMath::Fmod(H.R + (N / 10) * 17.f, 360.f); return H.HSVToLinearRGB();
}
FLinearColor AKzWelt::TurmFarbe(int32 K) { return K == 0 ? Hex(TEXT("A07A58")) : FMath::Lerp(Farbe(K - 1), Hex(TEXT("A07A58")), .25f); }
UStaticMesh* AKzWelt::Netz(const FString& N) const
{
	// Consistent adult montage workers and non-emissive cast-iron training station.
	const TCHAR* Verfeinert = N == TEXT("SM_F_Ganz") ? TEXT("SM_F_ArtGanz") : N == TEXT("SM_G_Lauf") ? TEXT("SM_Art_Lauf") : nullptr;
	if (Verfeinert) if (auto* NeueForm = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/KZ/Modelle/%s.%s"), Verfeinert, Verfeinert))) return NeueForm;
	// Refined bodywork preserves the exact original door/axle/coupling transforms.
	static const TCHAR* VanTeile[] = { TEXT("VBlech"), TEXT("VRest"), TEXT("VEnte"), TEXT("VRad"), TEXT("VTuerB"), TEXT("VTuerR"), TEXT("VTuerBL"), TEXT("VTuerRL"), TEXT("VFrontB"), TEXT("VFrontR"), TEXT("VFrontBL"), TEXT("VFrontRL") };
	for (const TCHAR* Teil : VanTeile) if (N == FString(TEXT("SM_G_")) + Teil) { const FString Kunst = FString(TEXT("SM_V14_")) + Teil; if (auto* NeueForm = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/KZ/Modelle/%s.%s"), *Kunst, *Kunst))) return NeueForm; }
	return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/KZ/Modelle/%s.%s"), *N, *N));
}
// Use a cohesive art-direction family while preserving original cooked mesh/material assets.
UMaterialInterface* AKzWelt::ArtMaterial(UMaterialInterface* Material) const
{
	if (!Material) return nullptr;
	const FString Name = Material->GetName();
	static const TCHAR* Palette[] = { TEXT("M_Natur"), TEXT("M_Gras"), TEXT("M_Laub"), TEXT("M_Ding"), TEXT("M_Eisen"), TEXT("M_Stoff"), TEXT("M_Haus"), TEXT("M_Grund"), TEXT("M_Garten"), TEXT("M_Himmel"), TEXT("M_Boden") };
	for (const TCHAR* Original : Palette) if (Name == Original) {
		const FString NeuName = FString(TEXT("M_Art_")) + Name.Mid(2);
		if (auto* Kunst = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/KZ/%s.%s"), *NeuName, *NeuName))) return Kunst;
		break;
	}
	return Material;
}
void AKzWelt::ArtOberflaechen(UStaticMeshComponent* Komponente) const
{
	if (!Komponente) return;
	for (int32 Slot = 0; Slot < Komponente->GetNumMaterials(); ++Slot) {
		auto* Alt = Komponente->GetMaterial(Slot); auto* Kunst = ArtMaterial(Alt);
		if (Kunst && Kunst != Alt) Komponente->SetMaterial(Slot, Kunst);
	}
}
UInstancedStaticMeshComponent* AKzWelt::Schar(const FString& N, bool bSchatten)
{
	UStaticMesh* M = Netz(N); if (!M) return nullptr; auto* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetStaticMesh(M); if (N.Contains(TEXT("_Laub")) || N == TEXT("SM_P_Gras") || N == TEXT("SM_P_Blume") || N == TEXT("SM_P_Busch")) { C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; } /* Blaetter sind im Streulicht sonst massive Klumpen */ ArtOberflaechen(C); C->NumCustomDataFloats = 5; C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(bSchatten);
	C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->RegisterComponent(); return C;
}
AKzWelt::AKzWelt()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Wurzel"); Kamera = CreateDefaultSubobject<UCameraComponent>("Kamera"); Kamera->SetupAttachment(RootComponent); Kamera->FieldOfView = 42; Kamera->bConstrainAspectRatio = false; Kamera->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV); Kamera->SetEnableFirstPersonScale(true); Kamera->SetFirstPersonScale(.72f); // Scaled first-person view models stay ahead of nearby walls without changing their apparent size
	Sonne = CreateDefaultSubobject<UDirectionalLightComponent>("Sonne"); Sonne->SetupAttachment(RootComponent); Sonne->SetMobility(EComponentMobility::Movable); Sonne->SetLightingChannels(true, true, false); Sonne->Intensity = 4.65f; Sonne->SetRelativeRotation(FRotator(-43, 32, 0)); Sonne->LightColor = FColor(255, 241, 218);
	Sonne->DynamicShadowDistanceMovableLight = 32000; Sonne->DynamicShadowCascades = 4; Sonne->CascadeDistributionExponent = 3.0f; Sonne->LightSourceAngle = 2.3f; Sonne->ShadowBias = .38f; Sonne->ShadowSlopeBias = .4f;
	Lampe = CreateDefaultSubobject<USpotLightComponent>("Lampe"); Lampe->SetupAttachment(Kamera); Lampe->SetMobility(EComponentMobility::Movable); Lampe->SetLightingChannels(true, false, false); Lampe->SetIntensityUnits(ELightUnits::Candelas); Lampe->SetIntensity(4.0f); Lampe->SetAttenuationRadius(650); Lampe->SetSourceRadius(9); Lampe->SetIndirectLightingIntensity(0); Lampe->SetVolumetricScatteringIntensity(0); Lampe->SetInnerConeAngle(28); Lampe->SetOuterConeAngle(55); Lampe->SetLightColor(FLinearColor(1, .88f, .72f)); Lampe->SetCastShadows(true); Lampe->SetVisibility(false);
	Licht = CreateDefaultSubobject<USkyLightComponent>("Licht"); Licht->SetupAttachment(RootComponent); Licht->SetMobility(EComponentMobility::Movable); Licht->bRealTimeCapture = true; Licht->MinOcclusion = .42f; Licht->OcclusionMaxDistance = 700; Licht->Intensity = 1.05f; Licht->bLowerHemisphereIsBlack = false;
	Dunst = CreateDefaultSubobject<UExponentialHeightFogComponent>("Dunst"); Dunst->SetupAttachment(RootComponent); Dunst->FogDensity = .0030f; Dunst->FogHeightFalloff = .02f; Dunst->StartDistance = 11000; Dunst->FogMaxOpacity = .62f; Dunst->DirectionalInscatteringLuminance = FLinearColor::Black;
	FPostProcessSettings& P = Kamera->PostProcessSettings; P.bOverride_BloomIntensity = true; P.BloomIntensity = .16f; P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .045f; P.bOverride_AmbientOcclusionIntensity = true; P.AmbientOcclusionIntensity = 1.03f; P.bOverride_DynamicGlobalIlluminationMethod = true; P.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::ScreenSpace; P.bOverride_AmbientOcclusionRadius = true; P.AmbientOcclusionRadius = 135;
	P.bOverride_ColorSaturation = true; P.ColorSaturation = FVector4(1.065, 1.065, 1.065, 1); P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1.035, 1.035, 1.035, 1); P.bOverride_ColorGainHighlights = true; P.ColorGainHighlights = FVector4(1.025, 1.0, .975, 1); P.bOverride_ColorGainShadows = true; P.ColorGainShadows = FVector4(1.0, .995, .985, 1); // Schatten neutral, sonst wirkt alles blau
	P.bOverride_ScreenSpaceReflectionIntensity = true; P.ScreenSpaceReflectionIntensity = 90; P.bOverride_ScreenSpaceReflectionQuality = true; P.ScreenSpaceReflectionQuality = 60; P.bOverride_ScreenSpaceReflectionMaxRoughness = true; P.ScreenSpaceReflectionMaxRoughness = .3f; P.bOverride_ReflectionMethod = true; P.ReflectionMethod = EReflectionMethod::ScreenSpace;
	Sonne->ContactShadowLength = .025f; Sonne->bEnableLightShaftBloom = true; Sonne->BloomScale = .035f; Sonne->BloomThreshold = .95f;
	P.bOverride_AutoExposureMethod = true; P.AutoExposureMethod = AEM_Manual; P.bOverride_AutoExposureApplyPhysicalCameraExposure = true; P.AutoExposureApplyPhysicalCameraExposure = false; P.bOverride_AutoExposureBias = true; P.AutoExposureBias = .12f;
}
void AKzWelt::BeginPlay()
{
	Super::BeginPlay(); RootComponent->SetWorldScale3D(FVector(W)); Traeger = Schar("SM_Traeger"); Platten = Schar("SM_Block"); AltT = Schar("SM_Traeger"); AltP = Schar("SM_Block"); Leute = Schar("SM_F_Ganz"); if (!Traeger || !Leute) { UE_LOG(LogTemp, Error, TEXT("KZFEHLER Modelle fehlen")); Traeger = nullptr; return; }
	for (int32 A = 0; A < 8; ++A) { auto* C = Schar(FreiNetz[A]); TArray<FTransform> Null; Null.Init(FTransform(FQuat::Identity, FVector(0, 0, -9000), FVector(.001)), FreiMax[A]); C->AddInstances(Null, false); FreiF[A].Init(FLinearColor(-1, 0, 0), FreiMax[A]); C->SetBoundsScale(50); Frei.Add(C); }
	for (int32 I = 0; I < 12; ++I) { MK.Add(Schar(I ? FString::Printf(TEXT("SM_M%d"), I) : FString(TEXT("SM_F_Ganz")))); MT.Add(I == 0 || I == 1 || I == 5 ? nullptr : Schar(FString::Printf(TEXT("SM_T%d"), I))); }
	auto Einzel = [this](const TCHAR* N, bool bSch) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Netz(N)); ArtOberflaechen(C); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetCastShadow(bSch); C->SetupAttachment(RootComponent); C->RegisterComponent(); return C; };
	Paris = NewObject<USceneComponent>(this); Paris->SetMobility(EComponentMobility::Movable); Paris->SetupAttachment(RootComponent); Paris->RegisterComponent(); for (const FString& N : FKzParis::Netze()) { auto* C = Schar(N, N != TEXT("SM_P_Boden") && N != TEXT("SM_P_Fern")); if (C) C->AttachToComponent(Paris, FAttachmentTransformRules::KeepRelativeTransform); if (C && (N == TEXT("SM_P_Gras") || N == TEXT("SM_P_Blume") || N == TEXT("SM_P_Busch") || N == TEXT("SM_P_Ente") || N == TEXT("SM_P_Stein"))) { const int32 Weit = N == TEXT("SM_P_Gras") ? 7000 : N == TEXT("SM_P_Busch") ? 40000 : 18000; C->SetCullDistances(Weit * 7 / 10, Weit); C->SetCastShadow(N == TEXT("SM_P_Busch")); } if (C && N.StartsWith(TEXT("SM_G_"))) C->SetCullDistances(26000, 32000); if (C && N.StartsWith(TEXT("SM_P_Laub"))) { if (N.StartsWith(TEXT("SM_P_LaubF"))) C->SetCastShadow(false); if (N.EndsWith(TEXT("6"))) { C->SetCullDistances(28000, 40000); C->SetCastShadow(false); } } PK.Add(C); }
	static const TCHAR* GN[] = { TEXT("Band"), TEXT("Motor"), TEXT("Weiche"), TEXT("Karren"), TEXT("Schleuder"), TEXT("Rohr"), TEXT("Nest"), TEXT("Strom"), TEXT("Rad"), TEXT("HantelBank"), TEXT("Lauf"), TEXT("Zulage") }; for (const TCHAR* N : GN) { auto* C = Schar(FString(TEXT("SM_G_")) + N); C->SetRelativeScale3D(FVector(1 / W)); C->SetBoundsScale(20); GK.Add(C); } GK.Add(Schar("SM_M5")); GK.Last()->SetRelativeScale3D(FVector(1 / W)); GK.Last()->SetBoundsScale(100); for (const TCHAR* N : { TEXT("SM_G_KurveL"), TEXT("SM_G_KurveR") }) { auto* C = Schar(N); C->SetRelativeScale3D(FVector(1 / W)); C->SetBoundsScale(20); GK.Add(C); } { auto* C = Schar(TEXT("SM_G_KarrenRad")); if(C) { C->SetRelativeScale3D(FVector(1 / W)); C->SetBoundsScale(20); } GK.Add(C); }
	KMast = Schar("SM_G_KranMast"); KMast->SetRelativeScale3D(FVector(1 / W)); for (const TCHAR* N : { TEXT("SM_G_KranKopf"), TEXT("SM_G_Katze"), TEXT("SM_G_Haken") }) { auto* C = Einzel(N, true); C->SetRelativeScale3D(FVector(1 / W)); KTeil.Add(C); } KabineBau(); FestBau();
	for (int32 T = 0; T < 7; ++T) { static const TCHAR* K[7] = { TEXT("SM_WF0"), TEXT("SM_WF1"), TEXT("SM_WF2"), TEXT("SM_WF3"), nullptr, TEXT("SM_G_BunkerErz"), TEXT("SM_G_BunkerKohle") }; static const TCHAR* V[7] = { nullptr, TEXT("SM_VF1"), TEXT("SM_VF2"), TEXT("SM_VF3"), nullptr, TEXT("SM_G_Schaufelrad"), TEXT("SM_G_Schaufelrad") }; for (int32 J = 0; J < 3; ++J) { const TCHAR* N = J == 1 ? V[T] : K[T]; (J == 0 ? MaK : J == 1 ? MaV : GeK).Add(N ? Schar(N) : nullptr); } }
	BandKupplung=Schar(TEXT("SM_Block"),false);BandKupplung->SetRelativeScale3D(FVector(1/W)); for(const TCHAR* N:{TEXT("SM_G_Esse"),TEXT("SM_G_Bank")}){auto* G=Schar(N);G->SetRelativeScale3D(FVector(1/W));HandStationGeist.Add(G);} for (int32 I = 0; I < 7; ++I) { if (I == 6) { LiftF = Einzel(TEXT("SM_G_LiftFuss"), true); LiftK = Einzel(TEXT("SM_G_LiftKorb"), true); LiftRitzel = Einzel(TEXT("SM_G_LiftRitzel"), true); if(LiftRitzel) LiftRitzel->SetRelativeScale3D(FVector(1 / W)); for (auto& C : { LiftF, LiftK }) C->SetRelativeTransform(FTransform(FRotator::ZeroRotator, FVector(LiftOrt().X, 0, .02) * M2S, FVector(1 / W))); break; } static const TCHAR* N[3] = { TEXT("SM_G_Rampe"), TEXT("SM_G_Rampe"), TEXT("SM_G_Esse") }; const FVector2D O = I < 4 ? Kz::ZellOrt(Kz::AderY[I] * Kz::BX + Kz::AderX) : FVector2D(AktOrt(I == 4 ? 0 : 1)); auto* C = Einzel(I < 4 ? N[I / 2] : I == 4 ? N[2] : TEXT("SM_G_Bank"), true); if (I < 4) Rampen.Add(C); else HandStationen.Add(C); C->SetRelativeTransform(FTransform(FRotator(0, I < 4 ? 180 : I == 4 ? 0 : 180, 0), FVector(O, .02) * M2S, FVector(1 / W))); }
	for(int32 H=2;H<FKzStand::HandWerkMax;++H){auto* C=Einzel((H&1)?TEXT("SM_G_Bank"):TEXT("SM_G_Esse"),true);HandStationen.Add(C);if(C){C->SetRelativeTransform(FTransform(FRotator(0,(H&1)?180:0,0),FVector(10000,10000,-1000)*M2S,FVector(1/W)));C->SetVisibility(false,true);}}
	Passanten = Schar("SM_F_Gast"); Autos = Schar("SM_D9"); Boote = Schar("SM_P_Boot"); for (auto* C : { Passanten.Get(), Autos.Get(), Boote.Get() }) { const int32 An = C == Passanten ? 88 : C == Autos ? 88 : 6; TArray<FTransform> T; T.Init(FTransform(FVector(0, 0, -9000)), An); C->AddInstances(T, false); for (int32 J = 0; J < An; ++J) { const float X = .55f + .7f * Streu(J * 5 + 2); Setz(C, J, C == Boote ? FLinearColor::White : (C == Passanten ? FLinearColor(X, .5f + .5f * Streu(J * 7), .45f + .5f * Streu(J * 11)) * .4f : FLinearColor(X, .5f + .7f * Streu(J * 7), .5f + .7f * Streu(J * 11)))); } C->SetBoundsScale(200); C->AttachToComponent(Paris, FAttachmentTransformRules::KeepRelativeTransform); }
	Kabine = Einzel(TEXT("SM_P_Aufzug"), true); Kabine->SetRelativeScale3D(FVector(1 / W)); PlatzNetz = Einzel(TEXT("SM_P_Platz"), true); PlatzNetz->SetRelativeScale3D(FVector(1 / W)); PlatzNetz->SetRelativeLocation(PlatzOrt()); 
	for (int32 X = 0; X < 21; ++X) for (int32 Y = 0; Y < 21; ++Y) { const FString N = FString::Printf(TEXT("SM_S_%02d_%02d"), X, Y); if (!FPackageName::DoesPackageExist(TEXT("/Game/KZ/Modelle/") + N)) continue; auto* C = Einzel(*N, true); C->AttachToComponent(Paris, FAttachmentTransformRules::KeepRelativeTransform); C->SetRelativeScale3D(FVector(1)); Kacheln.Add(C); }
	for (const TCHAR* N : { TEXT("SM_F_ArtRumpf2"), TEXT("SM_F_ArtTuch"), TEXT("SM_F_ArtArmR"), TEXT("SM_F_ArtBein2"), TEXT("SM_F_ArtArmL") }) { auto* C = Schar(N); C->SetRelativeScale3D(FVector(1 / W)); C->SetBoundsScale(100); FT.Add(C); } for (int32 I = 0; I < Kz::ZeugAlle; ++I) { auto* C = Schar(ArtZeugNetz(I)); C->SetRelativeScale3D(FVector(1 / W)); C->SetBoundsScale(100); FZ.Add(C); }
    // Project uses cascaded shadows, not VSM: keep ordinary world meshes hidden from the owning camera but casting hidden shadows.
    auto Schatt=[this](const FString& N){auto* C=Schar(N,true);C->SetRelativeScale3D(FVector(1/W));C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);C->SetOwnerNoSee(true);C->SetCastHiddenShadow(true);C->SetBoundsScale(4);return C;};
    for(const TCHAR* N:{TEXT("SM_F_ArtRumpf2"),TEXT("SM_F_ArtTuch"),TEXT("SM_F_ArtArmR"),TEXT("SM_F_ArtBein2"),TEXT("SM_F_ArtArmL")})SchattenFT.Add(Schatt(N));for(int32 I=0;I<Kz::ZeugAlle;++I)SchattenFZ.Add(Schatt(ArtZeugNetz(I)));
	// View-model positions are reprojected by UE's first-person rendering path. Bind
	// texture sampling to interpolated original mesh vertices instead of rebuilding
	// local positions from the transformed pixel/world coordinates during a swing.
	const bool bLegacyHandMaterial=FParse::Param(FCommandLine::Get(),TEXT("KzLegacyHandMaterial"))&&FParse::Param(FCommandLine::Get(),TEXT("KzToolQA"));
	if(!bLegacyHandMaterial){ for(const TCHAR* T: { TEXT("Ding"),TEXT("Stoff"),TEXT("Eisen") }) {const FString A=FString(TEXT("M_Art_Hand"))+T; if(!LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/KZ/%s.%s"),*A,*A)))UE_LOG(LogTemp,Error,TEXT("KZTOOL Handmaterial fehlt: %s"),*A);} }
	auto InHand = [&](const TCHAR* N) { auto* C = Einzel(N, false);
		if(!bLegacyHandMaterial) for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot){if(auto* M=C->GetMaterial(Slot)){const FString A=M->GetName(); for(const TCHAR* T:{TEXT("Ding"),TEXT("Stoff"),TEXT("Eisen")}) if(A==FString(TEXT("M_Art_"))+T||A==FString(TEXT("M_"))+T){const FString B=FString(TEXT("M_Art_Hand"))+T;if(auto* Fixed=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/KZ/%s.%s"),*B,*B)))C->SetMaterial(Slot,Fixed);break;}}}
		C->AttachToComponent(Kamera, FAttachmentTransformRules::KeepRelativeTransform); C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson); C->SetLightingChannels(false, true, false); C->SetAffectDynamicIndirectLighting(false); C->SetAffectDistanceFieldLighting(false); C->SetRelativeScale3D(FVector(HandGr / W)); C->SetVisibility(false); return C; }; HandR = InHand(TEXT("SM_F_MittHandR")); HandL = InHand(TEXT("SM_F_MittHandL")); HandLIdle = InHand(TEXT("SM_F_MittHandLIdle")); for (int32 I = 0; I < Kz::ZeugAlle; ++I) HandZ.Add(InHand(*ArtZeugNetz(I))); Klumpen = InHand(TEXT("SM_G_Klumpen")); MineBau(); LagerBau();
	Boden = Einzel(TEXT("SM_Block"), false); Boden->SetRelativeScale3D(FVector(900, 900, .1)); Boden->SetRelativeLocation(FVector(0, 0, -5.2)); MB = UMaterialInstanceDynamic::Create(ArtMaterial(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/KZ/M_Boden.M_Boden"))), this); Boden->SetMaterial(0, MB);
	Scheibe = Einzel(TEXT("SM_Scheibe"), false); Himmel = Einzel(TEXT("SM_Himmel"), false); Himmel->SetRelativeScale3D(FVector(700)); MH = Himmel->CreateDynamicMaterialInstance(0);
	for (int32 I = 0; I < 26; ++I) { Deko.Add(Einzel(I < 13 ? TEXT("SM_Wolke") : TEXT("SM_Fels"), I >= 13)); if (I < 13 && Deko.Last()) Deko.Last()->SetHiddenInGame(true); } /* Wolken kommen jetzt aus dem Himmelsbild */
}
FVector AKzWelt::WerkOrt(int32 I) const { return WerkPunkt(I) * M2S; } 
FVector AKzWelt::WerkPunkt(int32 I) const { if(I<0||I>3)return AktOrt(I); FVector Best(10000,10000,-1000); for(int32 H=I>0?1:0;H<FKzStand::HandWerkMax;H+=2)if(WerkAktZelle[H]>=0){const FVector P(Kz::ZellOrt(WerkAktZelle[H]),0);if(FVector::DistSquared2D(P,Fuesse/100)<FVector::DistSquared2D(Best,Fuesse/100))Best=P;}return Best; }
FVector AKzWelt::AktOrt(int32 I) { static const FVector O[7] = { { 114, -16, 0 }, { 114, 16, 0 }, { 114, 16, 0 }, { 114, 16, 0 }, { 73, 0, 0 }, { 122, -22, 0 }, { 122, 22, 0 } }; return O[FMath::Clamp(I, 0, 6)]; }
FVector AKzWelt::PultOrt() { return FVector(4.2, 0, .02); }
FVector AKzWelt::PlatzOrt() { return FVector(FKzParis::PlatzX, 0, 0) * M2S; }
static const FVector ParisNeu(118, 62, 0); // Meter: beim naechsten Turm steht das kleine Paris um den alten Turm herum
// Stadt aufbauen. Beim K-ten Turm ist sie zehn hoch K mal kleiner, die Baustelle bleibt frei
void AKzWelt::Stadt(int32 K)
{
	if (StadtK == K) return; StadtK = K; const float Sk = FMath::Pow(10.f, (float)-K); TArray<TArray<FTransform>> T; TArray<TArray<FLinearColor>> F; T.SetNum(PK.Num()); F.SetNum(PK.Num());
	auto Passt = [&](const FVector& O, float Rand) { if (!K) return true; const FVector P = O * Sk + ParisNeu; return P.X < -80 - Rand || P.X > 165 + Rand || FMath::Abs(P.Y) > 78 + Rand || (P.X > 106 && FMath::Abs(P.Y) > 45 + Rand); };
	if (K < 3) for (const FKzParis::FDing& D : FKzParis::Get().Dinge) { if (D.Netz != FKzParis::BodenNr && !Passt(D.Ort, 0)) continue; T[D.Netz].Add(FTransform(FRotator(0, D.Dreh, 0), D.Ort * 100, D.Gr)); F[D.Netz].Add(D.F); }
	for (int32 I = 0; I < PK.Num(); ++I) if (PK[I]) { PK[I]->ClearInstances(); if (!T[I].Num()) continue; PK[I]->AddInstances(T[I], false); for (int32 J = 0; J < F[I].Num(); ++J) Setz(PK[I], J, F[I][J]); PK[I]->MarkRenderStateDirty(); }
	for (auto& C : Kacheln) { const FBoxSphereBounds B = C->GetStaticMesh()->GetBounds(); C->ComponentTags.Reset(); if (K >= 3 || !Passt(B.Origin / 100, FMath::Max(B.BoxExtent.X, B.BoxExtent.Y) / 100 * Sk)) C->ComponentTags.Add("weg"); }
}
void AKzWelt::StadtLeben(float Dt)
{
	const FKzParis& Pa = FKzParis::Get(); const bool b = !bMine && StadtK >= 0 && StadtK < 1 && Pa.Autos.Num() && Pa.Fuss.Num() && Pa.Boot.Num(); for (auto* C : { Passanten.Get(), Autos.Get(), Boote.Get() }) C->SetVisibility(b); if (!b) return; TArray<FTransform> P, A, B;
	auto Auf = [&Pa](const FKzParis::FWeg& Weg, float S, bool bRueck, float Seite, float Z, float Gr) { const float L = Weg.Laenge(), Q = FMath::Fmod(FMath::Fmod(S, L) + L, L); float D = 0; const FVector2f O = Weg.Bei(bRueck ? L - Q : Q, D); if (bRueck) D += 180; const float R = FMath::DegreesToRadians(D); return FTransform(FRotator(0, D, 0), FVector(O.X - FMath::Sin(R) * Seite, O.Y + FMath::Cos(R) * Seite, Z + Pa.Hoehe(O.X, O.Y)) * 100, FVector(Gr)); };
	for (int32 I = 0; I < 88; ++I) { const auto& Weg = Pa.Fuss[I % Pa.Fuss.Num()]; const float V = .9f + .7f * Streu(I), S = Uhr * V + Streu(I * 3) * Weg.Laenge(); P.Add(FTransform(FRotator(0, 0, FMath::Sin(Uhr * V * 3.2f + I) * 4)) * Auf(Weg, S, I & 1, .4f, .12f + FMath::Abs(FMath::Cos(Uhr * V * 3.2f + I)) * .03f, 1.2f + .2f * Streu(I * 13))); }
	for (int32 I = 0; I < 88; ++I) { const int32 N = Pa.Autos.Num(); const auto& Weg = Pa.Autos[I % N]; A.Add(Auf(Weg, Uhr * (8 + 4 * Streu(I % N)) + (I / N + .5f * (I & 1)) * Weg.Laenge() / 4, (I / N) & 1, 2.1f, .13f, 4.2f)); }
	for (int32 I = 0; I < 6; ++I) { const auto& Weg = Pa.Boot[0]; B.Add(Auf(Weg, Uhr * 4.5f + I * Weg.Laenge() / 6, I & 1, 20, .3f + .1f * FMath::Sin(Uhr + I), 1)); }
	Passanten->BatchUpdateInstancesTransforms(0, P, false, false, true); Autos->BatchUpdateInstancesTransforms(0, A, false, false, true); Boote->BatchUpdateInstancesTransforms(0, B, false, false, true);
}
FLinearColor AKzWelt::Tuch(int32 I) { static const FLinearColor F[8] = { { .80f, .08f, .06f }, { .95f, .62f, .05f }, { .08f, .42f, .85f }, { .12f, .60f, .20f }, { .62f, .16f, .75f }, { .05f, .65f, .65f }, { .95f, .35f, .55f }, { .9f, .9f, .85f } }; return I == -7 ? F[0] : F[(((I % 7) + 7) % 7) + 1]; }
// Spielfiguren: Rumpf, Halstuch, Arme, Beine und das Werkzeug in der rechten Hand
void AKzWelt::Menschen(float Dt)
{
	TArray<FTransform> T[5], Z[Kz::ZeugAlle], ST[5], SZ[Kz::ZeugAlle]; TArray<FLinearColor> F,SF; FahrE.Reset();
	auto Hieb = [](float Ph) { const float f = FMath::Frac(Ph); return f < .08f ? 1.f : f < .62f ? FMath::Lerp(1.f, -1.f, Glatt(.08f, .62f, f)) : f < .84f ? -1.f : FMath::Lerp(-1.f, 1.f, FMath::Pow((f - .84f) / .16f, 2.2f)); }; // Treffer, ausholen, halten, zuschlagen
	auto Mal = [&](const FVector& P, float Dreh, float Tempo, float Gang, float An, float Sch, int32 Zg, const FLinearColor& Tu,bool bNurSchatten=false)
	{
		auto& OT=bNurSchatten?ST:T; auto& OZ=bNurSchatten?SZ:Z; auto& OF=bNurSchatten?SF:F; const float Au = FMath::Clamp(Tempo / 4.5f, 0.f, 1.f), Sw = FMath::Sin(Gang), H = FMath::Abs(FMath::Cos(Gang)) * 3.2f * Au + FMath::Sin(Uhr * 1.7f + P.X) * .28f * (1 - Au);
		const FTransform K(FRotator(0, Dreh, 0), P * 100 + FVector(0, 0, H));
		// Lean around the hips rather than rotating the whole worker around their feet.
		const bool bHandStaff=Tempo<0.f,bStaffForge=bHandStaff&&Tempo> -1.5f; const FQuat Lean = (bHandStaff?FRotator(-6,0,0):FRotator(-4 * Au - An * (6 + 5 * Sch), An * 3 * Sch, Sw * 2.4f * Au)).Quaternion(); const FVector Huefte(0, 0, 82);
		const FTransform Ober = FTransform(Lean, Huefte - Lean.RotateVector(Huefte)) * K; OT[0].Add(Ober); OT[1].Add(Ober); OF.Add(Tu);
		const bool bGrab = Zg >= Kz::ZeugZahl; const float StaffBack=FMath::Clamp((1.f-Sch)*.5f,0.f,1.f); const float Rr = bHandStaff?FMath::Lerp(bStaffForge?78.f:97.f,FMath::Lerp(bStaffForge?78.f:111.5f,bStaffForge?92.f:145.f,StaffBack),An):FMath::Lerp(8 - Sw * 28 * Au, (bGrab ? 52.f : 64.f) - 25 * Sch, An), Rl = bHandStaff?10.f:FMath::Lerp(6 + Sw * 27 * Au, (bGrab ? 40.f : 45.f) - 20 * Sch, An);
		const FTransform R = FTransform(bHandStaff?FRotator(Rr,0,0):FRotator(Rr,-4*An,FMath::Lerp(-8.f,-5.f,An)),FVector(0,23,120))*Ober;
		OT[2].Add(R); OT[4].Add(FTransform(FRotator(Rl, 7 * An, FMath::Lerp(8.f, 5.f, An)), FVector(0, -23, 120)) * Ober);
		OT[3].Add(FTransform(FRotator(Sw * 28 * Au + 3 * An, 0, 0), FVector(0, 10.5, 80)) * K);
		OT[3].Add(FTransform(FRotator(-Sw * 28 * Au - 3 * An, 0, 0), FVector(0, -10.5, 80)) * K);
		if (Zg >= 0) { /* Stationary employees retain the same grip while using a station-specific striking arc. */ const float ToolPitch=bHandStaff?(FMath::Lerp(0.f,FMath::Lerp(-90.f,bStaffForge?-68.f:-45.f,StaffBack),An)-Rr+6.f):-90.f; OZ[FMath::Clamp(Zg, 0, Kz::ZeugAlle - 1)].Add(FTransform(FRotator(ToolPitch,0,0),FVector(2,0,-49))*R); }
	};
	for (FKzFigur& G : Figuren)
	{
		const FVector Alt = G.Ist; if (G.bIch || G.bWindeRide || FVector::Dist(G.Ist, G.Soll) > 25) { G.Ist = G.Soll; G.Dreh = G.SollDreh; } else { G.Ist = FMath::VInterpTo(G.Ist, G.Soll, Dt, 12); G.Dreh += FMath::FindDeltaAngleDegrees(G.Dreh, G.SollDreh) * FMath::Min(1.f, Dt * 12); }
		const float V = Dt > 0 ? FMath::Min(16.f, FVector::Dist2D(Alt, G.Ist) / Dt) : 0; G.Tempo = FMath::FInterpTo(G.Tempo, V, Dt, 8); G.Gang += G.Tempo * Dt * 1.55f / (1 + G.Tempo * .02f); G.Schlag = G.Hand >= 0 ? G.Schlag + Dt : 0; G.Arbeit = FMath::FInterpTo(G.Arbeit, G.Hand >= 0 && G.Hand != 16 ? 1.f : 0.f, Dt, 8); if (!bLauf || (G.bIch && (TrainingArt >= 0 || bImAuto || bKranAn))) continue; const bool bNurSchatten=G.bIch&&(!bVonAussen||FVector::DistSquared(Kamera->GetComponentLocation(),Augen)<FMath::Square(90.0)); if (G.Hand == 16) { if(SharedWagenOrt<0)FahrE.Add(FTransform(FRotator(0, G.Dreh, 0), G.Ist * 100)); continue; }
		float Sch = G.bIch ? SchwW : 0; if (!G.bIch && G.Arbeit > .01f) Sch = Hieb(G.Schlag / .9f); Mal(G.Ist,G.Dreh,G.bWindeRide?0.f:G.Tempo,G.Gang,G.bWindeRide?0.f:G.Arbeit,G.bWindeRide?0.f:Sch,G.bWindeRide?-1:G.Zeug,Tuch(G.Id),bNurSchatten);
	}
	if (bLauf) for (const FArbeiter& A : Arbeiter) if ((A.P.X > 3000) == bMine) Mal(A.P, A.Dreh, A.Tempo, A.Gang, A.An, Hieb(A.Ph), A.Zeug, A.F);
	auto Leg = [this](UInstancedStaticMeshComponent* C, const TArray<FTransform>& X, const TArray<FLinearColor>* Fa) { if (C->GetInstanceCount() != X.Num()) { C->ClearInstances(); C->AddInstances(X, false); for (int32 I = 0; I < X.Num(); ++I) Setz(C, I, FLinearColor::White); } else if (X.Num()) C->BatchUpdateInstancesTransforms(0, X, false, false, true); if (Fa) for (int32 I = 0; I < X.Num(); ++I) Setz(C, I, (*Fa)[I]); };
	for (int32 I = 0; I < 5; ++I) Leg(FT[I], T[I], I == 1 ? &F : nullptr); for (int32 I = 0; I < Kz::ZeugAlle; ++I) Leg(FZ[I], Z[I], nullptr);
    for(int32 I=0;I<SchattenFT.Num();++I)Leg(SchattenFT[I],ST[I],I==1?&SF:nullptr);for(int32 I=0;I<SchattenFZ.Num();++I)Leg(SchattenFZ[I],SZ[I],nullptr);
}
// Eigene Knubbelhaende im Bild. SchwW: -1 ganz ausgeholt, 0 Ruhe, 1 Treffer. Alles liegt nah an der Kamera, damit das Werkzeug nicht in Waenden steckt
int32 AKzWelt::EigenSchattenInstanzen() const {int32 N=0;for(const auto& C:SchattenFT)if(C)N+=C->GetInstanceCount();return N;}
bool AKzWelt::EigenSchattenKonfigOK() const {for(const auto& C:SchattenFT)if(!C||!C->CastShadow||!C->bOwnerNoSee||!C->bCastHiddenShadow||C->FirstPersonPrimitiveType!=EFirstPersonPrimitiveType::None)return false;return SchattenFT.Num()==5;}
FString AKzWelt::HeldToolQAInfo() const
{
	if(!HandZ.IsValidIndex(MeinZeug)||!HandZ[MeinZeug]||!HandZ[MeinZeug]->GetStaticMesh())return TEXT("missing");
	const UStaticMeshComponent* C=HandZ[MeinZeug]; FString Result=FString::Printf(TEXT("%s visible=%d"),*C->GetStaticMesh()->GetName(),C->IsVisible()?1:0);
	for(int32 Slot=0;Slot<C->GetNumMaterials();++Slot)if(auto* M=C->GetMaterial(Slot))Result+=TEXT(" ")+M->GetName();
 if(FParse::Param(FCommandLine::Get(),TEXT("KzToolQAPH"))){const bool WorldOK=FZ.IsValidIndex(MeinZeug)&&FZ[MeinZeug]&&FZ[MeinZeug]->GetStaticMesh()==C->GetStaticMesh();const bool ShadowOK=SchattenFZ.IsValidIndex(MeinZeug)&&SchattenFZ[MeinZeug]&&SchattenFZ[MeinZeug]->GetStaticMesh()==C->GetStaticMesh();Result+=FString::Printf(TEXT(" worldmatch=%d shadowmatch=%d"),WorldOK,ShadowOK);}
 return Result;
}
void AKzWelt::Haende(float Dt)
{
    if(PoseT>=0&&QAPoseZeug>=0&&QAPoseZeug<Kz::ZeugAlle) MeinZeug=QAPoseZeug;
	static constexpr float Nah = .5f; const bool b = bLauf && MeinZeug >= 0 && TrainingArt < 0 && !bVonAussen && !bKranAn && !bImAuto; HandR->SetVisibility(b); HandL->SetVisibility(b && MeinZeug >= Kz::ZeugZahl); HandLIdle->SetVisibility(b && MeinZeug < Kz::ZeugZahl); for (int32 I = 0; I < HandZ.Num(); ++I) HandZ[I]->SetVisibility(b && I == MeinZeug); SchlagT += Dt;
	const float Zu = FMath::Clamp(SchlagD * .17f, .09f, .15f), Halt = .07f; if (SchlagVor >= 0 && SchlagVor < Zu && SchlagT > Halt) { if (!bSchlagLos) { bSchlagLos = true; SchwA = SchwW; } SchwW = FMath::Lerp(SchwA, 1.f, FMath::Pow(1 - SchlagVor / Zu, 2.4f)); }
	else { bSchlagLos = false; if (SchlagT < Halt) SchwW = FMath::FInterpTo(SchwW, 1, Dt, 60); else SchwW = FMath::FInterpTo(SchwW, SchlagVor >= 0 ? -1.f : 0.f, Dt, SchlagVor >= 0 ? 4.6f / FMath::Max(.2f, SchlagD - Zu - Halt) : 6.5f); }
	if (PoseT >= 0) { SchlagT = PoseT; SchwW = PoseW; } if (SchlagVor >= 0) GrabD = SchlagD;
	if (!b) { BlickAlt = Blick; Klumpen->SetVisibility(false); return; } if (ZeugAlt != MeinZeug) { ZeugAlt = MeinZeug; WechselT = 0; } WechselT += Dt; const float We = 1 - Glatt(0, .38f, WechselT);
	{ const FRotator Q = (Blick - BlickAlt).GetNormalized(); BlickAlt = Blick; const double M = Dt > 0 ? 1 / FMath::Max(Dt, .004f) : 0; Traeg = FMath::Vector2DInterpTo(Traeg, FVector2D(FMath::Clamp(Q.Yaw * M / 90, -1., 1.), FMath::Clamp(Q.Pitch * M / 90, -1., 1.)), Dt, 8); }
	const FKzFigur* Ich = Figuren.FindByPredicate([](const FKzFigur& F) { return F.bIch; }); const float Au = Ich ? FMath::Clamp(Ich->Tempo / 6, 0.f, 1.2f) : 0, G = Ich ? Ich->Gang : 0, At = FMath::Sin(Uhr * 1.5f) * .4f, Aus = FMath::Max(0.f, -SchwW), Tr = FMath::Max(0.f, SchwW), Be = SchlagT < .22f ? FMath::Sin(SchlagT * 62) * FMath::Exp(-SchlagT * 17) : 0;
	const FVector Wo(FMath::Sin(G) * .9f * Au, FMath::Sin(G) * 1.8f * Au - Traeg.X * 2.6, FMath::Abs(FMath::Cos(G)) * 1.5f * Au + At - Traeg.Y * 1.8 - 24 * We); const FRotator Wr(-26 * We - Traeg.Y * 2, Traeg.X * 3, FMath::Sin(G) * 2.2f * Au + Traeg.X * 3); const int32 GrabS = MeinZeug >= Kz::ZeugZahl ? (MeinZeug - Kz::ZeugZahl) / 2 : -1; const bool bSchaufel = GrabS >= 0 && !((MeinZeug - Kz::ZeugZahl) & 1), bLang = GrabS >= 0 && GrabS < (bSchaufel ? 3 : 2), bPress = GrabS >= 0 && !bLang; const FVector Gf = FVector(6.2f, 1.2f, 2) * HandGr; FTransform R, L; float Klump = 0;
	if (bSchaufel && bLang) // Schaufel: einstechen, anheben, nach links wegwerfen
	{
		const float Zs = SchlagT * FMath::Max(1.f, 1.05f / GrabD), Heb = Zs < .75f ? Glatt(.07f, .30f, Zs) * (1 - Glatt(.46f, .75f, Zs)) : 0, Wurf = Zs < .75f ? Glatt(.27f, .42f, Zs) * (1 - Glatt(.5f, .75f, Zs)) : 0; Klump = Zs > .06f && Zs < .40f && bGraebt ? 1 : 0;
		R = FTransform(FRotator(20 + 14 * Aus - 30 * Tr + 26 * Heb, -10 - 8 * Aus - 34 * Wurf, -8 - 40 * Wurf), FVector(42 - 8 * Aus + 15 * Tr - 6 * Heb, 19 + 2 * Aus - 7 * Tr - 12 * Wurf, -16 + 5 * Aus - 6 * Tr + 9 * Heb));
	}
	else if (bPress) { const float An = SchlagVor >= 0 ? 1 : Tr, Ru = An * FMath::Sin(Uhr * 85) * .4f; R = FTransform(FRotator((bSchaufel ? -16 : -4) + 3 * Be, -9, 1.6f * Ru), FVector(38 + 6 * An + 3 * SchwW + Ru, 17 - 2 * An, -19 + .4f * Ru)); } // Spaten und Bohrer: mit beiden Haenden andruecken
	else if (bLang || MeinZeug < 2 || MeinZeug == 6) R = FTransform(FRotator(24 + 40 * Aus - 62 * Tr + 5 * Be, -10 - 10 * Aus - 7 * Tr, -8 - 10 * Aus + 4 * Tr), FVector(43 - 5 * Aus + 11 * Tr, 20 + 3 * Aus - 7 * Tr, -16 + 8 * Aus + 1 * Tr + .8f * Be)); // Hammer und Spitzhacke: weit ueber die Schulter
	else if (MeinZeug < 4) R = FTransform(FRotator(22 + 6 * Aus - 24 * Tr, -10, -8 + 46 * Aus - 52 * Tr + 4 * Be), FVector(44 + 5 * FMath::Abs(SchwW), 19 - 4 * FMath::Abs(SchwW), -15 + 2 * Aus)); // Zange und Schluessel: ansetzen und drehen
	else { const float An = SchlagVor >= 0 ? 1 : Tr, Ru = An * FMath::Sin(Uhr * 85) * (MeinZeug == 4 ? .45f : .12f); R = FTransform(FRotator(5 + 3 * Be, -9, 2 * Ru), FVector(42 + 7 * An + 3 * SchwW + Ru, 18 - 3 * An, -15 + .4f * Ru)); } // Druckluft und Brenner: andruecken und halten
	auto Fein = [&](FTransform& T, float Sp) { T.SetRotation((T.Rotator() + Wr).Quaternion()); T.AddToTranslation(FVector(Wo.X * Sp, Wo.Y, Wo.Z)); }; Fein(R, 1);
	const FTransform Z = FTransform(bLang ? FRotator(-38, 0, 0) : FRotator::ZeroRotator, Gf) * R;
	// Der Unterarm kommt immer vom Ellenbogen unten ausserhalb des Bildes, egal wie das Werkzeug kippt
	auto Arm = [&Wo](const FVector& P, const FVector& Eb, const FVector& Gr, float Roll) { FRotator Q = (P - Eb - Wo).Rotation(); Q.Roll = Roll; return FTransform(Q, P - Q.RotateVector(Gr)); };
	if (GrabS >= 0) L = Arm(Z.TransformPosition(bLang ? FVector(0, 0, 11) : FVector(12.3f, 0, .5f)), FVector(0, -25, -36), FVector(Gf.X, -Gf.Y, Gf.Z), 14); else { L = FTransform(FRotator(18 + 8 * Tr - 6 * Aus, 16, 12), FVector(41 + 3 * Tr - 2 * Aus, -20 + 4 * Tr, -17 + 1.5f * Tr + 1.5f * Aus)); Fein(L, -1); }
	if (GrabS >= 0 || MeinZeug < 2 || MeinZeug == 6) R = Arm(Z.GetLocation(), FVector(0, 26, -36), Gf, -10);
	auto Setze = [](UStaticMeshComponent* C, const FTransform& T, float Gr) { C->SetRelativeLocationAndRotation((T.GetLocation() + FVector(13, 0, -6)) * Nah / W, T.GetRotation()); C->SetRelativeScale3D(FVector(Gr * Nah / W)); }; Setze(HandR, R, HandGr); Setze(HandL, L, HandGr); Setze(HandLIdle, L, HandGr); if (HandZ.IsValidIndex(MeinZeug)) Setze(HandZ[MeinZeug], Z, bLang ? .36f : HandGr);
	Klumpen->SetVisibility(Klump > 0); if (Klump > 0) Setze(Klumpen, FTransform(FRotator(20, 40, 0) + Z.Rotator(), Z.TransformPosition(FVector(1.4, 0, 28.5))), .072f);
}
void AKzWelt::Setz(UInstancedStaticMeshComponent* C, int32 I, const FLinearColor& F, float Glut) const { const float D[5] = { F.R, F.G, F.B, 0, Glut }; if (C->NumCustomDataFloats == 5 && C->PerInstanceSMCustomData.IsValidIndex(I * 5 + 4) && !FMemory::Memcmp(&C->PerInstanceSMCustomData[I * 5], D, sizeof(D))) return; /* unveraendert, nichts hochladen */ C->SetCustomData(I, MakeArrayView(D, 5), false); }
static float Ton(int32 I) { return .84f + .3f * Streu(I * 3 + 1); }
static const FVector AltOrt(FVector(118, 62, 0) * M2S);
// Der fertige Turm bleibt als kleines Modell neben dem naechsten stehen
void AKzWelt::Alt(int32 K)
{
	AltT->ClearInstances(); AltP->ClearInstances(); if (K < 0) return; const FKzTurm& T = FKzTurm::Get(); TArray<FTransform> A, B; for (int32 I = 0; I < T.Teile.Num(); ++I) (T.Teile[I].bPlatte ? B : A).Add(T.Lage(I)); AltT->AddInstances(A, false); AltP->AddInstances(B, false);
	const FLinearColor F = TurmFarbe(K); for (int32 I = 0; I < A.Num(); ++I) Setz(AltT, I, F * Ton(I)); for (int32 I = 0; I < B.Num(); ++I) Setz(AltP, I, FKzTurm::Farbe(I, F) * Ton(I) * .9f); AltT->MarkRenderStateDirty(); AltP->MarkRenderStateDirty(); for (auto* C : { AltT.Get(), AltP.Get() }) C->SetRelativeTransform(FTransform(FQuat::Identity, AltOrt, FVector(.1)));
}
void AKzWelt::Neu(const FKzStand& S) { WerkStationen(S); ModulKontakte.Reset(); Gier = 35; Neig = -16; Abst = 1; AnzTurm = S.Turm; Ueb = -1; TeileN = 0; Heiss.Reset(); if (Traeger) { Traeger->ClearInstances(); Platten->ClearInstances(); Alt(S.Turm - 1); Stadt(S.Turm); } Fluege.Reset(); Teile.Reset(); GoldT = -1; LeuteN = -1; KranT = -1; KranM = FModul(); KH = FKranH(); KranM.B = S.KranAuto() ? S.KranFertig() : S.Gesetzt; KranH = 0; }

void AKzWelt::Bau(const FKzStand& S, float Dt)
{
	const FKzTurm& T = FKzTurm::Get(); const int32 Alle = T.Teile.Num(); const FLinearColor F = TurmFarbe(AnzTurm);
	if (Ueb < 0 && S.Turm > AnzTurm) { UebDauer = S.Turm - AnzTurm > 1 ? 1.3f : 3.4f; AnzTurm = S.Turm - 1; Ueb = 0; Alt(AnzTurm); Traeger->ClearInstances(); Platten->ClearInstances(); TeileN = 0; Heiss.Reset(); KranT = -1; KranM = FModul(); KH = FKranH(); Feier(); if (BeiNeuemTurm) BeiNeuemTurm(); }
	if (Ueb >= 0)
	{
		Ueb += Dt / UebDauer; const float E = Glatt(.25f, 1, Ueb), Sk = FMath::Pow(10.f, -E); for (auto* C : { AltT.Get(), AltP.Get() }) C->SetRelativeTransform(FTransform(FQuat::Identity, AltOrt * E, FVector(Sk)));
		if (Ueb >= 1) { Ueb = -1; ++AnzTurm; Stadt(AnzTurm); } Ziel = FVector(0, 0, 100); return;
	}
	if (S.Anteil() * Alle < KranM.B - 1) { KranT = -1; KranM = FModul(); } Kran(S, Dt); const int32 N = KranM.B; // auf dem Turm steht nur, was der Kran abgesetzt hat
	if (N < TeileN) { Traeger->ClearInstances(); Platten->ClearInstances(); TeileN = 0; Heiss.Reset(); }
	if (N > TeileN)
	{
		TArray<FTransform> A, B; TArray<int32> Ia, Ib; for (int32 I = TeileN; I < N; ++I) { const bool P = T.Teile[I].bPlatte; (P ? B : A).Add(T.Lage(I)); (P ? Ib : Ia).Add(I); } const bool bHeiss = N - TeileN < 60;
		for (int32 K = 0; K < 2; ++K) { UInstancedStaticMeshComponent* C = K ? Platten : Traeger; TArray<int32>& Q = K ? Ib : Ia; if (!Q.Num()) continue; const int32 Ab = C->GetInstanceCount(); C->AddInstances(K ? B : A, false); for (int32 J = 0; J < Q.Num(); ++J) { Setz(C, Ab + J, FKzTurm::Farbe(Q[J], F) * Ton(Ab + J) * (K ? .9f : 1), bHeiss ? 1 : 0); if (bHeiss) Heiss.Add({ Ab + J, K == 1, 1.6f }); } C->MarkRenderStateDirty(); }
		TeileN = N;
	}
	for (int32 I = Heiss.Num() - 1; I >= 0; --I) // frisch vernietet: gluehend, dann kalt
	{
		FHeiss& H = Heiss[I]; H.T -= Dt; const float G = FMath::Max(0.f, H.T / 1.6f); Setz(H.bPlatte ? Platten : Traeger, H.I, FMath::Lerp((H.bPlatte ? FKzTurm::Farbe(H.I, F) : F) * Ton(H.I) * (H.bPlatte ? .9f : 1), FLinearColor(1, .32f, .05f), G * G), G * G * 2.2f); if (H.T <= 0) Heiss.RemoveAtSwap(I);
	}
}
void AKzWelt::Zeig(int32 Art, const FTransform& T, const FLinearColor& F)
{
	if (FreiT[Art].Num() >= FreiMax[Art]) return; const int32 I = FreiT[Art].Add(T); if (!FreiF[Art][I].Equals(F, .002f)) { FreiF[Art][I] = F; Setz(Frei[Art], I, F, F.A); }
}
void AKzWelt::Los(int32 Art, const FVector& A, const FVector& B, float Dauer, float H, float Gr, bool bZiel, bool bHand)
{
	if (Fluege.Num() > 160) return; FFlug F; F.A = A; F.B = B; F.Dauer = Dauer; F.H = H; F.Gr = Gr; F.F = FLinearColor(1, 1, 1, bHand ? .15f : 0); F.Dr = FMath::VRand() * 420; F.bHand = bHand; F.bZiel = bZiel; F.Art = Art; Fluege.Add(F);
}
FTransform AKzWelt::MaschLage(int32 T, const FVector2D& O, int32 St, int32 Dreh) const { return FTransform(FRotator(0,Dreh*90.f,0), FVector(O, .02) * M2S, FVector(T < 4 ? WerkGr * .96f : MenschGr) * (1 + .02f * FMath::Min(6, St / 25))); }
// Maschinen dort, wo der Spieler sie hingestellt hat, samt Arbeitern
void AKzWelt::Werke(const FKzStand& S, float Dt)
{
	const int32 Nm = S.Masch.Num(); if (MPh.Num() != Nm) { MPh.SetNumZeroed(Nm); MAkt.SetNumZeroed(Nm); } TArray<FTransform> LT, K[7], V[7]; Arbeiter.Reset(); TArray<int32> Nr[7];
	for (int32 I = 1; I < Nm; ++I)
	{
		const FKzMaschine& M = S.Masch[I]; const FVector2D O = Kz::ZellOrt(M.Y * Kz::BX + M.X); const FKzZahl R = S.RateM(M); const bool bAuto = M.Ist.M > 0 && M.Ist.Log() > R.Log() - 1.2; MAkt[I] = FMath::Max(bAuto ? .8f : 0.f, MAkt[I] - Dt * 2.2f); const float A = FMath::Min(1.f, MAkt[I]); MPh[I] += Dt * A * (1.1f + .25f * FMath::Min(4, M.L / 25)); const float Ph = MPh[I], f = FMath::Frac(Ph);
		const FRotator MaschDreh(0,M.Dreh*90.f,0); FTransform T = MaschLage(M.T, O, M.L,M.Dreh); if (M.T == 0) T.SetScale3D(T.GetScale3D() * FVector(1, 1, 1 + .018f * A * FMath::Sin(Ph * 12))); K[M.T].Add(T); Nr[M.T].Add(I);
		switch (M.T)
		{
		case 1: V[1].Add(FTransform(FVector(0, 0, f < .14f ? FMath::Lerp(222.f, 173.f, f / .14f) : FMath::Lerp(173.f, 222.f, Glatt(.2f, .9f, f)))) * T); break; case 2: V[2].Add(FTransform(FRotator(-Ph * 260, 0, 0), FVector(0, 0, 112)) * T); break; case 3: V[3].Add(FTransform(FVector(FMath::Sin(Ph * 2.1f) * 100, 0, 226 + 22 * FMath::Abs(FMath::Sin(Ph * 2 * PI)))) * T); break;
		case 5: case 6: V[M.T].Add(FTransform(FRotator(-Ph * 200, 0, 0), FVector(105, 0, 64)) * T); if (A > .3f && Dt > 0 && FMath::FRand() < Dt * 3) Staub((FVector(O, .9) + FVector(1, 0, 0)) * M2S, M.T == 5 ? FLinearColor(.5f, .2f, .1f) : FLinearColor(.08f, .08f, .09f), 1, 130, .12f); break; default: break;
		}
		if (M.T < 4) { static const FVector P[3] = { { 2.55f, 2.45f, 0 }, { 2.55f, -2.45f, 0 }, { -2.5f, 2.5f, 0 } }; for (int32 J = 0; J < FMath::Clamp(1 + M.L / 12, 1, 3) && Arbeiter.Num() < 90; ++J) { const FVector RP=MaschDreh.RotateVector(P[J]); const int32 Zl = Kz::ZellBei(O + FVector2D(RP)); if (Zl >= 0 && (S.Band[Zl] || S.Dampf.Contains(Zl) || (S.MaschineBei(Zl) >= 0 && S.MaschineBei(Zl) != I))) continue; FArbeiter Ar; Ar.P = FVector(O, .02) + RP; Ar.Dreh = FMath::RadiansToDegrees(FMath::Atan2(-RP.Y, -RP.X)); Ar.An = FMath::Min(1.f, A * 1.4f); Ar.Ph = Uhr * (.62f + .16f * Streu(I * 3 + J)) + Streu(I * 7 + J); Ar.Zeug = J == 1 ? 3 : 0; Ar.F = Tuch(I + J * 2); Arbeiter.Add(Ar); } }
		if (M.Aus.M > 0) { const int32 W0 = Kz::WareVon(M.T), N = FMath::Clamp(FMath::FloorToInt32(9 * FMath::Pow(10.0, M.Aus.Log() - S.Puffer(M).Log()) + .35), 0, 9); static const int32 Art[6] = { 2, 3, 4, 5, 6, 7 }; for (int32 J = 0; J < N; ++J) Zeig(Art[W0], FTransform(FRotator(0, MaschDreh.Yaw+13 * (J % 4), 0), (FVector(O, 0) + MaschDreh.RotateVector(FVector(-2.3f + (J % 3) * .62f, -2.65f, .2f + (J / 3) * (W0 == 2 ? .12f : .3f)))) * M2S, FVector(W0 > 3 ? .11f : .065f)), FLinearColor(1, 1, 1, W0 == 0 ? .3f : 0)); } // Fertiges stapelt sich an der Maschine
	}
	for (int32 T = 0; T < 7; ++T) for (int32 J = 0; J < 2; ++J) { auto* C = (J ? MaV : MaK)[T].Get(); if (!C) continue; const TArray<FTransform>& Q = J ? V[T] : K[T]; if (C->GetInstanceCount() != Q.Num()) { C->ClearInstances(); if (Q.Num()) C->AddInstances(Q, false); C->MarkRenderStateDirty(); } else if (Q.Num()) C->BatchUpdateInstancesTransforms(0, Q, false, false, true); static const FLinearColor Ton_[7] = { { 1, 1, 1 }, { .75f, 1, 1.25f }, { 1.3f, 1.05f, .7f }, { .75f, 1.25f, .85f }, { 1.2f, .8f, 1.3f }, { .6f, .8f, 1.5f }, { 1.6f, 1.25f, .5f } }; for (int32 N = 0; N < Q.Num(); ++N) Setz(C, N, Ton_[FMath::Min(6, S.Masch[Nr[T][N]].L / 25)]); }
	if (LT.Num() != LeuteN) { LeuteN = LT.Num(); Leute->ClearInstances(); if (LeuteN) { Leute->AddInstances(LT, false); for (int32 J = 0; J < LeuteN; ++J) Setz(Leute, J, FLinearColor(1, 1, 1)); } Leute->MarkRenderStateDirty(); } else if (LeuteN) Leute->BatchUpdateInstancesTransforms(0, LT, false, false, true);
	if (!S.Steht() && S.L[4] > 0 && S.Stau[4] == 0 && Dt > 0 && FMath::FRand() < Dt * (.6f + .03f * FMath::Min(60, S.L[4]))) Los(5, PlatzOrt() + FVector(0, 0, 45), Ziel, 1.2f, 160, .55f, true);
	if (Nm) { const FKzZahl Pl = S.Platz(); for (int32 A = 1; A < 4; ++A) { const FKzZahl& E = S.Masch[0].Ein[A]; const int32 N = E.M > 0 ? FMath::Clamp(FMath::CeilToInt32(12 * FMath::Pow(10.0, E.Log() - Pl.Log())), 0, 12) : 0; for (int32 J = 0; J < N; ++J) { const FVector O(FKzParis::PlatzX + 2.7f, (A - 2) * 2.7f + (J % 3 - 1) * .8f, .35f + (J / 3) * .34f); Zeig(A + 2, FTransform(FRotator(0, A == 3 ? 90 : 7 * (J % 4), 0), O * M2S, FVector(.09f)), FLinearColor(1, 1, 1, 0)); } } } // Stapel auf dem Montageplatz
}
void AKzWelt::Bauknall(const FVector2D& O) { for (int32 I = 0; I < 6; ++I) Staub(FVector(O + FVector2D(FMath::FRandRange(-2.f, 2.f), FMath::FRandRange(-2.f, 2.f)), .4) * M2S, FLinearColor(.6f, .52f, .42f), 2, 200, .15f); }
void AKzWelt::Griff(int32 I,int32 H)
{
    if (I == Kz::WOfen) { OfenHandPuls = 1.1f; OfenHandPulsSlot=H>=0?H:0; }
	if (I == 4) { const FVector O = PlatzOrt() + FVector(0, 0, 24); Staub(O, FLinearColor(1, .7f, .3f), 5, 260, .13f); Los(5, PlatzOrt() + FVector(0, 0, 45), Ziel, .9f, 150, .6f, true, true); return; }
	FVector O = H>=0&&H<FKzStand::HandWerkMax&&WerkAktZelle[H]>=0?FVector(Kz::ZellOrt(WerkAktZelle[H]),0):WerkPunkt(I); if (I > 4) { for (int32 A = 0; A < 4; ++A) if (const FVector P(Kz::ZellOrt(Kz::AderY[A] * Kz::BX + Kz::AderX), 0); (A < 2) == (I == 5) && FVector::Dist2D(P, Fuesse / 100) < FVector::Dist2D(O, Fuesse / 100)) O = P; } Staub((O + FVector(0, 0, I > 4 ? 1.1f : 1.25f)) * M2S, I == 0 ? FLinearColor(1, .35f, .05f) : I == 5 ? FLinearColor(.55f, .22f, .1f) : I == 6 ? FLinearColor(.07f, .07f, .08f) : FLinearColor(1, .7f, .3f), I > 4 ? 7 : 5, 260, .13f);
}
void AKzWelt::Staub(const FVector& P, const FLinearColor& F, int32 N, float V, float Sk)
{
	V *= Sk; for (int32 I = 0; I < N && Teile.Num() < 220; ++I) { FTeil T; T.P = P; T.V = FVector(FMath::FRandRange(-V, V), FMath::FRandRange(-V, V), FMath::FRandRange(V * .4f, V * 1.5f)); T.Dauer = FMath::FRandRange(.35f, .75f); const bool bFunken = F.R > .95f && F.B < .4f; T.Gr = (bFunken ? FMath::FRandRange(.006f, .016f) : FMath::FRandRange(.014f, .038f)) * Sk; T.Sk = Sk; T.F = F; T.F.A = bFunken ? 2.5f : 0; T.Dr = FMath::VRand() * 400; Teile.Add(T); }
}
void AKzWelt::Feier()
{
	for (int32 I = 0; I < 150 && Teile.Num() < 230; ++I) { FTeil T; const float A = FMath::FRand() * 2 * PI; T.P = FVector(FMath::Cos(A) * 500, FMath::Sin(A) * 500, FMath::FRandRange(200.f, 3300.f)); T.V = FVector(FMath::Cos(A), FMath::Sin(A), 0) * FMath::FRandRange(100.f, 700.f) + FVector(0, 0, FMath::FRandRange(500.f, 1300.f)); T.Dauer = FMath::FRandRange(1.4f, 2.6f); T.Gr = FMath::FRandRange(.009f, .016f); T.F = Farbe(FMath::RandRange(0, 9)); T.F.A = .5f; /* confetti marker: small paper flakes, not glowing cubes */ T.Dr = FMath::VRand() * 500; Teile.Add(T); }
	Ruettel = 1;
}
void AKzWelt::Blitz() { BlitzT = 0; Ruettel = 2; Feier(); }
void AKzWelt::GoldStart()
{
	GoldT = 0; const FVector M = bLauf ? Fuesse / 100 : FVector(104, 0, 0); const float Z = M.Z > 5 ? M.Z : 0, A = FMath::FRand() * 2 * PI, R = Z > 0 ? 5 : FMath::FRandRange(12.f, 30.f); FVector P(M.X + FMath::Cos(A) * R, M.Y + FMath::Sin(A) * R, Z + 1.5f);
	if (Z <= 0) { P.X = FMath::Clamp(P.X, 60., 128.); P.Y = FMath::Clamp(P.Y, -45., 45.); } GoldP = P * 100;
}
void AKzWelt::GoldEnde(bool b) { if (b) Staub(GoldP / W, FLinearColor(1, .62f, .08f), 40, 520, .16f); GoldT = -1; }

void AKzWelt::Maschinen(const FKzStand& S, float Dt)
{
	static const float Takt[12] = { .16f, .13f, .42f, .22f, .085f, .15f, .20f, .55f, .45f, .8f, .6f, .5f }; static const float Hoch[12] = { 1.3f, .9f, 2.4f, 2.6f, 1.6f, 0, 3.5f, 2.6f, 1.4f, 1.4f, 1.6f, 1.1f };
	static const int32 Ab[9] = { 1, 8, 20, 35, 55, 80, 110, 150, 200 }, Art[9] = { 0, 3, 4, 5, 6, 7, 9, 10, 11 }; static const float Platz[6] = { 158, 180, 95, -95, 138, -138 };
	static const float MG[12] = { MenschGr, LeuteGr, .3f, 1, .4f, .5f, .9f, .6f, .5f, .6f, .6f, .6f };
	int32 Typ[6], NT = 0; const int32 Lm = S.L[Kz::WMontage]; for (int32 I = 8; I >= 0 && NT < 6; --I) if (Lm >= Ab[I]) Typ[NT++] = I;
	bool Da[12] = {};
	for (int32 K = 0; K < NT; ++K)
	{
		const int32 I = Typ[K], M = Art[I], N = FMath::Clamp(1 + (Lm - Ab[I]) / 9, 1, M == 0 ? 6 : 4); if(M==3||M==6)continue; // remove old purely cosmetic looping crane and rocket; actual montage and main crane are unchanged
        Da[M] = true;
		if (MZahl[M] != N) { MZahl[M] = N; for (auto* C : { MK[M].Get(), MT[M].Get() }) if (C) { C->ClearInstances(); TArray<FTransform> T; T.Init(FTransform(FVector(0, 0, -9000)), N); C->AddInstances(T, false); for (int32 J = 0; J < N; ++J) Setz(C, J, FLinearColor(1, 1, 1)); C->MarkRenderStateDirty(); } }
		TArray<FTransform> A, B; const float Sektor = Vorn + Platz[I % 6]; // Platz bleibt gleich, auch wenn Typen dazukommen
		for (int32 J = 0; J < N; ++J)
		{
			const float Rate = Takt[M] * (1 + .12f * Streu(J + M * 9)), Ph = Uhr * Rate + Streu(J * 5 + M), f = FMath::Frac(Ph), Win = FMath::DegreesToRadians(Sektor + (J - (N - 1) * .5f) * (N > 3 ? 9.3f : 12.f)); const FVector R(FMath::Cos(Win), FMath::Sin(Win), 0);
			float Rad = 1190 + (J % 2) * 230, Hoehe = 0, Dreh = FMath::RadiansToDegrees(Win) + 180; FRotator Tr(0, 0, 0); FVector To(0, 0, 0); bool bTraeg = false; const float Hin = f < .5f ? Glatt(0, .46f, f) : 1 - Glatt(.54f, 1, f);
			switch (M)
			{
			case 0: case 1: Rad = FMath::Lerp(1130.f + (J % 3) * 30, 640.f, Hin); Hoehe = FMath::Abs(FMath::Sin(Uhr * 9 + J)) * 1.1f; if (f > .5f) Dreh += 180; bTraeg = f < .5f; break;
			case 2: To = FVector(5, 0, 132); Tr.Pitch = f < .1f ? FMath::Lerp(38.f, -70.f, FMath::Square(f / .1f)) : FMath::Lerp(-70.f, 38.f, Glatt(.2f, .9f, f)); break;
			case 3: To = FVector(0, 0, 308); Tr.Yaw = FMath::Sin(Ph * 2 * PI) * 75; break;
			case 4: Rad = FMath::Lerp(1290.f, 960.f, Hin); Dreh += 180; To = FVector(-130, 0, 62); Tr.Pitch = 48 * Glatt(.40f, .47f, f) * (1 - Glatt(.55f, .62f, f)); break;
			case 5: Rad = FMath::Lerp(1700.f, 420.f, Hin); Hoehe = FMath::Lerp(520.f, Ziel.Z + 260.f, Hin) + FMath::Sin(Uhr * 3 + J) * 14; if (f > .5f) Dreh += 180; bTraeg = f < .5f; break;
			case 6: To = FVector(0, 0, 52 + FMath::Sin(FMath::Clamp(f / .55f, 0.f, 1.f) * PI) * 420); Tr.Yaw = f * 360; break;
			case 7: To = FVector(0, 0, 160); Tr.Pitch = -f * 360; break;
			case 8: To = FVector(0, 0, FMath::Lerp(210.f, 166.f, f < .15f ? f / .15f : 1 - Glatt(.3f, 1, f))); break;
			case 9: To = FVector(-95, 0, 156); Tr.Pitch = f < .12f ? FMath::Lerp(62.f, 0.f, FMath::Square(f / .12f)) : 62 * Glatt(.25f, .95f, f); break;
			case 10: To = FVector(0, 0, 135); Tr = (FQuat(FVector(1, 0, 0), .35f) * FQuat(FVector(0, 0, 1), -Uhr * 3)).Rotator(); break;
			default: To = FVector(FMath::Sin(Uhr * 2.3f + J) * 40, FMath::Sin(Uhr * 3.7f + J) * 0, 95 + 50 * f); break;
			}
			const FTransform K0(FRotator(0, Dreh, 0), R * Rad + FVector(0, 0, Hoehe), FVector(MG[M])); A.Add(K0); if (MT[M]) B.Add(FTransform(Tr, To) * K0);
			if (bTraeg) Zeig(5, FTransform(FRotator(0, 90, 0), FVector(M == 5 ? 0 : 14, 0, M == 5 ? -66 : 142), FVector(M == 5 ? 1.5f : 1.1f, 1, 1)) * K0, FLinearColor(1, 1, 1, 0));
			const float Aus = M <= 1 || M == 4 || M == 5 ? .5f : .06f, fv = FMath::Frac(Ph - Dt * Rate);
			if (!S.Steht() && Dt > 0 && fv < Aus && f >= Aus && S.Stau[Kz::WMontage] == 0) { if (M == 0) continue; Los(5, R * Rad + FVector(0, 0, Hoehe + (M == 5 ? -35 : Hoch[M] * 100 * MG[M])), Ziel, M == 5 ? .4f : .9f, M == 5 ? 0 : M >= 6 ? 420 : 260, .6f, true); }
		}
		MK[M]->BatchUpdateInstancesTransforms(0, A, false, false, true); if (MT[M]) MT[M]->BatchUpdateInstancesTransforms(0, B, false, false, true);
	}
	for (int32 M = 0; M < 12; ++M) if (!Da[M] && MZahl[M]) { MZahl[M] = 0; MK[M]->ClearInstances(); if (MT[M]) MT[M]->ClearInstances(); }
}
void AKzWelt::Umgebung(float Z, float Dt)
{
	struct FSt { const TCHAR* Ob, * Ho, * A, * B; }; static const FSt P[] = {
		{ TEXT("C98A5E"), TEXT("F3D9BC"), TEXT("B07A4A"), TEXT("C89562") }, { TEXT("BF7F5C"), TEXT("F5DFC4"), TEXT("A8734A"), TEXT("C08C5C") }, { TEXT("2F85C2"), TEXT("ACD8F0"), TEXT("6FA64E"), TEXT("8FBF5E") }, { TEXT("307FC0"), TEXT("B1DCF0"), TEXT("7DAA52"), TEXT("A3BE62") },
		{ TEXT("2A78C4"), TEXT("BEDDEE"), TEXT("B8AE5C"), TEXT("8DAA58") }, { TEXT("2F74BE"), TEXT("C9DFEE"), TEXT("5F9468"), TEXT("86A86A") }, { TEXT("122C66"), TEXT("86B4E0"), TEXT("3F7F8A"), TEXT("6A9A72") } };
	const float Raum = Glatt(6.25f, 6.95f, Z); auto L = [&](const TCHAR* FSt::* F) { const int32 I = FMath::Clamp((int32)Z, 0, 6), J = FMath::Min(I + 1, 6); return FMath::Lerp(Hex(P[I].*F), Hex(P[J].*F), Glatt(0, 1, FMath::Clamp(Z - I, 0.f, 1.f))); };
	auto Ton = [](float X, float Sa, float V) { return FLinearColor::MakeFromHSV8((uint8)(FMath::Fmod(150 + X * 37, 256.f)), (uint8)(Sa * 255), (uint8)(V * 255)); }; const int32 I0 = (int32)Z; const float Fr = Glatt(0, 1, Z - I0); auto Lt = [&](float D, float Sa, float V) { return FMath::Lerp(Ton(I0 + D, Sa, V), Ton(I0 + 1 + D, Sa, V), Fr); };
	FLinearColor Ho = FMath::Lerp(L(&FSt::Ho), Lt(0, .62f, .36f), Raum), Ob = FMath::Lerp(L(&FSt::Ob), Lt(.8f, .75f, .12f), Raum); float Ne = 1, Ste = 0; if (StandZ) Stimme(*StandZ, Dt, Ho, Ob, Ne, Ste);
	MH->SetVectorParameterValue("Horizont", Ho); MH->SetVectorParameterValue("Oben", Ob); MH->SetVectorParameterValue("Unten", Lt(.4f, .8f, .10f)); MH->SetVectorParameterValue("Nebel", Lt(2.2f, .7f, .8f)); MH->SetScalarParameterValue("Sterne", FMath::Max(Raum, Ste)); MH->SetScalarParameterValue("Saat", FMath::Fmod(Z, 500.f) * .23f);
	MB->SetVectorParameterValue("Horizont", Ho); MB->SetVectorParameterValue("FarbeA", L(&FSt::A)); MB->SetVectorParameterValue("FarbeB", L(&FSt::B)); MB->SetScalarParameterValue("Zoom", FMath::Frac(Z)); MB->SetScalarParameterValue("Da", 1 - Raum); Boden->SetVisibility(Raum < .995f);
	Scheibe->SetVisibility(Raum > .01f); Scheibe->SetRelativeScale3D(FVector(21.f * FMath::Max(Raum, .01f), 21.f * FMath::Max(Raum, .01f), 1)); Himmel->SetWorldLocation(Kamera->GetComponentLocation()); Dunst->SetFogDensity(.0030f * Ne * (1 - Raum)); Dunst->SetFogInscatteringColor(Ho); Dunst->SetVisibility(Raum < .99f);
	const float PS = bMine ? 0 : FMath::Pow(10.f, BasisZ - Z); Paris->SetVisibility(PS > .0015f, false); Paris->SetRelativeTransform(FTransform(FQuat::Identity, ParisNeu * M2S * FMath::Clamp(Z - BasisZ, 0.f, 1.f), FVector(FMath::Max(PS, 1e-4f) / W))); for (auto& C : Kacheln) C->SetVisibility(PS > .0015f && !C->ComponentTags.Num()); for (auto& C : PK) if (C) C->SetVisibility(PS > .0015f); Boden->SetRelativeLocation(FVector(0, 0, -5.2f));
	for (int32 I = 0; I < Deko.Num(); ++I)
	{
		const bool bW = I < 13; const float Da = bW ? Glatt(1.6f, 2.3f, Z) * (1 - Glatt(5.6f, 6.3f, Z)) * (Z < 2.f ? 0.f : 1.f) : Raum; auto* C = Deko[I].Get(); C->SetVisibility(Da > .01f); if (Da <= .01f) continue;
		const float A = Streu(I * 3) * 2 * PI + Uhr * (bW ? .006f : .012f) * (1 + Streu(I)), R = bW ? 15000 + Streu(I + 40) * 9000 : 3300 + Streu(I + 40) * 5200, H = bW ? 2600 + Streu(I + 9) * 5200 : (Streu(I + 9) - .5f) * 3800; C->SetRelativeLocation(FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, H));
		C->SetRelativeScale3D(FVector(Da * (bW ? 24 + 24 * Streu(I + 70) : 1.2f + 4 * Streu(I + 70)))); C->SetRelativeRotation(bW ? FRotator(0, Streu(I) * 360, 0) : FRotator(Uhr * 6 * Streu(I), Uhr * 9 * Streu(I + 1), I * 40));
	}
	// Vergleichsobjekte: schrumpfen mit dem Massstab und machen Platz fuer groessere
	Schilder.Reset(); int32 I1 = FMath::Max(0, Kz::DingeUnter(Z - .5) - 1); TSet<int32> Da;
	for (int32 I = I1; I < I1 + 9; ++I)
	{
		if (I == 13) continue; const Kz::FDing D = Kz::Ding(I); const float X = (float)(D.L - Z); if (X > 1.42f) break; const float Sicht = Glatt(-.42f, -.22f, X) * (1 - Glatt(1.22f, 1.4f, X)) * Glatt(3.35f, 3.9f, Z); if (Sicht <= .01f) continue;
		const float Gr = FMath::Pow(10.f, X), A = I * 2.4f + .6f, R = 2700 + Gr * 85; float Df = FMath::Abs(FMath::FindDeltaAngleDegrees(FMath::RadiansToDegrees(A), bLauf ? 0 : Gier + 180)); // zwischen Kamera und Wuerfel ausblenden
		const float Frei2 = Glatt(26 + Gr * 1.6f, 48 + Gr * 2.2f, Df), Sk = Sicht * Frei2; if (Sk <= .01f) continue; Da.Add(I);
		TObjectPtr<UStaticMeshComponent>& C = Dinge.FindOrAdd(I); if (!C) { C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Netz(FString::Printf(TEXT("SM_D%d"), Kz::DingModell(I)))); ArtOberflaechen(C); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->RegisterComponent(); }
		const float Schweb = Raum * (450 + FMath::Sin(Uhr * .5f + I) * 40 - Gr * 50 * .8f); const FVector O(FMath::Cos(A) * R, FMath::Sin(A) * R, Schweb); C->SetVisibility(true); C->SetRelativeLocation(O); C->SetRelativeScale3D(FVector(Gr * Sk)); C->SetRelativeRotation(FRotator(0, FMath::RadiansToDegrees(A) + 200 + (Raum > .5f ? Uhr * 4 : 0), 0));
		const FBoxSphereBounds Bo = C->Bounds; Schilder.Add({ D.N + TEXT("  ") + Kz::Laenge(D.L), Bo.Origin + FVector(0, 0, Bo.BoxExtent.Z + 45 * W), Sk });
	}
	for (auto It = Dinge.CreateIterator(); It; ++It) if (!Da.Contains(It.Key())) { if (It.Value()) It.Value()->DestroyComponent(); It.RemoveCurrent(); }
}
void AKzWelt::Zeige(const FKzStand& S, float Dt)
{
	KZMESS(0, "Welt"); if (!Traeger) return; WerkStationen(S); Dt = FMath::Min(Dt, .1f); Uhr += Dt; for (auto& T : FreiT) T.Reset(); ModulKontakte.Reset(); { KZMESS(1, "Bau"); Bau(S, Dt); } const float Ez = Ueb >= 0 ? Glatt(.25f, 1, Ueb) : 0, Z = BasisZ + AnzTurm + Ez; { KZMESS(2, "Werke"); Werke(S, Dt); } OfenBild(S, Dt);
	{ KZMESS(3, "Kraene"); Maschinen(S, Dt); } { KZMESS(4, "Fabrik"); Fabrik(S, Dt); } { KZMESS(5, "Geraete"); Geraete(S, Dt); } { KZMESS(6, "Geist"); Geist(S); } { KZMESS(14, "Mine"); Mine(S, Dt); } { KZMESS(15, "Lager"); Lager(S, Dt); } Fest(S, Dt); StandZ = &S; if (Rampen.Num() == 4) for (int32 I = 0; I < 4; ++I) Rampen[I]->SetVisibility(S.MaschineBei(Kz::AderY[I] * Kz::BX + Kz::AderX) < 0);
	if (S.Steht() && Ueb < 0) Fluege.Reset(); // Finished tower: no stray construction pieces or sparks drifting through the opening celebration.
	for (int32 I = Fluege.Num() - 1; I >= 0; --I)
	{
		FFlug& F = Fluege[I]; F.T += Dt / F.Dauer; if (F.bZiel) F.B = Ziel;
		if (F.T >= 1) { if (F.bZiel) { Staub(F.B, FLinearColor(1, .5f, .12f), F.bHand ? 7 : 2, F.bHand ? 420 : 260); if (BeimAufprall) BeimAufprall(F.bHand ? .8f : .12f); } Fluege.RemoveAtSwap(I); continue; }
		const FVector P = FMath::Lerp(F.A, F.B, F.T) + FVector(0, 0, 4 * F.H * F.T * (1 - F.T)); Zeig(F.Art, FTransform(FRotator(F.Dr.X * F.T, F.Dr.Y * F.T, F.Dr.Z * F.T), P, FVector(FMath::Lerp(F.Gr, F.Gr * .6f, F.T * F.T))), F.F);
	}
	for (int32 I = Teile.Num() - 1; I >= 0; --I) { FTeil& T = Teile[I]; T.T += Dt; if (T.T > T.Dauer) { Teile.RemoveAtSwap(I); continue; } T.V.Z -= 1500 * T.Sk * Dt; T.P += T.V * Dt; if (const float Bz = T.Boden != -1 ? T.Boden : 6 * T.Sk; T.P.Z < Bz) { T.P.Z = Bz; T.V *= FVector(.6, .6, -.35); } const bool bKonfetti = T.F.A == .5f; const float NahF = bKonfetti ? Glatt(28, 120, (float)FVector::Distance(T.P * W, Kamera->GetComponentLocation())) : 1.f; const FVector Form = bKonfetti ? FVector(1, .6, .055) : FVector(1); FLinearColor Farbe_ = T.F; if (bKonfetti) Farbe_.A = 0; if (NahF > .005f) Zeig(0, FTransform(FRotator(T.Dr.X * T.T, T.Dr.Y * T.T, T.Dr.Z * T.T), T.P, Form * T.Gr * (1 - FMath::Square(T.T / T.Dauer)) * NahF), Farbe_); }
	if (GoldT >= 0) { GoldT += Dt; if (GoldT > (SchiffT >= 0 ? 60 : 30)) GoldT = -1; else if (SchiffT < 0) { const FVector P = GoldP / W + FVector(0, 0, FMath::Sin(Uhr * 2.4f) * 2); Zeig(3, FTransform(FRotator(25, Uhr * 130, 20), P, FVector(.2f + .02f * FMath::Sin(Uhr * 6))), FLinearColor(2.6f, 1.25f, .10f, .9f)); if (FMath::FRand() < Dt * 22) { FTeil T; T.P = P + FMath::VRand() * 9; T.V = FVector(0, 0, 40); T.Sk = .15f; T.Dauer = .7f; T.Gr = .018f; T.F = FLinearColor(1, .7f, .15f, 2); T.Dr = FMath::VRand() * 300; Teile.Add(T); } } }
	{ KZMESS(7, "Frei"); for (int32 A = 0; A < 8; ++A) { const int32 N = FreiT[A].Num(), Alt = FreiN[A]; FreiN[A] = N; while (FreiT[A].Num() < Alt) FreiT[A].Add(FTransform(FQuat::Identity, FVector(0, 0, -9000), FVector(.001))); if (FreiT[A].Num()) Frei[A]->BatchUpdateInstancesTransforms(0, FreiT[A], false, false, true); } // nur was zu sehen ist oder eben noch war
	}
	// Kamera
	HandZeit = FMath::Max(0.f, HandZeit - Dt); if (bDrehen && HandZeit <= 0) Gier += Dt * 1.6f;
	const float Hoch = Ueb >= 0 ? 1 - Ez : FKzTurm::Get().HoeheBei(S.Anteil()), WA = FMath::Lerp(6000.f, 11000.f, FMath::Pow(Hoch, .8f)), WH = FMath::Lerp(60.f, 1430.f, FMath::Pow(Hoch, .9f)); AbstIst = FMath::FInterpTo(AbstIst, WA, Dt, 1.6f); HoeheIst = FMath::FInterpTo(HoeheIst, WH, Dt, 1.6f); Ruettel = FMath::Max(0.f, Ruettel - Dt * 1.6f);
	FRotator Ro(Neig, Gier, 0); const float A = AbstIst * Abst; FVector Zi(0, 0, HoeheIst); FVector O = Zi - Ro.Vector() * A; O.Z = FMath::Max(O.Z, 60.0); O += FRotationMatrix(Ro).GetScaledAxis(EAxis::Y) * Versatz * A;
	if (bWackeln && Ruettel > 0) { const float R = Ruettel * Ruettel * 14; O += FVector(FMath::PerlinNoise1D(Uhr * 19), FMath::PerlinNoise1D(Uhr * 23 + 50), FMath::PerlinNoise1D(Uhr * 21 + 90)) * R * 2; }
	O *= W; Kamera->FieldOfView = 42; 
	if (bLauf)
	{
		Kamera->FieldOfView = Weite; Ro = Blick; O = Augen; if (bVonAussen && !bKranAn && !bImAuto)
		{
			// Shorten the chase camera before actual world obstacle surfaces, including voxel ceilings.
            FVector Wunsch=Augen-Blick.Vector()*380+FVector(0,0,45);Wunsch.Z=FMath::Max(Wunsch.Z,Fuesse.Z+40);O=KameraSweep(S,Augen/100,Wunsch/100,.24f,bMine,true)*100;
        }
        if (bWackeln && Ruettel > 0) { const FVector Q=O+FVector(0,FMath::PerlinNoise1D(Uhr*23+50),FMath::PerlinNoise1D(Uhr*21+90))*Ruettel*14; if(!KameraHindernis(S,Q/100,.18f,bMine,!bImAuto))O=Q; }
	}
	if (bLauf && TrainingArt == 0) { Kamera->FieldOfView = 106; O = (TrainOrt(0) + FVector(1.08, 0, .73)) * 100; Ro = FRotator(60, 180, 0); } else if (bLauf && TrainingArt == 1) { Kamera->FieldOfView = 96; const float X = -.52f + 1.04f * FMath::Clamp(TrainingBeltPosition, 0.f, 1.f); const float Hz = FMath::Max(1.f, TrainingBeltSpeed * 1.3f); const double Bob = (.0075 + .0035 * TrainingBeltSpeed) * FMath::Sin(Uhr * 2 * PI * Hz); O = (TrainOrt(1) + FVector(X + .08f, .011f * FMath::Sin(Uhr * PI * Hz), 1.95 + Bob)) * 100; Ro = FRotator(-28, 0, .275f * FMath::Sin(Uhr * PI * Hz)); } Kabine->SetWorldLocation(KabineOrt); Kamera->SetWorldLocationAndRotation(O, Ro); /* im Schacht wird es dunkel; gekaufte Stirnlampe ist separat schaltbar */ if (const float Du = bMine ? FMath::SmoothStep(2.f, 22.f, (float)O.Z / -100) : 0; Du > 0 || Dunkel > 0) { Dunkel = Du; Sonne->SetIntensity(SonneS * (1 - Du)); } const bool bHelmGekauft = S.Ger[Kz::GHelm] > 0; const bool bLichtAn = bLauf && TrainingArt < 0 && !bImAuto && !bKranAn && (bHelmGekauft ? bHelmAn : Dunkel > .02f); Lampe->SetVisibility(bLichtAn); if (bLichtAn) { Lampe->SetWorldLocation(O + FVector(0, 0, 12)); Lampe->SetIntensity(bHelmGekauft ? 4.0f : .18f * Dunkel); } MinenGeraete(S); TrainingBild(Dt);
	FPostProcessSettings& P = Kamera->PostProcessSettings; if (BlitzT >= 0) { BlitzT += Dt; P.AutoExposureBias = 7 * FMath::Exp(-BlitzT * 1.7f); if (BlitzT > 4) { BlitzT = -1; P.AutoExposureBias = 0; } }
	{ KZMESS(8, "Umgebung"); Umgebung(bMine ? BasisZ : Z, Dt); } { KZMESS(9, "Stadt"); StadtLeben(Dt); } { KZMESS(10, "Menschen"); Menschen(Dt); Haende(Dt); }
}
