// Die Mine im Vorort: Bild (Garten zum Graben, Haeuser, Ente) und was der Spieler dort tut. Orte in Metern ab MineO
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzUI.h"
#include "KzKlang.h"
#include "KzHoer.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Misc/Crc.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
static constexpr float Mz = 100 / AKzWelt::W; // Meter in Szene
FVector AKzWelt::WagenO[2]; float AKzWelt::WagenG[2]; int32 AKzWelt::SharedWagenOrt=-1; // die eigene Ente: Baustelle und Vorort, Meter in der Welt
void AKzWelt::WagenZurueck() { SharedWagenOrt=-1; WagenO[0] = FVector(125.2, 0, .02); WagenG[0] = 0; WagenO[1] = MineO() + FVector(11.5, -4, .02); WagenG[1] = 90; HaengLauf(true); }
FVector AKzWelt::HaengO[2]; float AKzWelt::HaengG[2] = { 0, 90 }; bool AKzWelt::bHaenger = false; bool AKzWelt::bZuk = false;
void AKzWelt::HaengPose(const FVector& Auto, float AutoG, const FVector& Alt, bool bGerade, FVector& Neu, float& NeuG)
{
	const FVector V = FRotator(0, AutoG, 0).Vector(), H = Auto - V * WagenKupplung();
	FVector A = Alt - H; A.Z = 0; if (bGerade || A.Size() > 4 || A.Size() < .2) A = -V;
	NeuG = FRotator::NormalizeAxis(AutoG + FMath::Clamp(FMath::FindDeltaAngleDegrees(AutoG, (float)(-A).Rotation().Yaw), -72.f, 72.f));
	Neu = H - FRotator(0, NeuG, 0).Vector() * 1.7; Neu.Z = Auto.Z;
}
void AKzWelt::HaengLauf(bool bGerade) // der Anhaenger wird an der Kupplung gezogen
{
	for (int32 I = 0; I < 2; ++I) { FVector Neu; float G; HaengPose(WagenO[I], WagenG[I], HaengO[I], bGerade, Neu, G); HaengO[I] = Neu; HaengG[I] = G; }
}
static const FLinearColor LackF[Kz::LackZahl] = { { .27f, .39f, .38f }, { .62f, .045f, .03f }, { .85f, .52f, .04f }, { .035f, .13f, .44f }, { .05f, .27f, .09f }, { .80f, .76f, .66f }, { .72f, .20f, .34f }, { .03f, .03f, .035f } };
FVector AKzWelt::AutoOrt(bool bM, int32 Was) // 0 Mitte, 1 Ladeflaeche, 2 und 3 Fahrertuer
{
	static const FVector2D L[4] = { { 0, 0 }, { -2.5, 0 }, { .3, -1.25 }, { .3, 1.25 } }; static const FVector2D Z[4] = { {0,0},{-2.85,0},{.72,-1.25},{.72,1.25} }; const FVector2D P = (bZuk?Z:L)[FMath::Clamp(Was,0,3)]; if (SharedWagenOrt<0&&WagenO[1].X < 1) WagenZurueck(); if (Was == 1 && bHaenger) return FVector(HaengO[bM].X, HaengO[bM].Y, 0); return FVector(WagenO[bM].X, WagenO[bM].Y, 0) + FRotator(0, WagenG[bM], 0).RotateVector(FVector(P, 0));
}
void AKzWelt::MineBau()
{
	auto Haeng = [this](UPrimitiveComponent* C) { C->AttachToComponent(MineW, FAttachmentTransformRules::KeepRelativeTransform); }; MineW = NewObject<USceneComponent>(this); MineW->SetMobility(EComponentMobility::Movable); MineW->SetupAttachment(RootComponent); MineW->RegisterComponent(); MineW->SetRelativeLocation(MineO() * Mz); MineW->SetRelativeScale3D(FVector(1 / W));
	auto Eins = [this](const TCHAR* N, USceneComponent* An) { auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Netz(N)); ArtOberflaechen(C); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(An); C->RegisterComponent(); return C; };
	auto* Bo = Eins(TEXT("SM_G_VBoden"), MineW); Bo->SetCastShadow(false);
 bZuk=true; for(const TCHAR* N:{TEXT("SM_Zuk_Body"),TEXT("SM_Zuk_Interior"),TEXT("SM_Zuk_Complete"),TEXT("SM_Zuk_Wheel_Front_Right"),TEXT("SM_Zuk_Wheel_Front_Left"),TEXT("SM_Zuk_Wheel_Rear_Right"),TEXT("SM_Zuk_Wheel_Rear_Left"),TEXT("SM_Zuk_Hatch"),TEXT("SM_Zuk_Front_Right"),TEXT("SM_Zuk_Front_Left")}) if(!Netz(N)) bZuk=false;
 WagenZurueck(); const TCHAR* Rest=bZuk?TEXT("SM_Zuk_Interior"):TEXT("SM_G_VRest"); WagenD = Eins(Rest, MineW); Wagen = Eins(Rest, RootComponent); Wagen->SetRelativeScale3D(FVector(1 / W)); for (int32 I = 0; I < 2; ++I) { auto* C = Schar(bZuk?TEXT("SM_Zuk_Body"):TEXT("SM_G_VBlech")); C->AttachToComponent(I ? WagenD : Wagen, FAttachmentTransformRules::KeepRelativeTransform); C->AddInstance(FTransform::Identity); Blech.Add(C); auto* H = Eins(TEXT("SM_G_VHaenger"), I ? MineW.Get() : RootComponent.Get()); if (!I) H->SetRelativeScale3D(FVector(1 / W)); Haenger.Add(H); } LackIst = -1;
	
	Garten = NewObject<UProceduralMeshComponent>(this); Garten->SetMobility(EComponentMobility::Movable); Garten->SetupAttachment(MineW); Garten->SetCollisionEnabled(ECollisionEnabled::NoCollision); Garten->RegisterComponent();
	auto Schwarm = [&](const TCHAR* N, const TArray<FTransform>& T, bool bSch = true) { auto* C = Schar(N, bSch); if (!C) return C; Haeng(C); if (T.Num()) { C->AddInstances(T, false); for (int32 I = 0; I < T.Num(); ++I) { const float H = .88f + .24f * FMath::Frac(FMath::Sin(I * 12.9898f) * 43758.547f); Setz(C, I, FLinearColor(H, H, H)); } } return C; };
	for (const TCHAR* N : { TEXT("SM_G_KnolleErz"), TEXT("SM_G_KnolleKohle"), TEXT("SM_P_Gras"), TEXT("SM_P_Blume"), TEXT("SM_P_Stein") }) { auto* C = Schwarm(N, TArray<FTransform>()); C->SetBoundsScale(20); if (MineK.Num() == 2) C->SetCastShadow(false); MineK.Add(C); }
	auto T = [](float X, float Y, float D = 0, float G = 1, float Z = 0) { return FTransform(FRotator(0, D, 0), FVector(X, Y, Z) * 100, FVector(G)); }; TArray<FTransform> H[6], Zaun, Hecke, Lat, Bu, Kr; FRandomStream R(23);
	// Six authored building typologies, alternating rooflines and frontage depths; no identical neighbours.
	H[0] = { T(-19.9f,0), T(40,49,178) };
	H[1] = { T(-21,29,-3), T(42,-17,183) };
	H[2] = { T(-20.5f,-29,3), T(40,27,180), T(-20,84,1,.95f) };
	H[3] = { T(41,4,180), T(-21,-58,4) };
	H[4] = { T(-22,57,2), T(41,-38,176) };
	H[5] = { T(-20,-86,0,.96f), T(40,72,184,.98f) };
	for (int32 I=0; I<6; ++I) {
		const FString N=FString::Printf(TEXT("SM_Art_Haus%d"), I);
		Schwarm(Netz(N) ? *N : *FString::Printf(TEXT("SM_G_VHaus%d"),I%3), H[I]);
	}
	Schwarm(TEXT("SM_Art_MineGate"), {T(8.7f,-6.f)});
	Schwarm(TEXT("SM_Art_WaterTower"), {T(32,-68,12)});
	// Designed gravel paths and planted garden frontages are outside the mining and driving areas.
	if (auto* Pfad=Schwarm(TEXT("SM_Block"), TArray<FTransform>(),false)) {
		for (int32 I=0;I<6;++I) for (const FTransform& Haus:H[I]) {
			const FVector P=Haus.GetLocation()/100; const bool bLinks=P.X<0;
			const float Anfang=bLinks ? -13.5f : 28.1f, Ende=bLinks ? 7.7f : 35.1f;
			if (bLinks && FMath::Abs(P.Y)<13) continue;
			const float Mitte=(Anfang+Ende)*.5f;
			const int32 Index=Pfad->AddInstance(FTransform(FRotator::ZeroRotator,FVector(Mitte,P.Y,.009)*100,FVector(Ende-Anfang,1.25,.016)));
			Setz(Pfad,Index,FLinearColor(.41f,.34f,.25f));
			for(float X=Anfang+.35f;X<Ende;X+=.68f) {
				const int32 J=Pfad->AddInstance(FTransform(FRotator::ZeroRotator,FVector(X,P.Y,.018)*100,FVector(.62,.85,.009)));
				Setz(Pfad,J,FLinearColor(.61f,.52f,.39f)*R.FRandRange(.82f,1.1f));
			}
		}
		Pfad->MarkRenderStateDirty();
	}
	TArray<FTransform> BeetGras,BeetBlumen;
	for(const FVector2D& P:{FVector2D(5,27),FVector2D(5,31),FVector2D(5,-27),FVector2D(5,-31),FVector2D(30,2),FVector2D(30,6),FVector2D(30,-15),FVector2D(30,-19),FVector2D(30,45),FVector2D(30,53)}) {
		for(int32 J=0;J<10;++J) {
			const float X=P.X+R.FRandRange(-.55f,.55f),Y=P.Y+R.FRandRange(-.8f,.8f);
			BeetGras.Add(T(X,Y,R.FRandRange(0,360),R.FRandRange(.65f,.95f)));
			if(J%2==0) BeetBlumen.Add(T(X,Y,R.FRandRange(0,360),R.FRandRange(.65f,1.05f)));
		}
	}
	Schwarm(TEXT("SM_P_Gras"),BeetGras,false); Schwarm(TEXT("SM_P_Blume"),BeetBlumen,false);
	for (float Y = -10; Y < 11; Y += 2) if (Y < -8 || Y > -4) Zaun.Add(T(8.7f, Y)); for (int32 S = -1; S < 2; S += 2) for (int32 K = 0; K < 3; ++K) for (float Y = 13; Y < 40; Y += 2) Zaun.Add(T(8.7f, S * (Y + K * 30))); for (float Y = -90; Y < 90; Y += 2) if (FMath::Fmod(Y + 100, 18.f) > 4) Zaun.Add(T(27, Y, 180)); Schwarm(TEXT("SM_G_VZaun"), Zaun);
	for (int32 S = -1; S < 2; S += 2) for (float X = -24; X < 8.5f; X += 2) Hecke.Add(T(X, S * 11.7f, 90)); for (float Y = -110; Y < 110; Y += 2) { Hecke.Add(T(-34, Y, 0, 1.7f)); Hecke.Add(T(56, Y, 0, 1.7f)); } Schwarm(TEXT("SM_P_BaumHecke"), Hecke); Schwarm(TEXT("SM_P_LaubHecke"), Hecke, false);
	for (float Y = -84; Y < 90; Y += 24) { Lat.Add(T(15.3f, Y + 8, 0, 1.05f, .14f)); Lat.Add(T(23.8f, Y - 4, 180, 1.05f, .14f)); } Schwarm(TEXT("SM_G_VLampe"), Lat);
	TArray<FTransform> B[4]; for (int32 I = 0; I < 90; ++I) { const bool bV = (I % 2) != 0; const float Y = (I - 45) * 3.1f + R.FRandRange(-1.f, 1.f), X = bV ? R.FRandRange(-75.f, -38.f) : R.FRandRange(60.f, 100.f); B[I % 4].Add(T(X, Y, R.FRandRange(0, 360), R.FRandRange(.8f, 1.2f))); } for (const FVector2D& P : { FVector2D(-26, 14), FVector2D(-27, -15), FVector2D(-10, 17), FVector2D(-6, -18), FVector2D(3, 27), FVector2D(-12, 42), FVector2D(-10, -44), FVector2D(31, 15), FVector2D(32, -27), FVector2D(31, 38) }) B[(int32)FMath::Abs(P.X * 7 + P.Y) % 4].Add(T(P.X, P.Y, P.X * 40, .75f));
	static const int32 Ar[4] = { 0, 1, 2, 5 }; for (int32 I = 0; I < 4; ++I) { Schwarm(*FString::Printf(TEXT("SM_P_Baum%d"), Ar[I]), B[I]); if (auto* C = Schwarm(*FString::Printf(TEXT("SM_P_Laub%d"), Ar[I]), B[I])) C->SetBoundsScale(3); }
	for (int32 I = 0; I < 26; ++I) Bu.Add(T(I < 8 ? R.FRandRange(-24.f, -15.6f) : R.FRandRange(-30.f, 6.f), (I & 1 ? 1 : -1) * (I < 8 ? R.FRandRange(7.f, 10.4f) : R.FRandRange(13.5f, 45.f)), I * 50, R.FRandRange(.6f, .95f))); Bu.RemoveAll([&](const FTransform& T_) { const FVector P = T_.GetLocation() / 100; for (int32 I = 0; I < 6; ++I) for (const FTransform& H_ : H[I]) { const FVector L = H_.GetRotation().UnrotateVector(P - H_.GetLocation() / 100); if (FMath::Abs(L.X) < 5.4 && FMath::Abs(L.Y) < 6.7) return true; } for (const FVector2D& Q : { FVector2D(1.5, 17), FVector2D(-14, 22), FVector2D(-5, 22.5), FVector2D(4, -15.5), FVector2D(-13, -23), FVector2D(0, -26), FVector2D(3, -35), FVector2D(0, 38), FVector2D(2, 46), FVector2D(6, 14.5), FVector2D(-2, -14), FVector2D(-14, 40), FVector2D(-18, -40) }) if (FVector2D::Distance(FVector2D(P), Q) < 2.6) return true; return P.X > 7.4 || FMath::Abs(FMath::Abs(P.Y) - 11.7) < 1.3; }); Schwarm(TEXT("SM_P_Busch"), Bu); Schwarm(TEXT("SM_P_Laub6"), Bu, false);
	Schwarm(TEXT("SM_G_VPost"), { T(9.3f, -8.3f), T(9.3f, 14) }); Schwarm(TEXT("SM_G_VZwerg"), { T(9.25f, -3.2f, 20), T(9.3f, 4.4f, -15), T(-14.8f, 3.2f, 10) }); Schwarm(TEXT("SM_G_VKarre"), { T(10.6f, 3.4f, 60) }); Schwarm(TEXT("SM_G_VWaesche"), { T(-17.5f, 8.8f, 80), T(-18, -40, 30) }); Schwarm(TEXT("SM_G_VSchuppen"), { T(-17.2f, -8.7f), T(-14, 40, -20) });
	Schwarm(TEXT("SM_D9"), { T(21.6f, 21, 90, 4.2f), T(21.6f, -31, 90, 4.2f) }); MineW->SetVisibility(false, true); const TArray<const TCHAR*> FahrzeugNetze=bZuk?TArray<const TCHAR*>{TEXT("SM_Zuk_Wheel_Front_Right"),TEXT("SM_Zuk_Hatch"),TEXT("SM_Zuk_Front_Right"),TEXT("SM_Zuk_Front_Left"),TEXT("SM_G_VRad"),TEXT("SM_Zuk_Wheel_Front_Left"),TEXT("SM_Zuk_Wheel_Rear_Right"),TEXT("SM_Zuk_Wheel_Rear_Left")} : TArray<const TCHAR*>{ TEXT("SM_G_VRad"), TEXT("SM_G_VTuerB"), TEXT("SM_G_VTuerR"), TEXT("SM_G_VTuerBL"), TEXT("SM_G_VTuerRL"), TEXT("SM_G_VFrontB"), TEXT("SM_G_VFrontR"), TEXT("SM_G_VFrontBL"), TEXT("SM_G_VFrontRL") }; for (const TCHAR* N : FahrzeugNetze) { auto* C = Schar(N); C->SetRelativeScale3D(FVector(1 / W)); C->SetBoundsScale(100); WagenK.Add(C); } Enten = Schar(bZuk?TEXT("SM_Zuk_Complete"):TEXT("SM_G_VEnte")); Enten->SetRelativeScale3D(FVector(1 / W)); Enten->SetBoundsScale(100);
}
// Oberflaeche des Gartens aus dem Hoehenfeld, Gras nur dort, wo noch nicht gegraben ist
void AKzWelt::GartenNetz(const FKzStand& S)
{
	using namespace Kz; TArray<FVector> P, N; TArray<int32> D; TArray<FLinearColor> F; TArray<FVector2D> U; TArray<FProcMeshTangent> Ta; P.Reserve(GN * GN); auto T = [&](int32 I, int32 J) { return (float)S.Tief[FMath::Clamp(J, 0, GN - 1) * GN + FMath::Clamp(I, 0, GN - 1)]; };
	if(S.MineVoxelMode()) GartenVoxelNetz(S); else { static const FLinearColor Gr(.435f, .651f, .306f), Er(.45f, .32f, .20f), Le(.66f, .47f, .29f), Fe(.52f, .49f, .45f);
	for (int32 J = 0; J < GN; ++J) for (int32 I = 0; I < GN; ++I)
	{
		const float Z = T(I, J), X = GX0 + I * GSchritt, Y = GY0 + J * GSchritt, H = FMath::PerlinNoise2D(FVector2D(X * .9, Y * .9)) * 5; P.Add(FVector(X, Y, -.05f * Z) * 100); N.Add(FVector(T(I + 1, J) - T(I - 1, J), T(I, J + 1) - T(I, J - 1), 2 * GSchritt / .05f).GetSafeNormal()); U.Add(FVector2D(X, Y)); Ta.Add(FProcMeshTangent(1, 0, 0));
		F.Add(Z < 1 ? Gr : Z + H < 22 ? FMath::Lerp(Er, Le, FMath::Clamp((Z + H - 8) / 14, 0.f, 1.f)) : FMath::Lerp(Le, Fe, FMath::Clamp((Z + H - 22) / 16, 0.f, 1.f)));
	}
	for (int32 J = 0; J < GN - 1; ++J) for (int32 I = 0; I < GN - 1; ++I) { const int32 A = J * GN + I, B = A + GN; D.Append({ A, B, A + 1, A + 1, B, B + 1 }); }
	Garten->CreateMeshSection_LinearColor(0,P,D,N,U,F,Ta,false,false); Garten->SetMaterial(0,ArtMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/KZ/M_Garten.M_Garten")))); }
	TArray<FTransform> G[3]; FRandomStream R(5); for (int32 K = 0; K < 1500; ++K)
	{
		const float X = R.FRandRange(-13.9f, 7.9f), Y = R.FRandRange(-10.9f, 10.9f), W0 = R.FRandRange(0, 360), Sk = R.FRandRange(.55f, 1.05f), Z = S.GartenZ(X, Y); const int32 Art = K % 13 == 0 ? 1 : K % 29 == 1 ? 2 : 0; if (Art == 2 || Z < -.03f) continue; G[Art].Add(FTransform(FRotator(0, W0, 0), FVector(X, Y, Z) * 100, FVector(Art == 2 ? Sk * .22f : Art ? Sk * .8f : Sk * .7f)));
	}
	for (int32 K = 0; K < 3; ++K) { auto* C = MineK[2 + K].Get(); C->ClearInstances(); if (G[K].Num()) { C->AddInstances(G[K], false); for (int32 I = 0; I < G[K].Num(); ++I) { const float H = .85f + .3f * FMath::Frac(I * .618f); Setz(C, I, FLinearColor(H, H, H * .95f)); } } C->MarkRenderStateDirty(); }
}
FTransform AKzWelt::WagenT(int32 I) const { const bool b = I == (int32)bMine; return FTransform(FRotator(b ? WagenNick : 0, WagenG[I], b ? WagenRoll : 0), WagenO[I] + FVector(0, 0, b ? WagenHub : 0)); } // Aufbau in Metern, federt ueber den Raedern
void AKzWelt::WagenTeile(const TArray<FTransform>& Andere, const TArray<FLinearColor>& F, const TArray<float>& Auf, int32 Lack, float Dt)
{
 if(bZuk){
  TArray<FTransform> FahrzeugPosen[8]; TArray<FLinearColor> Farben; const int32 Ich=bMine;
  auto Rad=[&](int32 Nr,int32 K,const FVector& O,float G,double X,double Y,double R,float L){
   const FVector P=O+FRotator(0,G,0).RotateVector(FVector(X,Y,R));const FVector V=FRotator(0,G+L,0).Vector();
   FRoll& S=Rollen.FindOrAdd(Nr);const FVector D=P-S.O;if(D.Size2D()<3)S.W=FMath::Fmod(S.W+(float)(D|V)/(float)R,2*PI); S.O=P;
   const FQuat Q=FRotator(0,G+L,0).Quaternion()*FQuat(FVector(0,1,0),S.W)*FRotator(0,K==4&&Y>0?180:0,0).Quaternion();FahrzeugPosen[K].Add(FTransform(Q,P*100));
  };
  auto Vier=[&](int32 Nr,const FVector& O,float G,float L){ for(int32 S=-1;S<=1;S+=2){const float A=FMath::Abs(L)<.001f?0.f:FMath::RadiansToDegrees(FMath::Atan(2.46f/FMath::Max(.15f,2.46f/FMath::Tan(FMath::DegreesToRadians(FMath::Abs(L)))-S*FMath::Sign(L)*.60753f)))*FMath::Sign(L);Rad(Nr*10+(S+1),S<0?0:5,O,G,1.24,S*.60753,.30882,FMath::Clamp(A,-35.f,35.f));Rad(Nr*10+(S+1)+1,S<0?6:7,O,G,-1.22,S*.60753,.30882,0);}};
  auto Tueren=[&](const FTransform& T,float A,const FLinearColor& C,bool Eigen){
   FahrzeugPosen[1].Add(FTransform(T.GetRotation()*FRotator(-A,0,0).Quaternion(),T.TransformPosition(FVector(-2.20,0,1.81))*100));
   for(int32 S=-1;S<=1;S+=2){const int32 Seite=S>0?0:1;FahrzeugPosen[S<0?2:3].Add(FTransform(T.GetRotation()*FRotator(0,-S*(Eigen?TuerVornA[Seite]:0),0).Quaternion(),T.TransformPosition(FVector(1.10,S*.80,0))*100));}Farben.Add(C);
  };
  if(WagenDa(Ich!=0)){Vier(0,WagenO[Ich],WagenG[Ich],WagenLenk);Tueren(WagenT(Ich),TuerA,Lack==0?FLinearColor::White:LackF[FMath::Clamp(Lack,0,Kz::LackZahl-1)],true);}
  if(bHaenger&&WagenDa(Ich!=0))for(int32 S=-1;S<=1;S+=2)Rad(10+S,4,HaengO[Ich],HaengG[Ich],0,S*.82,.29,0);
  for(int32 I=0;I<Andere.Num();++I){FTransform T=Andere[I];T.SetLocation(T.GetLocation()/100);Vier(10+I,T.GetLocation(),T.Rotator().Yaw,0);Tueren(T,Auf[I],F[I],false);}
  for(int32 K=0;K<8;++K){auto* C=WagenK[K].Get();const bool Neu=C->GetInstanceCount()!=FahrzeugPosen[K].Num();if(Neu){C->ClearInstances(); if(FahrzeugPosen[K].Num())C->AddInstances(FahrzeugPosen[K],false);}else if(FahrzeugPosen[K].Num())C->BatchUpdateInstancesTransforms(0,FahrzeugPosen[K],false,false,true);for(int32 I=0;I<FahrzeugPosen[K].Num();++I)Setz(C,I,K>=1&&K<=3?Farben[I]:FLinearColor::White);if(Neu||(K>=1&&K<=3)) C->MarkRenderStateDirty();} return;
 }
	TArray<FTransform> Rd, Tu[2], TuVorn[2]; TArray<FLinearColor> Tf[2]; const int32 Ich = bMine; const FTransform Tm = WagenT(Ich);
	auto Winkel = [&](int32 Nr, const FVector& O, const FVector& V) { FRoll& R = Rollen.FindOrAdd(Nr); const FVector D = O - R.O; if (D.Size2D() < 3) R.W = FMath::Fmod(R.W + (float)(D | V) / .29f, 2 * PI); R.O = O; return R.W; }; // gerollte Strecke durch Radradius
	auto Rad = [&](const FVector& O, float G, double X, double Y, float Dw, float L) { const FQuat Q = FRotator(0, G, 0).Quaternion() * FRotator(0, L, 0).Quaternion() * FQuat(FVector(0, 1, 0), Dw) * FRotator(0, Y > 0 ? 180 : 0, 0).Quaternion(); Rd.Add(FTransform(Q, (O + FRotator(0, G, 0).RotateVector(FVector(X, Y, .29))) * 100)); };
	auto Vier = [&](int32 Nr, const FVector& O, float G, float L) { const float Dw = Winkel(Nr, O, FRotator(0, G, 0).Vector()); for (int32 S = -1; S < 2; S += 2) { const float RadLenk = FMath::Abs(L) < .001f ? 0.f : FMath::RadiansToDegrees(FMath::Atan(2.46f / FMath::Max(.15f, 2.46f / FMath::Tan(FMath::DegreesToRadians(FMath::Abs(L))) - S * FMath::Sign(L) * .86f))) * FMath::Sign(L); Rad(O, G, 1.24, S * .86, Dw, FMath::Clamp(RadLenk, -35.f, 35.f)); Rad(O, G, -1.22, S * .80, Dw, 0); } };
	auto Tuer = [&](const FTransform& T, float A, const FLinearColor& C, bool bEigene) { for (int32 S = -1; S < 2; S += 2) { const int32 Seite = S < 0 ? 1 : 0; const FTransform H(FRotator(0, -S * A, 0), FVector(-1.885, S * .70, 0)); const FQuat Q = T.GetRotation() * H.GetRotation(); /* Reflektion steckt im linken Netz; Instanzen nie negativ skalieren. */ Tu[Seite].Add(FTransform(Q, T.TransformPosition(H.GetLocation()) * 100)); Tf[Seite].Add(C); const FTransform HFront(FRotator(0, -S * (bEigene ? TuerVornA[Seite] : 0), 0), FVector(.70, S * .654, 0)); TuVorn[Seite].Add(FTransform(T.GetRotation() * HFront.GetRotation(), T.TransformPosition(HFront.GetLocation()) * 100)); } };
	if(WagenDa(Ich!=0)){Vier(0, WagenO[Ich], WagenG[Ich], WagenLenk); Tuer(Tm, TuerA, LackF[FMath::Clamp(Lack, 0, Kz::LackZahl - 1)], true);}
	if (bHaenger&&WagenDa(Ich!=0)) { const FVector& O = HaengO[Ich]; const float Dw = Winkel(1, O, FRotator(0, HaengG[Ich], 0).Vector()); for (int32 S = -1; S < 2; S += 2) Rad(O, HaengG[Ich], 0, S * .82, Dw, 0); }
	for (int32 I = 0; I < Andere.Num(); ++I) { FTransform T = Andere[I]; T.SetLocation(T.GetLocation() / 100); Vier(10 + I, T.GetLocation(), (float)T.Rotator().Yaw, 0); Tuer(T, Auf[I], F[I] * FLinearColor(.275f, .397f, .381f), false); }
	auto Fuell = [&](int32 K, const TArray<FTransform>& T, const TArray<FLinearColor>* C) { auto* Ko = WagenK[K].Get(); const bool bNeu = Ko->GetInstanceCount() != T.Num(); if (bNeu) { Ko->ClearInstances(); Ko->AddInstances(T, false); } else if(T.Num())Ko->BatchUpdateInstancesTransforms(0, T, false, false, true); for (int32 I = 0; I < T.Num(); ++I) Setz(Ko, I, C ? (*C)[I] : FLinearColor::White); if (bNeu || C) Ko->MarkRenderStateDirty(); };
	Fuell(0, Rd, nullptr); Fuell(1, Tu[0], &Tf[0]); Fuell(2, Tu[0], nullptr); Fuell(3, Tu[1], &Tf[1]); Fuell(4, Tu[1], nullptr); Fuell(5, TuVorn[1], &Tf[1]); Fuell(6, TuVorn[1], nullptr); Fuell(7, TuVorn[0], &Tf[0]); Fuell(8, TuVorn[0], nullptr); (void)Dt;
}
void AKzWelt::Mine(const FKzStand& S, float Dt)
{
	if (!MineW) return; const bool b = bLauf && Fuesse.X > 400000; if (b != bMine || !bMineDa) { bMine = b; bMineDa = true; MineW->SetVisibility(b, true); GartenK = 0; }
	Wagen->SetVisibility(!b&&WagenDa(false),true);WagenD->SetVisibility(b&&WagenDa(true),true);
	{ // Federung: der Aufbau schwingt weich nach, Bodenwellen stossen ihn an
		if (!bImAuto&&SharedWagenOrt<0) NickZ = RollZ = WagenLenk = 0; const FVector& O = WagenO[b]; const float Weg = (float)FVector::Dist2D(O, StossO); StossO = O; if (Weg < 3 && (StossS += Weg) > 1.7f) { StossS = 0; const float R = FMath::FRand() - .5f, V = Dt > 0 ? FMath::Min(1.f, Weg / Dt / 12) : 0; HubV += .34f * R * V; NickV += 9 * (FMath::FRand() - .5f) * V; RollV += 9 * (FMath::FRand() - .5f) * V; }
		const float H = FMath::Min(Dt, .1f) / 4; for (int32 I = 0; I < 4; ++I) { NickV += ((NickZ - WagenNick) * 62 - NickV * 5.5f) * H; WagenNick += NickV * H; RollV += ((RollZ - WagenRoll) * 55 - RollV * 5.2f) * H; WagenRoll += RollV * H; HubV += (-WagenHub * 110 - HubV * 7) * H; WagenHub += HubV * H; } WagenNick = FMath::Clamp(WagenNick, bZuk?-1.5f:-3.f, bZuk?1.5f:3.f); WagenRoll = FMath::Clamp(WagenRoll, bZuk?-2.f:-4.f, bZuk?2.f:4.f); WagenHub = FMath::Clamp(WagenHub, bZuk?-.0125f:-.025f, bZuk?.025f:.05f); const float FedWeg=1.24f*FMath::Abs(FMath::Sin(FMath::DegreesToRadians(WagenNick)))+(bZuk?.60753f:.86f)*FMath::Abs(FMath::Sin(FMath::DegreesToRadians(WagenRoll))); const float FederLimit=FMath::Max(.025f,.075f+FMath::Min(0.f,WagenHub)); if(FedWeg>FederLimit){const float Skala=FederLimit/FedWeg;WagenNick*=Skala;WagenRoll*=Skala;}
		const FVector Lokal=FRotator(0,-WagenG[b],0).RotateVector(Fuesse/100-O);
		const bool bNahTuer=!bImAuto&&bLauf&&FMath::Abs(Lokal.Z)<2;
		// Limit door sweep around the player's body; if they step behind an open door, do not close through them.
		auto TuerFrei=[&](float Ist,float Soll,float MaxW,float Laenge,float Laengs,float Quer) {
			const float Dist=FMath::Sqrt(Laengs*Laengs+Quer*Quer);
			if(!bNahTuer||Quer<0||Dist>Laenge+.32f||Dist<.001f)return Soll;
			const float Winkel=FMath::RadiansToDegrees(FMath::Atan2(Quer,Laengs));
			const float Puffer=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(.32f/Dist,0.f,1.f)));
			if(Winkel-Puffer>MaxW||Winkel+Puffer<0)return Soll;
			return Ist>Winkel?FMath::Max(Soll,FMath::Clamp(Winkel+Puffer,0.f,MaxW)):FMath::Min(Soll,FMath::Clamp(Winkel-Puffer,0.f,MaxW));
		};
		float Hinten=bNahTuer&&Lokal.X<-1.30&&Lokal.Size2D()<7?96.f:0.f;
  if(bZuk){Hinten=bNahTuer&&Lokal.X<-2.18&&Lokal.Size2D()<5.2&&FMath::Abs(Lokal.Y)<1.9?103.f:0.f;
   // The top hinge must not sweep through a person standing immediately beneath it.
   if(bNahTuer&&Lokal.X<-2.16&&Lokal.X>-3.42&&FMath::Abs(Lokal.Y)<.85&&Lokal.Z<1.90){if(TuerA>70)Hinten=103;else Hinten=TuerA;}}

		for(int32 Seite=0;Seite<2;++Seite){
			const float SeiteY=Seite==0?Lokal.Y:-Lokal.Y;
			if(!bZuk)Hinten=TuerFrei(TuerA,Hinten,96.f,.70f,.70f-SeiteY,-1.885f-(float)Lokal.X);
			const bool bOffen=bNahTuer&&Lokal.X>(bZuk?.20f:-.75f)&&Lokal.X<(bZuk?1.35f:1.10f)&&SeiteY>(bZuk?.80f:.65f)&&SeiteY<2.4f;
			const float Vorn=TuerFrei(TuerVornA[Seite],bOffen?58.f:0.f,58.f,bZuk?.78f:1.05f,(bZuk?1.10f:.70f)-(float)Lokal.X,SeiteY-(bZuk?.80f:.654f));
			TuerVornA[Seite]=FMath::FInterpTo(TuerVornA[Seite],Vorn,Dt,7);
		}
		TuerA=FMath::FInterpTo(TuerA,Hinten,Dt,5);
		const FTransform T = WagenT(b); if (b) WagenD->SetRelativeLocationAndRotation((T.GetLocation() - MineO()) * 100, T.GetRotation()); else Wagen->SetRelativeLocationAndRotation(T.GetLocation() * Mz, T.GetRotation());
	}
	bHaenger = S.Ger[Kz::GHaenger] > 0; HaengLauf(false); if (LackIst != S.Lack) { LackIst = S.Lack; for (auto& C : Blech) { Setz(C, 0, bZuk&&S.Lack==0?FLinearColor::White:LackF[FMath::Clamp(S.Lack, 0, Kz::LackZahl - 1)]); C->MarkRenderStateDirty(); } }
	for (int32 I = 0; I < 2; ++I) { const FRotator D(0, HaengG[I], 0); const FVector K = HaengO[I] + D.Vector() * 1.7; Haenger[I]->SetVisibility(bHaenger&&WagenDa(I==1) && (I == 1) == b); Haenger[I]->SetRelativeLocationAndRotation(I ? (K - MineO()) * 100 : K * Mz, D); }
	static float RErz = 0; if (RErz <= 0) for (const TCHAR* N : { TEXT("SM_G_Erz"), TEXT("SM_G_Kohle") }) RErz = FMath::Max(RErz, (float)Netz(N)->GetBounds().SphereRadius / 100);
	auto Ladung = [&](int32 Ort) // Erz und Kohle auf der Ladeflaeche: versetzte Lagen, kein Brocken ragt durch eine Wand
	{
		const FKzZahl M = S.AutoMax(); const FTransform Tw = WagenT(Ort), Ta(FRotator(0, HaengG[Ort], 0), HaengO[Ort]); int32 N = 0; for (int32 A = 0; A < 2; ++A)
		{
			const int32 K = S.Fuhre[Ort][A].M > 0 ? FMath::Clamp(FMath::CeilToInt32(40 * FMath::Pow(10., S.Fuhre[Ort][A].Log() - M.Log())), 0, 41) : 0; for (int32 J = 0; J < K && N < 41; ++J, ++N)
			{
				auto Lege = [&](const FTransform& G, float X0, float X1, float Y1, float Z0, float R) { int32 I = N, La = 0, Nx = 4, Ny = 4; while (I >= Nx * Ny) { I -= Nx * Ny; ++La; Nx = Ny = La % 2 ? 3 : 4; } const float Ax = X0 + R, Bx = X1 - R, By = Y1 - R, Sx = (Bx - Ax) / 3, Sy = 2 * By / 3, Ve = La % 2 ? .5f : 0; const float Sr = FMath::Frac(FMath::Sin(N * 78.2f) * 437.5f); const FVector P(Ax + (I % Nx + Ve) * Sx, -By + (I / Nx + Ve) * Sy, Z0 + R * .72f + La * R * 1.25f); Zeig(6 + A, FTransform(G.GetRotation() * FRotator(N * 40, N * 70, N * 25).Quaternion(), G.TransformPosition(P) * Mz, FVector((R * (.86f + .14f * Sr)) / RErz * Mz / 100)), FLinearColor(1, 1, 1, 0)); };
				if(bZuk)Lege(Tw,-2.00f,.16f,.56f,.838f,.18f);else Lege(Tw, -1.82f, -.42f, .64f, .50f, .20f); if (bHaenger) Lege(Ta, -.93f, .93f, .62f, .54f, .19f);
			}
		}
	};
	if (!b)
	{
		if(WagenDa(false))Ladung(0); TArray<FTransform> T = FahrE; const int32 Mit = T.Num(); TArray<FLinearColor> Fw; TArray<float> Aw; Fw.Init(FLinearColor(1, 1, 1), Mit); Aw.Init(0, Mit); for (int32 I = 1; I < S.Masch.Num(); ++I) if (const FKzMaschine& M = S.Masch[I]; M.T > 4) // Bergleute bringen die Lieferung mit ihren eigenen Enten
		{
			const FVector2D O = Kz::ZellOrt(M.Y * Kz::BX + M.X); const float V = FMath::Sign(O.Y), Ph = FMath::Frac(Uhr / 19 + I * .37f), H = Ph < .25f ? Glatt3(Ph / .25f) : Ph < .6f ? 1 : 1 - Glatt3((Ph - .6f) / .3f), Y = FMath::Lerp((double)V * 74, O.Y, (double)H); if (Ph > .9f) continue; T.Add(FTransform(FRotator(0, V > 0 ? -90 : 90, 0), FVector(126.4, Y, .05) * 100)); Aw.Add(96 * Glatt3((Ph - .24f) / .03f) * (1 - Glatt3((Ph - .56f) / .03f))); if (Ph > .27f && Ph < .55f && Dt > 0 && FMath::FRand() < Dt * 9) Los(M.T == Kz::WErz ? 6 : 7, FVector(125.4, Y, 1.4) * Mz, FVector(O, 4.6) * Mz, .7f, 14, .13f, false);
		}
		for (int32 I = Mit; I < T.Num(); ++I) Fw.Add(I % 2 ? FLinearColor(1.35f, 1.0f, .62f) : FLinearColor(1.15f, .8f, .8f)); WagenTeile(T, Fw, Aw, S.Lack, Dt);
		if (Enten->GetInstanceCount() != T.Num()) { Enten->ClearInstances(); if (T.Num()) { Enten->AddInstances(T, false); for (int32 I = 0; I < T.Num(); ++I) Setz(Enten, I, I < Mit ? FLinearColor(1, 1, 1) : I % 2 ? FLinearColor(1.35f, 1.0f, .62f) : FLinearColor(1.15f, .8f, .8f)); } Enten->MarkRenderStateDirty(); } else if (T.Num()) Enten->BatchUpdateInstancesTransforms(0, T, false, false, true); return;
	}
	if(WagenDa(true))Ladung(1); { TArray<FLinearColor> Fw; TArray<float> Aw; Fw.Init(FLinearColor(1, 1, 1), FahrE.Num()); Aw.Init(0, FahrE.Num()); WagenTeile(FahrE, Fw, Aw, S.Lack, Dt); } if (Enten->GetInstanceCount() != FahrE.Num()) { Enten->ClearInstances(); if (FahrE.Num()) Enten->AddInstances(FahrE, false); for (int32 I = 0; I < FahrE.Num(); ++I) Setz(Enten, I, FLinearColor(1, 1, 1)); Enten->MarkRenderStateDirty(); } else if (FahrE.Num()) Enten->BatchUpdateInstancesTransforms(0, FahrE, false, false, true); if (const uint32 K = (FCrc::MemCrc32(S.Tief, sizeof(S.Tief), uint32(S.MinePlotActive)*131u+7u)^S.MineAirHash()) | 1; K != GartenK) { GartenK = K; GartenNetz(S); }
	TArray<FTransform> T[2]; TArray<int32> Nr[2]; for (int32 I = 0; I < S.Knollen.Num(); ++I) if (const FKzKnolle& K = S.Knollen[I]; K.N > 0) { const float Wa = I == MineZielK && SchlagT < .2f ? .02f * FMath::Sin(SchlagT * 70) : 0; T[K.W].Add(FTransform(FRotator(I * 23 % 30, I * 71, I * 13 % 25), FVector(K.X + Wa, K.Y, K.Z) * 100, FVector(K.Jetzt()))); Nr[K.W].Add(I); if (S.Edel(I) && S.Frei(K)) for (int32 J = 0; J < 5; ++J) { const float A = J * 1.26f + I, H = J ? .55f : 1.02f; Zeig(0, FTransform(FRotator(45, FMath::RadiansToDegrees(A), 45), (MineO() + FVector(K.X, K.Y, K.Z) + FVector(FMath::Cos(A) * (J ? .86f : 0), FMath::Sin(A) * (J ? .86f : 0), H) * K.Jetzt()) * Mz, FVector((.2f + .07f * (J % 2)) * K.Jetzt()) * Mz / 100), (I / 4 % 3 == 0 ? FLinearColor(.1f, 1, .45f, .55f) : I / 4 % 3 == 1 ? FLinearColor(1, .08f, .2f, .55f) : FLinearColor(.12f, .4f, 1, .55f)) * (.8f + .5f * FMath::Abs(FMath::Sin(Uhr * 2.4f + J * 1.7f)))); } }
	for (int32 A = 0; A < 2; ++A) { auto* C = MineK[A].Get(); if (C->GetInstanceCount() != T[A].Num()) { C->ClearInstances(); if (T[A].Num()) C->AddInstances(T[A], false); C->MarkRenderStateDirty(); } else if (T[A].Num()) C->BatchUpdateInstancesTransforms(0, T[A], false, false, true); for (int32 I = 0; I < T[A].Num(); ++I) Setz(C, I, FLinearColor(1, 1, 1), Nr[A][I] == MineZielK ? .16f : 0); }
}
void AKzWelt::MineStaub(const FVector& P, int32 Art) { static const FLinearColor F[3] = { { .30f, .18f, .09f }, { .42f, .16f, .08f }, { .05f, .05f, .06f } }; for (int32 I = 0; I < 9 && Teile.Num() < 220; ++I) { FTeil T; T.P = P * Mz; const FVector D = FMath::VRand(); T.V = FVector(D.X * 26, D.Y * 26, FMath::FRandRange(20.f, 52.f)); T.Sk = .12f; T.Dauer = FMath::FRandRange(.3f, .6f); T.Gr = FMath::FRandRange(.006f, .017f); T.F = F[Art] * FMath::FRandRange(.7f, 1.3f); T.F.A = 0; T.Dr = FMath::VRand() * 400; T.Boden = T.P.Z - 9; Teile.Add(T); } }

// Portable lamps and a small freight cage use the same period steel fittings as the rest of the site.
void AKzWelt::MinenGeraete(const FKzStand& S)
{
	auto NetzTeil = [this](const TCHAR* N, bool bSchatten)
	{
		auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Netz(N)); ArtOberflaechen(C); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->SetCastShadow(bSchatten); C->RegisterComponent(); C->SetVisibility(false); return C;
	};
	const int32 Zahl = FMath::Min(16, S.MinenLampen.Num());
	while (MinenLichter.Num() < Zahl)
	{
		MinenLichtModelle.Add(NetzTeil(TEXT("SM_G_VLampe"), true));
		auto* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetMobility(EComponentMobility::Movable); L->SetLightingChannels(true, false, false); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(1.2f); L->SetAttenuationRadius(550); L->SetSourceRadius(10); L->SetIndirectLightingIntensity(0); L->SetVolumetricScatteringIntensity(0); L->SetLightColor(FLinearColor(1, .78f, .52f)); L->SetCastShadows(true); L->RegisterComponent(); L->SetVisibility(false); MinenLichter.Add(L);
	}
	const FVector AugeM = Kamera->GetComponentLocation() / 100;
	for (int32 I = 0; I < MinenLichter.Num(); ++I)
	{
		auto* C = MinenLichtModelle[I].Get(); auto* L = MinenLichter[I].Get();
		const bool bDa = I < Zahl && bLauf && (S.MinenLampen[I].X > 4000) == bMine;
		if (bDa) { const FVector P = S.MinenLampen[I]; C->SetWorldLocation(P * 100); C->SetWorldScale3D(FVector(.26f)); L->SetWorldLocation((P + FVector(.156, 0, 1.1)) * 100); const float D = FVector::Distance(P, AugeM); C->SetVisibility(D < 100); L->SetVisibility(D < 11); }
		else { C->SetVisibility(false); L->SetVisibility(false); }
	}
	// Same eight-piece mechanism for each visible remote player; never modify collision or persistent state.
	const TCHAR* WinchParts[8]={TEXT("SM_Art_MineWinchStand"),TEXT("SM_Art_MineWinchDrum"),TEXT("SM_Art_MineWinchBoom"),TEXT("SM_Art_MineWinchPulley"),TEXT("SM_Art_MineWinchRope"),TEXT("SM_Art_MineWinchHook"),TEXT("SM_Art_MineWinchRope"),TEXT("SM_Art_MineWinchRope")};
	auto Pool=[&](TArray<TObjectPtr<UStaticMeshComponent>>& Modelle,int32 Aktiv){while(Modelle.Num()<Aktiv*8)for(const TCHAR* N:WinchParts)Modelle.Add(NetzTeil(N,true));for(int32 I=0;I<Modelle.Num();++I)Modelle[I]->SetVisibility(I<Aktiv*8);};
	auto Rig=[&](TArray<TObjectPtr<UStaticMeshComponent>>& Modelle,int32 Start,const FVector& Basis,const FVector& Kopf,const FVector& Haken,float Winkel){
		const FVector Pivot=Basis+FVector(0,0,2.67),Spitze(Kopf.X,Kopf.Y,2.67),Richtung=(Spitze-Pivot).GetSafeNormal2D();const FRotator Dreh(0,Richtung.Rotation().Yaw,0);
		auto Pose=[&](int32 I,const FVector& P,const FQuat& Q,const FVector& Mass){auto* C=Modelle[Start+I].Get();C->SetWorldLocationAndRotation(P*100,Q);C->SetWorldScale3D(Mass);};
		Pose(0,Basis,Dreh.Quaternion(),FVector(1));const FVector Trommel=Basis+Dreh.RotateVector(FVector(-.10,0,.78));
		Pose(1,Trommel,Dreh.Quaternion()*FQuat(FVector(0,1,0),FMath::DegreesToRadians(Winkel)),FVector(1));
		Pose(2,Pivot,Dreh.Quaternion(),FVector(FMath::Max(.15,FVector::Dist2D(Pivot,Spitze)),1,1));Pose(3,Spitze,Dreh.Quaternion(),FVector(1));
		auto Kabel=[&](int32 I,FVector A,FVector B){const FVector V=B-A;Pose(I,A,V.IsNearlyZero()?FQuat::Identity:FRotationMatrix::MakeFromZ(V).ToQuat(),FVector(1,1,FMath::Max(.01,V.Size())));};
		Kabel(4,Haken,Kopf);Pose(5,Haken,Dreh.Quaternion(),FVector(1));Kabel(6,Trommel+FVector(0,0,.18),Pivot+FVector(0,0,.075));Kabel(7,Pivot+FVector(0,0,.075),Spitze+FVector(0,0,.075));
	};
	const bool bWinde=bMine&&bLauf&&bWindeSicht;Pool(WindenModelle,bWinde?1:0);if(bWinde)Rig(WindenModelle,0,WindeBasis,WindeKopf,WindeHaken,WindeWinkel);
	const int32 FernZahl=bMine&&bLauf?FMath::Min(16,FernWinden.Num()):0;Pool(FernWindenModelle,FernZahl);
	for(int32 I=0;I<FernZahl;++I){const FKzFernWinde& PoseFern=FernWinden[I];Rig(FernWindenModelle,I*8,PoseFern.Basis,PoseFern.Kopf,PoseFern.Haken,PoseFern.Winkel);}
	const bool bFracht = bMine && bLauf && S.Ger[Kz::GFrachtLift] > 0;
    if(bFracht&&!FrachtModelle.Num())for(const TCHAR* N:{TEXT("SM_G_LiftKorb"),TEXT("SM_G_Erz"),TEXT("SM_G_Kohle")})FrachtModelle.Add(NetzTeil(N,true));
    Pool(FrachtWindenModelle,bFracht?1:0);
    for(auto& C:FrachtModelle)C->SetVisibility(bFracht);
    if(!bFracht||FrachtModelle.Num()!=3)return;
    const FVector Ort=S.FrachtOrt.X>4000?S.FrachtOrt:MineO()+FVector(7.5,-6,0);
    const FVector Basis=S.FrachtBasis.X>4000?S.FrachtBasis:MineO()+FVector(8.7,-6,0);
    const float KorbZ=S.FrachtKorbZ();const FVector KorbOrt(Ort.X,Ort.Y,KorbZ);
    FrachtModelle[0]->SetWorldLocationAndRotation(KorbOrt*100,FRotator(0,(Basis-KorbOrt).Rotation().Yaw,0));
    FrachtModelle[0]->SetWorldScale3D(FVector(.47f));
    const FVector Kopf(Ort.X,Ort.Y,2.55f),Haken=KorbOrt+FVector(0,0,1.30f);
    Rig(FrachtWindenModelle,0,Basis,Kopf,Haken,FMath::RadiansToDegrees((.25f-KorbZ)/.18f));
    for(int32 I=0;I<2;++I){auto* C=FrachtModelle[I+1].Get();C->SetVisibility(S.Fracht[I].M>0);C->SetWorldScale3D(FVector(.22f));C->SetWorldLocation((KorbOrt+FVector(0,I?.16f:-.16f,.30f))*100);}
}


void AKzSteuerung::HelmSchalten()
{
    if (!Laeuft()) return; if (S.Ger[Kz::GHelm] <= 0) { Melde(TEXT("Stirnlampe fehlt"), TEXT("Kaufe zuerst eine Stirnlampe unter Geräte."), 3); return; } bHelmAn = !bHelmAn; if (Welt) Welt->bHelmAn = bHelmAn; Ton((int32)EKzTon::Klick); Melde(bHelmAn ? TEXT("Stirnlampe an") : TEXT("Stirnlampe aus"), FString(), 1.4f);
}
void AKzSteuerung::LampeStellen()
{
    if (!Laeuft() || Faehrt() || bKran || bSeil || AutoT >= 0) return; if (!bBoden || S.MinePlotLampTotal() >= FMath::Min(16, S.Ger[Kz::GLampe])) { Melde(TEXT("Keine Lampe aufgestellt"), bBoden ? TEXT("Kaufe eine freie Arbeitslampe im Minen-Skilltree.") : TEXT("Stelle die Lampe auf festem Boden auf."), 3); return; } if (Gast()) { Senden(TuLampe); Melde(TEXT("Arbeitslampe angefordert"), TEXT("Der Gastgeber stellt sie auf."), 2); return; } if (S.LampeSetzen(Pos)) { Ton((int32)EKzTon::Kauf, .5f); Melde(TEXT("Arbeitslampe aufgestellt"), FString::Printf(TEXT("Noch %d frei"), FMath::Min(16, S.Ger[Kz::GLampe]) - S.MinePlotLampTotal()), 2); } else Melde(TEXT("Hier ist kein Platz"), TEXT("Suche einen ebenen Standort mit etwas Abstand zur nächsten Lampe."), 3);
}
bool AKzSteuerung::FrachtAktion()
{
    if(!Laeuft()||!InMine()||bFahrt||bSeil||AutoT>=0)return false;
    if(S.Ger[Kz::GFrachtLift]<=0){Melde(TEXT("Materialaufzug fehlt"),TEXT("Schalte den Materialaufzug im Minen-Skilltree frei."),3);return true;}
    if(S.FrachtRest>0){Melde(S.FrachtBlockiert()?TEXT("Schacht versperrt"):S.FrachtPhase==FKzStand::FrachtRunter?TEXT("Leerer Korb fährt herunter"):TEXT("Förderkorb fährt hoch"),S.FrachtBlockiert()?TEXT("Der Korb bleibt sicher stehen, bis der Schacht frei ist."):FString::Printf(TEXT("Noch %.0f Sekunden"),S.FrachtRest),3);return true;}
    const bool Unten=Pos.Z<-1.8;
    if(Gast()){Senden(TuFracht);Melde(TEXT("Materialaufzug angefordert"),TEXT("Warte auf den Korb und drücke H zum Beladen."),2);return true;}
    if(Unten&&S.FrachtPhase==FKzStand::FrachtOben)
    {
        if((S.Fracht[0]+S.Fracht[1]).M>0){Melde(TEXT("Förderkorb belegt"),TEXT("Die Ladung bleibt oben, bis das Auto Platz hat."),4);return true;}
        if((Korb[0]+Korb[1]).M<=0){Melde(TEXT("Dein Korb ist leer"),FString(),2);return true;}
        if(S.FrachtRufen(Pos)){Melde(TEXT("Leerer Korb fährt herunter"),TEXT("Warte daneben und drücke H erneut zum Beladen."),4);return true;}
        Melde(TEXT("Freier Schacht erforderlich"),TEXT("Steh auf festem Boden neben einem freien Schacht, damit der Korb Platz hat."),4);return true;
    }
    if(Unten&&S.FrachtPhase==FKzStand::FrachtUnten)
    {
        const FKzZahl X=S.FrachtLaden(Korb,Pos);
        if(X.M>0){Laut(EKzLaut::Laden,.8f);Melde(TEXT("Förderkorb fährt hoch"),Kz::WareText(5,X)+TEXT(" werden oben automatisch ins Auto geladen."),4);}
        else Melde(TEXT("Korb nicht beladbar"),TEXT("Geh direkt zum Korb am freien Schacht; bei leerem Inventar kannst du oben H zum Rückruf drücken."),4);
        return true;
    }
    if(!Unten&&S.FrachtNahOben(Pos))
    {
        if(S.FrachtRueckruf(Pos)){Melde(TEXT("Leerer Korb wird hochgezogen"),FString(),3);return true;}
        const FKzZahl X=S.FrachtEntladen();
        if(X.M>0){Laut(EKzLaut::Laden,.8f);Melde(TEXT("Förderkorb entladen"),Kz::WareText(5,X)+TEXT(" liegen jetzt im Auto."),3);}
        else Melde(TEXT("Materialaufzug"),(S.Fracht[0]+S.Fracht[1]).M>0?TEXT("Park die Ente in der Ladezone mit freier Kapazität. Die Ladung bleibt im Korb."):TEXT("Unten H drücken, um den leeren Korb zu rufen."),4);
        return true;
    }
    Melde(TEXT("Zum Materialaufzug gehen"),TEXT("H funktioniert nur am Korb oder vom freien Schachtgrund."),3);return true;
}

bool AKzSteuerung::Winde() // F: personal winch. Legacy instant cargo assist remains only before freight unlock.
{
	if (!InMine() || Pos.Z > -1.8 || AutoT >= 0) return false; if (bSeil) return true;
	if(!bBoden){Melde(TEXT("Noch nicht auf festem Boden"),TEXT("Warte, bis du gelandet bist."),2);return true;}
	const FVector M=AKzWelt::MineO(),L=Pos-M;
	if(!S.MineBodySky(L.X,L.Y,L.Z)){Melde(TEXT("Fels über dir"),TEXT("Die Seilwinde braucht einen offenen Schacht von Körperbreite."),3);return true;}
	if(S.Ger[Kz::GFrachtLift]<=0&&(Korb[0].M>0||Korb[1].M>0)){const FKzZahl X=S.Lade(Korb);if(X.M>0){if(Gast())Senden(TuLade);Laut(EKzLaut::Laden);Melde(TEXT("Korb hochgezogen"),Kz::WareText(5,X)+TEXT(" liegen jetzt im Auto."),2.5f);return true;}}
	FVector Ziel,Basis;if(!S.MineHoistLanding(L,Ziel,Basis)){Melde(TEXT("Kein fester Schachtrand"),TEXT("Die Winde benötigt eine freie Stelle am Rand."),3);return true;}
	HandAus();bSeil=true;SeilPhase=0;SeilV=0;WindenWinkel=0;WindenStart=Pos;WindenLand=M+Ziel;WindenBasis=M+Basis;WindenHaken=2.55f;
	const FVector D=(WindenLand-WindenStart).GetSafeNormal2D();Welt->bWindeSicht=true;Welt->WindeBasis=WindenBasis;Welt->WindeKopf=FVector(Pos.X+D.X*.22,Pos.Y+D.Y*.22,2.55);Welt->WindeHaken=Welt->WindeKopf;Welt->WindeWinkel=0;
	Laut(EKzLaut::SeilAn,.55f,.80f);Melde(TEXT("Seilwinde wird abgelassen"),TEXT("Warte auf den Haken."),2);return true;
}
void AKzSteuerung::MineBefreien()
{
 if(Schirm!=EKzSchirm::Pause||!InMine()||bFahrt||bSeil||AutoT>=0)return;
 FVector Local=Pos-AKzWelt::MineO();bool bEingang=false;
 if(!S.MineRescue(Local,bEingang)){Geh(EKzSchirm::Spiel);Melde(TEXT("Kein Festsitzen erkannt"),TEXT("Nutze den freien Gang oder die Seilwinde mit F."),3);return;}
 HandAbbruch();Pos=AKzWelt::MineO()+Local;VZ=0;bBoden=true;bSeil=false;SeilV=0;if(Welt)Welt->bWindeSicht=false;Nah=-1;GrabK=-1;Geh(EKzSchirm::Spiel);Melde(TEXT("Feststecken behoben"),bEingang?TEXT("Du bist am Mineneingang. Dein Korb bleibt erhalten."):Local.Z<-.09f?TEXT("Die Seilwinde ist wieder nutzbar. Dein Korb bleibt erhalten."):TEXT("Du stehst wieder frei. Dein Korb bleibt erhalten."),3);
}
void AKzSteuerung::SeilLauf(const FVector& Alt,float Dt)
{
	Pos=Alt;VZ=0;const FVector M=AKzWelt::MineO(),Lo=Pos-M,D=(WindenLand-WindenStart).GetSafeNormal2D();
	const float VorHaken=WindenHaken;
	auto Stop=[&](bool bGut){bSeil=false;SeilV=0;bBoden=bGut;if(!bGut&&Welt)Welt->bWindeSicht=false;Laut(EKzLaut::SeilAus,.45f,.80f);if(!bGut)Melde(TEXT("Winde angehalten"),TEXT("Der Schacht ist nicht mehr frei."),3);};
	if(SeilPhase<2&&!S.MineBodySky(Lo.X,Lo.Y,Lo.Z)){Stop(false);return;}
	if(SeilPhase==0){ // Visible cable lowers before it attaches; the player's feet stay put.
		const float Ziel=Pos.Z+.78f;SeilV=FMath::Min(55.f,FMath::Max(7.f,SeilV+18*Dt));WindenHaken=FMath::Max(Ziel,WindenHaken-SeilV*Dt);bBoden=true;
		if(WindenHaken<=Ziel+.001f){SeilPhase=1;SeilV=0;Laut(EKzLaut::Haken,.45f,.85f);}
	} else if(SeilPhase==1){ // Strictly vertical powered ascent, swept against the full body.
		bBoden=false;SeilV=FMath::Min(FMath::Min(SeilV+18*Dt,52.f),1.2f+1.5f*(float)(.45-Pos.Z));
		const float Wunsch=FMath::Min(.45f,(float)Pos.Z+SeilV*Dt);const float Sicher=S.MineSweepHeight(Lo.X,Lo.Y,Pos.Z,Wunsch);
		Pos.Z=Sicher;WindenHaken=Pos.Z+.78f;if(Sicher<Wunsch-.005f){Stop(false);return;}
		if(Pos.Z>=.449f){Pos.Z=.45f;SeilPhase=2;SeilV=0;}
	} else if(SeilPhase==2){ // At surface height only, the boom retracts to the nearest solid rim.
		bBoden=false;const FVector Q=WindenLand-Pos;const float Dist=Q.Size2D();SeilV=FMath::Min(2.4f,SeilV+3*Dt);
		if(Dist<=SeilV*Dt+.015f){Pos.X=WindenLand.X;Pos.Y=WindenLand.Y;SeilPhase=3;SeilV=0;}else Pos+=Q.GetSafeNormal2D()*SeilV*Dt;
		WindenHaken=Pos.Z+.78f;
	} else { // Lower to the rim before letting go; do not make the player fall back in.
		const float Boden=WindenLand.Z;Pos.Z=FMath::Max(Boden,(float)Pos.Z-.68f*Dt);WindenHaken=Pos.Z+.78f;
		if(Pos.Z<=Boden+.001f){Pos.Z=Boden;Stop(true);}
	}
	WindenWinkel=FMath::Fmod(WindenWinkel+(VorHaken-WindenHaken)*315.f,360.f);
	Welt->bWindeSicht=true;Welt->WindeBasis=WindenBasis;Welt->WindeKopf=FVector(Pos.X+D.X*.22,Pos.Y+D.Y*.22,2.55);Welt->WindeHaken=FVector(Welt->WindeKopf.X,Welt->WindeKopf.Y,WindenHaken);Welt->WindeWinkel=WindenWinkel;
}
float AKzSteuerung::HandTakt() const { return (Hand == Graben ? 1.05f / ((1 + .15f * S.Ger[Kz::GSchaufel]) * S.MineDigTempo()) : Hand == Hacken ? 1.f / (1 + .15f * S.Ger[Kz::GHacke]) : Hand == AutoHeck ? .8f : Kz::Zeug[ZeugHand].Takt) / S.HandTempo(); }
void AKzSteuerung::MineSchritt(FVector2D& P, float& B) // Waende im Vorort und Bodenhoehe
{
	const FVector2D Mo(AKzWelt::MineO()); FVector2D L = P - Mo; auto Kiste = [&](float X, float Y, float Hx, float Hy) { const double Dx = L.X - X, Dy = L.Y - Y, A = Hx + .35 - FMath::Abs(Dx), C = Hy + .35 - FMath::Abs(Dy); if (A <= 0 || C <= 0) return; if (A < C) L.X += Dx < 0 ? -A : A; else L.Y += Dy < 0 ? -C : C; };
	Kiste(8.7f, 3.75f, .08f, 7.3f); Kiste(8.7f, -9.6f, .08f, 1.5f); if (L.X > 8.7) for (int32 S_ = -1; S_ < 2; S_ += 2) Kiste(8.7f, S_ * 36.f, .08f, 24.6f); Kiste(21.6f, 21, .8f, 2); Kiste(21.6f, -31, .8f, 2); L.X = FMath::Clamp(L.X, -14.1, 25.5); L.Y = FMath::Clamp(L.Y, L.X < 8.7 ? -10.8 : -70., L.X < 8.7 ? 10.8 : 70.);
	if(S.MineVoxelMode())
	{
		// Pos may come from an older save/network terrain correction or the old centre-only fall.
		FVector Local=Pos-FVector(Mo,0);if(S.MineRecoverBody(Local)){L+=FVector2D(Local)-(FVector2D(Pos)-Mo);Pos=Local+FVector(Mo,0);VZ=0;bBoden=false;}
		const FVector2D V0=FVector2D(Pos)-Mo,Move=L-V0;
		const int32 Steps=FMath::Max(1,FMath::CeilToInt(Move.Size()/.12));const FVector2D Step=Move/Steps;
		FVector2D Cur=V0;float Feet=Pos.Z;
		auto Support=[&](const FVector2D& Q,float At){return Q.X<8.f?S.MineBodyFloor(Q.X,Q.Y,At):(Q.X>14&&Q.X<16?.14f:0.f);};
		auto MoveTo=[&](const FVector2D& Q){
			if(Q.Equals(Cur,1.e-6))return;
			if(S.MineFits(Q.X,Q.Y,Feet)&&Support(Q,Feet)<=Feet+.015f){Cur=Q;return;}
			// Only grounded movement may step up one 50cm voxel. Never snap up into a ceiling.
			if(!bBoden||VZ>0)return;
			const float Up=FMath::Max(Feet,Support(Q,Feet+.51f));
			if(Up<=Feet+.01f||Up>Feet+.52f||!S.MineFits(Q.X,Q.Y,Up))return;
			if(S.MineSweepHeight(Cur.X,Cur.Y,Feet,Up)<Up-.005f)return;
			Cur=Q;Feet=Up;
		};
		for(int32 I=0;I<Steps;++I){const FVector2D Want=Cur+Step;MoveTo(Want);if(!Cur.Equals(Want,1.e-6)){MoveTo(FVector2D(Want.X,Cur.Y));MoveTo(FVector2D(Cur.X,Want.Y));}}
		Pos.Z=Feet;P=Cur+Mo;B=Support(Cur,Feet);return;
	}
	{ // Felswaende halten einen auf, an steilen Stellen rutscht man hinunter
		const FVector2D V0 = FVector2D(Pos) - Mo; const float Hier = S.GartenZ(V0.X, V0.Y); auto Wand = [&](const FVector2D& Q) { const FVector2D D = Q - V0; const double Le = D.Size(); if (Le < 1e-5) return false; const FVector2D A = Q + D / Le * .3; const float Z = S.GartenZ(A.X, A.Y); return Z > Pos.Z + 1 && Z > Hier + .9f; };
		if (Wand(L)) { if (!Wand(FVector2D(L.X, V0.Y))) L.Y = V0.Y; else if (!Wand(FVector2D(V0.X, L.Y))) L.X = V0.X; else L = V0; }
		const FVector2D G((S.GartenZ(L.X + .25f, L.Y) - S.GartenZ(L.X - .25f, L.Y)) * 2, (S.GartenZ(L.X, L.Y + .25f) - S.GartenZ(L.X, L.Y - .25f)) * 2); if (bBoden && G.Size() > 1.8) L -= G.GetSafeNormal() * FMath::Min(.2, 5. * GetWorld()->GetDeltaSeconds());
	}
	P = L + Mo; B = L.X < 8 ? S.GartenZ(L.X, L.Y) : L.X > 14 && L.X < 16 ? .14f : 0;
}
void AKzSteuerung::MineNah() // Erz, Erde oder Auto: was vor einem ist
{
	GrabK = -1; Welt->MineZielK = -1; const bool bM = InMine(); auto Pr = [&](int32 N, const FVector& O_, float R, float& Best) { const float L = FVector::Dist2D(Pos, O_) / R; if (L < 1 && L < Best && Pos.Z < 4 && Pos.Z > -1.5) { Best = L; Nah = N; } }; float Best = 1; if(AKzWelt::WagenDa(bM)){Pr(AutoHeck, AKzWelt::AutoOrt(bM, 1), AKzWelt::bHaenger ? 2.7f : 1.9f, Best); Pr(AutoTuer, AKzWelt::AutoOrt(bM, 2), 1.5f, Best); Pr(AutoTuer, AKzWelt::AutoOrt(bM, 3), 1.5f, Best);}
	if (!bM || Nah >= 0 || bSeil) return; const FVector A = Pos + FVector(0, 0, 1.12) - AKzWelt::MineO(), D = Blick.Vector(); FVector Fels;float FelsDist=9;const bool bFels=S.MineRay(A,D,3.2f,Fels,FelsDist);float Tr=bFels?FelsDist+.34f:9.f; for (int32 I = 0; I < S.Knollen.Num(); ++I) { const FKzKnolle& K = S.Knollen[I]; if (!S.Frei(K)) continue; const FVector V = FVector(K.X, K.Y, K.Z) - A; const float L = V | D, Q = (V - D * L).Size(); if (L > 0 && L < 3.3f && Q < K.Jetzt() + .22f && L < Tr) { Tr = L; GrabK = I; } }
	if (GrabK >= 0) { Nah = Hacken; Welt->MineZielK = GrabK; const FKzKnolle& K = S.Knollen[GrabK]; GrabP = FVector(K.X, K.Y, K.Z) - D * K.Jetzt(); return; }
	if(bFels&&S.MineColumn(Fels.X,Fels.Y)>=0){Nah=Graben;GrabP=Fels;}
}
// One presentation predicate for both mining materials, with the original HUD tolerance.
bool AKzSteuerung::KorbVoll() const { return !(S.KorbMax() - (Korb[0]+Korb[1]) >= FKzZahl(1e-6)); }
bool AKzSteuerung::KorbVollHinweis() const
{
    return Laeuft() && InMine() && !bFahrt && AutoT<0 && KorbVoll() &&
        (Nah==Hacken || Floats.ContainsByPredicate([](const FKzFloat& F){return F.Art==3;}));
}
static bool MineMengeFloat(const FKzFloat& F){return F.Text.StartsWith(TEXT("+"))&&(F.Text.EndsWith(TEXT(" Erz"))||F.Text.EndsWith(TEXT(" Kohle")));}
void AKzSteuerung::MineGriff(bool bErst)
{
	int32 Gx = 0, Gy = 0; GetViewportSize(Gx, Gy); auto Text = [&](const FString& T, int32 Art) { FKzFloat F; F.Ort = FVector2D(Gx * .5f + FMath::FRandRange(-40.f, 40.f), Gy * .43f - 30 + FMath::FRandRange(-12.f, 12.f)); F.Text = T; F.Art = Art; if (Floats.Num() > 20) Floats.RemoveAt(0); Floats.Add(F); }; auto Nein = [&](const TCHAR* T) { if (bErst) { Ton((int32)EKzTon::Nein); Text(T, 2); } }; if (bPad && O.bWackeln) PlayDynamicForceFeedback(.22f, .06f, true, true, false, false);
	if (Hand == Graben) { if (Nah != Graben) return; Welt->SchlagT = 0; const int32 A = FMath::RoundToInt32(GrabP.X * 100), B = FMath::RoundToInt32(GrabP.Y * 100); const int32 Be = FMath::Clamp(FMath::RoundToInt32(GrabP.Z * -20), 0, Kz::GTief); if(S.MineDigProtected(GrabP)){Nein(GrabP.Z< -500.f?TEXT("Maximale Tiefe: 500 m"):TEXT("Feste Schachtgrenze - nicht abbaubar"));return;}if(!S.Grabe(A/100.f,B/100.f,Be)){int32 Spans=0;for(const auto& Pair:S.MineAir)Spans+=Pair.Value.Num();if(Spans>=FKzStand::MineMaxSpans)Nein(TEXT("Tunnelgrenze erreicht - andere Wand versuchen"));else if(S.MineSolid(GrabP.X,GrabP.Y,GrabP.Z))Nein(TEXT("Fels nicht getroffen - neu zielen"));return;} if (Gast()) Senden(TuGrab, (A + 2000) | (Be << 12), B); Welt->MineStaub(AKzWelt::MineO() + GrabP + FVector(0,0,.1), 0); Laut(EKzLaut::Schaufel, .8f); return; }
	if (Hand == Hacken)
	{
		if (Nah != Hacken || !S.Knollen.IsValidIndex(GrabK)) return; const int32 K = GrabK, W = S.Knollen[K].W; const FKzZahl X = S.Hacke(K, S.KorbMax() - (Korb[0] + Korb[1])); if (X.M <= 0) { if(KorbVoll()&&bErst){Ton((int32)EKzTon::Nein);Floats.RemoveAll([](const FKzFloat& F){return F.Art==3||MineMengeFloat(F);});Text(TEXT("Korb ist voll"),3);} return; } Welt->SchlagT = 0; if (Gast()) Senden(TuHack, K); Korb[W] = Korb[W] + X; Welt->MineStaub(AKzWelt::MineO() + GrabP, 1 + W); Laut(EKzLaut::Hacke, .8f, W ? .88f : 1); if(KorbVoll()){Floats.RemoveAll([](const FKzFloat& F){return F.Art==3||MineMengeFloat(F);});Text(TEXT("Korb ist voll"),3);}
        else Text(TEXT("+") + Kz::WareText(5 + W, X) + (W ? TEXT(" Kohle") : TEXT(" Erz")), S.HandRausch > 0); if (!S.Knollen[K].N) { Ton((int32)EKzTon::Kauf, .6f); if (S.EdelFund.M > 0) { Melde(TEXT("Ein Edelstein!"), Kz::Fmt(S.EdelFund) + TEXT(" Francs vom Juwelier"), 4); Ton((int32)EKzTon::Gold); S.EdelFund = FKzZahl(); } } return;
	}
	const bool bM = InMine(); if(BusAktiv()&&(!AKzWelt::WagenDa(bM)||FMath::Abs(Netz->Bus.Tempo)>3.f||FVector::Dist2D(Pos,AKzWelt::AutoOrt(bM,1))>3.f)){Nein(TEXT("Das Auto ist nicht hier oder fährt gerade."));return;} if (!bM && (AKzWelt::WagenO[0].X < 58 || AKzWelt::WagenO[0].X > 136 || FMath::Abs(AKzWelt::WagenO[0].Y) > 48)) { Nein(TEXT("Park das Auto erst auf der Baustelle")); return; } const FKzZahl ErzVor=S.Fuhre[0][0],KohleVor=S.Fuhre[0][1]; const FKzZahl X = bM ? S.Lade(Korb) : S.LadeAus(); if (X.M <= 0) { Nein(bM ? Korb[0].M > 0 || Korb[1].M > 0 ? TEXT("Das Auto ist voll") : TEXT("Dein Korb ist leer") : S.Fuhre[0][0].M > 0 || S.Fuhre[0][1].M > 0 ? TEXT("Der Vorrat ist voll") : TEXT("Das Auto ist leer")); return; }
	if (Gast()) Senden(bM ? TuLade : TuAus); Welt->SchlagT = 0; if(bM)Laut(EKzLaut::Laden,.9f);else{const FKzZahl Erz=ErzVor-S.Fuhre[0][0],Kohle=KohleVor-S.Fuhre[0][1];const bool bKohle=Kohle.M>0&&Kohle>=Erz;const FKzZahl MaxHand=S.AutoMax()*.125;const float Menge=MaxHand.M>0?(float)FMath::Clamp(FMath::Pow(10.,FMath::Clamp(X.Log()-MaxHand.Log(),-6.,0.)),0.,1.):1.f;const float Wucht=FMath::Sqrt(Menge); LautBei(bKohle?EKzLaut::AutoAusKohle:EKzLaut::AutoAusErz,AKzWelt::AutoOrt(false,1)+FVector(0,0,.4),FMath::Lerp(.23f,.80f,Wucht),FMath::Lerp(1.14f,.96f,Wucht));} Text((bM ? TEXT("Geladen: ") : TEXT("Ausgeladen: ")) + Kz::WareText(5, X), 0);
}
void AKzSteuerung::Losfahren() { if (BusAktiv() || AutoT >= 0) return; HandAus(); AutoT = 0; bAutoHin = !InMine(); bMineTravelPending=Gast()&&bAutoHin;MineTravelPermit=0;MineTravelWait=0;if(bMineTravelPending)Senden(TuMineTravelBegin,S.MinePlotActive); Laut(EKzLaut::Hupe, .5f); }
void AKzSteuerung::AutoFahrt(float Dt) // schwarze Blende, dahinter der Ortswechsel
{
	if(bMineTravelPending){MineTravelWait+=Dt;if(MineTravelPermit<0||MineTravelWait>8.f){Senden(TuMineTravelCancel);bMineTravelPending=false;AutoT=-1;FahrV=0;Ton((int32)EKzTon::Nein);Melde(TEXT("Fahrt zur Mine abgebrochen"),TEXT("Die Grundstücksauswahl wurde geändert. Versuche es erneut."),4);return;}if(MineTravelPermit!=S.MinePlotActive){AutoT=FMath::Min(.98f,AutoT+Dt);return;}bMineTravelPending=false;}
	const float V = AutoT; AutoT += Dt; if (V < 1.1f && AutoT >= 1.1f)
	{
		S.Fahre(bAutoHin); if (Gast()) Senden(TuFahr, bAutoHin); VZ = 0; bBoden = true; if (bFahrt) { AKzWelt::WagenO[bAutoHin] = bAutoHin ? AKzWelt::MineO() + FVector(18.6, -62, .02) : FVector(204, -24.6, .1); AKzWelt::WagenG[bAutoHin] = bAutoHin ? 90 : 180; { const FVector Vo = AKzWelt::WagenO[bAutoHin]; const float Vg = AKzWelt::WagenG[bAutoHin]; AKzWelt::WagenZurueck(); AKzWelt::WagenO[bAutoHin] = Vo; AKzWelt::WagenG[bAutoHin] = Vg; } FahrV = 9; FahrL = 0; Pos = AKzWelt::WagenO[bAutoHin]; Blick = FRotator(-10, AKzWelt::WagenG[bAutoHin], 0); if (bAutoHin) Melde(FString::Printf(TEXT("Grundstück %d"),S.MinePlotActive),S.GartenRest()<=.3f?TEXT("Wenig Erz übrig. Weitere Grundstücke auf der Baustelle im Skilltree kaufen."):TEXT("Park neben dem Garten mit dem Schuppen, dann steig aus und grab."),5); } else if (bAutoHin) { Pos = AKzWelt::MineO() + FVector(9.75, -5.6, 0); Blick = FRotator(-6, 178, 0); Melde(FString::Printf(TEXT("Grundstück %d"),S.MinePlotActive),S.GartenRest()<=.3f?TEXT("Altes Grundstück bleibt erhalten. Neue Grundstücke im Skilltree auf der Baustelle."):TEXT("Grab die Erde weg und hack Erz und Kohle heraus."),5); } else { Pos = AKzWelt::AutoOrt(false, 1) + FVector(-1.4, 0, .1); Blick = FRotator(-12, 0, 0); }
	}
	if (AutoT > 2.1f) AutoT = -1;
}
FString AKzSteuerung::MineText(bool bZwei) const // was am Auto, an der Erde oder am Erz moeglich ist
{
	const bool bM = InMine(); auto Kg = [](const FKzZahl& X) { return X.M > 0 ? Kz::WareText(5, X) : FString(TEXT("0 kg")); };
	if (Nah == Graben) {if(bZwei)return FString();if(S.MineDigProtected(GrabP))return GrabP.Z< -500.f?TEXT("Maximale Tiefe: 500 m"):TEXT("Feste Schachtgrenze - nicht abbaubar");return TEXT("[{E}]  halten: Erde wegschaufeln");} if (Nah == Hacken) { if(KorbVoll())return bZwei?FString(TEXT("Korb erst leeren")):FString(TEXT("Korb ist voll")); if(!S.Knollen.IsValidIndex(GrabK))return FString();const FKzKnolle& K=S.Knollen[GrabK];return bZwei?FString::Printf(TEXT("Noch %d Schläge drin"),K.N):FString(K.W?TEXT("[{E}]  halten: Kohle abhacken"):TEXT("[{E}]  halten: Erz abhacken")); }
	if (Nah == AutoTuer) return bZwei ? (bM ? FString(TEXT("Geladen: ")) + Kg(S.Fuhre[1][0] + S.Fuhre[1][1]) + TEXT(" von ") + Kg(S.AutoMax()) : FString()) : FString(bM ? TEXT("[{E}]  ins Auto einsteigen") : TEXT("[{E}]  ins Auto einsteigen"));
	const int32 A = bM; if (bZwei) return FString::Printf(TEXT("Ladung: %s Erz, %s Kohle"), *Kg(S.Fuhre[A][0]), *Kg(S.Fuhre[A][1])); return bM ? (Korb[0].M > 0 || Korb[1].M > 0 ? TEXT("[{E}]  Korb einladen") : TEXT("Dein Korb ist leer")) : (S.Fuhre[0][0].M > 0 || S.Fuhre[0][1].M > 0 ? TEXT("[{E}]  halten: Auto ausladen") : TEXT("Die Ladefläche ist leer"));
}
bool AKzSteuerung::MinePfeil(FVector& Wo, FString& T) const // Meter; wohin beim Rohstoffholen
{
	const bool bM = InMine(); if(BusAktiv()&&!bFahrt&&!AKzWelt::WagenDa(bM))return false; const FKzZahl Kv = Korb[0] + Korb[1]; if (bFahrt) { const bool bLeer = !(S.Fuhre[bM][0].M > 0 || S.Fuhre[bM][1].M > 0); if (bM) { const bool bZur = S.Fuhre[1][0] + S.Fuhre[1][1] >= S.AutoMax() * .5; Wo = AKzWelt::MineO() + (bZur ? FVector(19.5, Pos.Y < 0 ? -66 : 66, 2.5) : FVector(11.8, -4, 2.5)); T = bZur ? TEXT("Zur Baustelle") : TEXT("Hier parken"); } else if (bLeer) { const bool b = Pos.X > 150 && FMath::Abs(Pos.Y + 24.6) < 9; Wo = b || Pos.X > 170 ? FVector(212, -25, 2.5) : FVector(158, -24.6, 2.5); T = b ? TEXT("Zur Mine") : TEXT("Auf die Straße"); } else { Wo = FVector(122, 0, 2.5); T = TEXT("Auf der Baustelle parken"); } return true; } if (!bM) { const bool b = S.Fuhre[0][0].M > 0 || S.Fuhre[0][1].M > 0; Wo = AKzWelt::AutoOrt(false, b ? 1 : 2) + FVector(0, 0, 2.3); T = b ? TEXT("Auto ausladen") : TEXT("Ins Auto steigen"); return true; }
	const FKzZahl La = S.Fuhre[1][0] + S.Fuhre[1][1]; const bool bVoll = La >= S.AutoMax() * .93, bKorb = Kv >= S.KorbMax() * .93; if (bVoll || bKorb) { Wo = AKzWelt::AutoOrt(true, bVoll ? 2 : 1) + FVector(0, 0, 2.3); T = bVoll ? TEXT("Einsteigen") : TEXT("Korb einladen"); return true; }
	const bool bKohle = La.M > 0 && !(S.Fuhre[1][1] + Korb[1] >= La * .28); int32 B = -1; float Bd = 1e9f; for (int32 I = 0; I < S.Knollen.Num(); ++I) { const FKzKnolle& K = S.Knollen[I]; if (K.N <= 0) continue; const float D = FVector2D::Distance(FVector2D(K.X, K.Y), FVector2D(Pos - AKzWelt::MineO())) + (S.Frei(K) ? 0 : 12 + 9 * FMath::Max(0.f, FMath::Min(S.GartenZ(K.X, K.Y), (float)Pos.Z) - K.Z)) + .8f * FMath::Abs(FMath::Max(K.Z, S.GartenZ(K.X, K.Y) < Pos.Z ? S.GartenZ(K.X, K.Y) : K.Z) - (float)Pos.Z) + ((K.W == 1) != bKohle ? 9 : 0); if (D < Bd) { Bd = D; B = I; } } if (B < 0) return false;
	const FKzKnolle& K = S.Knollen[B]; { const float G = S.GartenZ(K.X, K.Y); Wo = AKzWelt::MineO() + FVector(K.X, K.Y, (G > Pos.Z + 2 ? FMath::Max(K.Z, (float)Pos.Z) : G) + 1.1); } T = S.Frei(K) ? (K.W ? TEXT("Kohle") : TEXT("Erz")) : K.W ? TEXT("Hier liegt Kohle, grab") : TEXT("Hier liegt Erz, grab"); return true;
}
// Der Testspieler holt Rohstoffe wie ein echter: fahren, graben, hacken, laden, ausladen
void AKzSteuerung::BotMine(float Dt)
{
	static float Fest = 0; static FVector Alt; if (AutoT >= 0) { Geh2 = FVector::ZeroVector; return; } const bool bM = InMine(); FVector Z; FString T; if (!MinePfeil(Z, T)) return; const FVector2D L(Pos - AKzWelt::MineO()); auto Nach = [&](const FVector& Q) { FVector2D D(Q - Pos); if (bM && (L.X < 8.7) != (Q.X - AKzWelt::MineO().X < 8.7)) D = FVector2D(L.X < 8.7 ? 9.6 : 7.8, -6) - L; Geh2 = FVector(D.GetSafeNormal(), 0); if (FVector::Dist2D(Alt, Pos) < .3f) { if ((Fest += Dt) > 3) { Pos = FVector(Q.X, Q.Y, Pos.Z + .5); Fest = 0; } } else { Alt = Pos; Fest = 0; } };
	const int32 W = !bM ? (S.Fuhre[0][0].M > 0 || S.Fuhre[0][1].M > 0 ? AutoHeck : AutoTuer) : S.Fuhre[1][0] + S.Fuhre[1][1] >= S.AutoMax() * .93 ? AutoTuer : Korb[0] + Korb[1] >= S.KorbMax() * .93 ? AutoHeck : Hacken;
	if (W != Hacken) { const FVector O_ = AKzWelt::AutoOrt(bM, W == AutoHeck ? 1 : 2); Geh2 = FVector::ZeroVector; if (Nah != W) { Nach(O_); return; } if (W == AutoTuer) Losfahren(); else if (Hand != AutoHeck) HandAn(AutoHeck); return; }
	Z.Z -= 1.1; if (FVector::Dist2D(Z, Pos) > 1.7) { HandAus(); Nach(Z); return; } Geh2 = FVector::ZeroVector; Blick = (Z - Pos - FVector(0, 0, 1.12)).Rotation(); if (Nah != Graben && Nah != Hacken) { HandAus(); Nach(Z); } else if (Hand != Nah) HandAn(Nah); /* nichts in Reichweite: in das tiefere Loch springen */
}

// Read-only geometry verification used by the real two-peer winch QA. Match all eight
// existing rig components, never report success from the replicated state alone.
int32 AKzWelt::FernWindenSichtbar() const
{
    int32 Count=0;
    for(int32 I=0;I+7<FernWindenModelle.Num();I+=8)
    {
        bool Any=false;for(int32 J=0;J<8;++J)if(const auto* C=FernWindenModelle[I+J].Get())Any|=C->IsVisible();
        Count+=Any?1:0;
    }
    return Count;
}
bool AKzWelt::FernWindenGeometrieOK(int32 Id) const
{
    const int32 Index=FernWinden.IndexOfByPredicate([&](const FKzFernWinde& Pose){return Pose.Id==Id;});
    if(Index<0||Index*8+7>=FernWindenModelle.Num())return false;
    const auto& Pose=FernWinden[Index];const int32 Start=Index*8;
    const FVector Pivot=Pose.Basis+FVector(0,0,2.67),Spitze(Pose.Kopf.X,Pose.Kopf.Y,2.67),Dir=(Spitze-Pivot).GetSafeNormal2D();
    const FRotator Yaw(0,Dir.Rotation().Yaw,0);const FVector Trommel=Pose.Basis+Yaw.RotateVector(FVector(-.10,0,.78));
    auto Check=[&](int32 J,const FVector& P,const FQuat& Q,const FVector& Scale)
    {
        const auto* C=FernWindenModelle[Start+J].Get();if(!C||!C->IsVisible()||!C->GetStaticMesh())return false;
        return FVector::Dist(C->GetComponentLocation(),P*100)<1.5&&C->GetComponentQuat().Equals(Q,.025f)&&C->GetComponentScale().Equals(Scale,.025f);
    };
    auto Cable=[&](int32 J,const FVector& A,const FVector& B){const FVector V=B-A;return Check(J,A,V.IsNearlyZero()?FQuat::Identity:FRotationMatrix::MakeFromZ(V).ToQuat(),FVector(1,1,FMath::Max(.01,V.Size())));};
    return Check(0,Pose.Basis,Yaw.Quaternion(),FVector(1))&&Check(1,Trommel,Yaw.Quaternion()*FQuat(FVector(0,1,0),FMath::DegreesToRadians(Pose.Winkel)),FVector(1))&&
        Check(2,Pivot,Yaw.Quaternion(),FVector(FMath::Max(.15,FVector::Dist2D(Pivot,Spitze)),1,1))&&Check(3,Spitze,Yaw.Quaternion(),FVector(1))&&Cable(4,Pose.Haken,Pose.Kopf)&&
        Check(5,Pose.Haken,Yaw.Quaternion(),FVector(1))&&Cable(6,Trommel+FVector(0,0,.18),Pivot+FVector(0,0,.075))&&Cable(7,Pivot+FVector(0,0,.075),Spitze+FVector(0,0,.075));
}