// Eroeffnungsfeier mit rotem Band, Gaesten und Feuerwerk, dazu das Luftschiff, die Dampfmaschinen und die besonderen Tage der spaeteren Tuerme
#include "KzWelt.h"
#include "KzTurm.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
static constexpr float Fz = 100 / AKzWelt::W; // Meter in Szene
static float Zufall(int32 I) { return FMath::Frac(FMath::Sin(I * 12.9898f + 4.1f) * 43758.547f); }
static float Sanft(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3 - 2 * X); }
enum { FPfosten, FBand, FSchiff, FKiste, FSchirm };
void AKzWelt::FestBau()
{
	for (const TCHAR* N : { TEXT("SM_G_Feier"), TEXT("SM_G_FeierBand"), TEXT("SM_G_Luftschiff"), TEXT("SM_G_Kiste"), TEXT("SM_G_Schirm") })
	{
		auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Netz(N)); ArtOberflaechen(C); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->RegisterComponent(); C->SetRelativeScale3D(FVector(1 / W)); C->SetVisibility(false); FestK.Add(C);
	}
	for (int32 I = 0; I < 2; ++I) FestK[I]->SetRelativeLocation(FeierOrt() * Fz);
	Gaeste = Schar(TEXT("SM_F_Gast")); Gaeste->SetRelativeScale3D(FVector(1 / W)); Gaeste->SetBoundsScale(20); for (const TCHAR* N : { TEXT("SM_G_Dampf"), TEXT("SM_G_DampfRad") }) { auto* C = Schar(N); C->SetRelativeScale3D(FVector(1 / W)); C->SetBoundsScale(20); DampfK.Add(C); }
}
void AKzWelt::Fest(const FKzStand& S, float Dt)
{
	if (FestK.Num() < 5) return; const bool bDa = !bMine && Ueb < 0 && S.Steht() && bLauf;
	// ---- Gaeste kommen, das Band ist gespannt, danach Feuerwerk
	if (!bDa) { FeierT = GastT = -1; Raketen.Reset(); if (Gaeste->GetInstanceCount()) { Gaeste->ClearInstances(); Gaeste->MarkRenderStateDirty(); } }
	else { FeierT = FMath::Max(0.f, FeierT) + Dt; GastT = S.bSchnitt ? FMath::Max(0.f, GastT) + Dt : -1; }
	FestK[FPfosten]->SetVisibility(bDa); FestK[FBand]->SetVisibility(bDa && !S.bSchnitt);
	if (bDa)
	{
		if (S.bSchnitt && GastT <= Dt * 1.5f) for (int32 I = 0; I < 46 && Teile.Num() < 225; ++I) { FTeil T; T.P = (FeierOrt() + FVector(0, -4 + 8 * I / 45.f, 1.3)) * Fz; T.V = FMath::VRand() * 30 + FVector(0, 0, 25); T.Sk = .12f; T.Dauer = FMath::FRandRange(.8f, 1.6f); T.Gr = .014f; T.F = FLinearColor(.75f, .03f, .03f, 0); T.Dr = FMath::VRand() * 300; Teile.Add(T); }
		static constexpr int32 Zahl = 44; TArray<FTransform> G; const float Jubel = S.bSchnitt ? 1.f : 0.f;
		for (int32 I = 0; I < Zahl; ++I)
		{
			const int32 R = I / 2 % 3, Q = I / 6; const float Se = I & 1 ? 1.f : -1.f, An = Sanft((FeierT - 1.2f * Zufall(I)) / 7); const FVector Z(45.5 + Q * 2 + Zufall(I + 9) * .7, Se * (5.6 + R * 1.25 + Zufall(I + 40) * .4), .05), A(Z.X - 8 + 14 * Zufall(I + 70), Se * (34 + 8 * Zufall(I + 3)), .05); FVector P = FMath::Lerp(A, Z, (double)An);
			const float Geht = An > .001f && An < .999f ? 1.f : 0.f; P.Z += Geht * FMath::Abs(FMath::Sin(Uhr * 8 + I)) * .06 + Jubel * FMath::Abs(FMath::Sin(Uhr * (5 + 2 * Zufall(I)) + I)) * .32; const float D = Geht > 0 ? (Se > 0 ? -90.f : 90.f) : FMath::RadiansToDegrees(FMath::Atan2(-P.Y, 50 - P.X)); G.Add(FTransform(FRotator(0, D, Jubel * 6 * FMath::Sin(Uhr * 9 + I)), P * 100, FVector(1.2f + .25f * Zufall(I + 21))));
		}
		if (Gaeste->GetInstanceCount() != Zahl) { Gaeste->ClearInstances(); Gaeste->AddInstances(G, false); for (int32 I = 0; I < Zahl; ++I) Setz(Gaeste, I, FMath::Lerp(FLinearColor(.16f, .13f, .11f), Farbe(I), .28f)); Gaeste->MarkRenderStateDirty(); } else Gaeste->BatchUpdateInstancesTransforms(0, G, false, false, true);
		if (S.bSchnitt && Dt > 0 && GastT < 40)
		{
			if ((RakT -= Dt) <= 0 && Raketen.Num() < 5) { RakT = FMath::FRandRange(.35f, .9f); const float A = FMath::FRand() * 2 * PI; const FVector P(-10 + FMath::Cos(A) * FMath::FRandRange(20.f, 60.f), FMath::Sin(A) * 75, 0); Raketen.Add(FVector4(P, FMath::FRandRange(48.f, 120.f))); if (BeimFest) BeimFest(0, P); }
			if (FMath::FRand() < Dt * 26 && Teile.Num() < 200) { const float H = FMath::FRand(), Br = 62 * FMath::Pow(1 - H, 2.f) + 2, X = FMath::RandBool() ? 1.f : -1.f, Y = FMath::RandBool() ? 1.f : -1.f; FTeil T; T.P = FVector(X * Br * FMath::FRandRange(.7f, 1.f), Y * Br, H * 320) * Fz; T.V = FVector::ZeroVector; T.Sk = 0; T.Dauer = .35f; T.Gr = .028f; T.F = FLinearColor(1, .9f, .6f, 5); T.Dr = FMath::VRand() * 90; Teile.Add(T); } // der Turm glitzert
		}
		for (int32 I = Raketen.Num() - 1; I >= 0; --I)
		{
			FVector4& R = Raketen[I]; R.Z += 62 * Dt; const FVector P(R.X, R.Y, R.Z); if (R.Z < R.W) { if (Dt > 0 && Teile.Num() < 215) { FTeil T; T.P = P * Fz; T.V = FMath::VRand() * 8; T.Sk = .02f; T.Dauer = .5f; T.Gr = .03f; T.F = FLinearColor(1, .7f, .25f, 3); T.Dr = FVector::ZeroVector; Teile.Add(T); } continue; }
			const FLinearColor F = Farbe(FMath::RandRange(0, 9)), F2 = Farbe(FMath::RandRange(0, 9)); for (int32 J = 0; J < 52 && Teile.Num() < 230; ++J) { FTeil T; T.P = P * Fz; T.V = FMath::VRand() * FMath::FRandRange(150.f, 230.f); T.Sk = .035f; T.Dauer = FMath::FRandRange(1.1f, 1.9f); T.Gr = FMath::FRandRange(.05f, .085f); T.F = J % 3 ? F : F2; T.F.A = 4; T.Dr = FMath::VRand() * 200; Teile.Add(T); } if (BeimFest) BeimFest(1, P); Raketen.RemoveAt(I);
		}
	}
	// ---- Luftschiff und Kiste
	if (S.NeuDa(3) && GoldT >= 0 && GoldP.Z < 500 && (SchiffP != GoldP || !bSchiff)) { bSchiff = true; SchiffP = GoldP; SchiffT = 0; SchiffG = 90 + 40 * (Zufall((int32)GoldP.X) - .5f); } if (GoldT < 0) bSchiff = false;
	if (SchiffT >= 0) { SchiffT += Dt; if (SchiffT > 30 && !bSchiff) SchiffT = -1; } const bool bS = SchiffT >= 0 && !bMine; FestK[FSchiff]->SetVisibility(bS && SchiffT < 30); const bool bK = bS && bSchiff && SchiffT > 5.6f; FestK[FKiste]->SetVisibility(bK); FestK[FSchirm]->SetVisibility(bK && SchiffT < 11.9f);
	if (bS)
	{
		const FVector P = SchiffP / 100; const FRotator D(0, SchiffG, 0); FestK[FSchiff]->SetRelativeLocationAndRotation((FVector(P.X, P.Y, 46 + .8 * FMath::Sin(Uhr * .7f)) + D.Vector() * (SchiffT - 5.6) * 13) * Fz, FRotator(1.5f * FMath::Sin(Uhr * .5f), SchiffG, 0));
		if (bK) { const float U = FMath::Clamp((SchiffT - 5.6f) / 5.9f, 0.f, 1.f), Pe = (1 - U) * 6 * FMath::Sin(Uhr * 1.7f); const FVector K(P.X, P.Y, .05 + 39 * FMath::Pow(1 - U, 1.15f)); for (int32 I : { FKiste, FSchirm }) { FestK[I]->SetRelativeLocationAndRotation(K * Fz, FRotator(Pe, 30, Pe * .6f)); } FestK[FSchirm]->SetRelativeScale3D(FVector(FMath::Clamp((SchiffT - 5.6f) * 1.6f, .1f, 1.f)) * FVector(1, 1, 1) / W); if (U >= 1 && Dt > 0 && FMath::FRand() < Dt * 9) { FTeil T; T.P = (K + FVector(FMath::FRandRange(-.6f, .6f), FMath::FRandRange(-.6f, .6f), 1.2)) * Fz; T.V = FVector(0, 0, 26); T.Sk = 0; T.Dauer = .8f; T.Gr = .009f; T.F = FLinearColor(1, .75f, .2f, 3); T.Dr = FMath::VRand() * 200; Teile.Add(T); } }
	}
	// ---- Dampfmaschinen
	TArray<FTransform> M, R; if (!bMine) for (int32 C : S.Dampf) { const FTransform T(FVector(Kz::ZellOrt(C), .02) * 100); M.Add(T); R.Add(FTransform(FRotator(-Uhr * 240, 0, 0), FVector(62, 66, 80)) * T); if (Dt > 0 && FMath::FRand() < Dt * 7 && Teile.Num() < 200) { FTeil Q; Q.P = FVector(Kz::ZellOrt(C) + FVector2D(-.3, -.1), 2.75) * Fz; Q.V = FVector(FMath::FRandRange(-4.f, 8.f), FMath::FRandRange(-4.f, 4.f), FMath::FRandRange(16.f, 26.f)); Q.Sk = 0; Q.Dauer = 1.5f; Q.Gr = FMath::FRandRange(.016f, .03f); const float H = FMath::FRandRange(.6f, .9f); Q.F = FLinearColor(H, H, H, .1f); Q.Dr = FMath::VRand() * 60; Teile.Add(Q); } }
	for (int32 I = 0; I < 2; ++I) { auto* C = DampfK[I].Get(); const auto& T = I ? R : M; if (C->GetInstanceCount() != T.Num()) { C->ClearInstances(); if (T.Num()) C->AddInstances(T, false); for (int32 J = 0; J < T.Num(); ++J) Setz(C, J, FLinearColor(1, 1, 1)); C->MarkRenderStateDirty(); } else if (T.Num()) C->BatchUpdateInstancesTransforms(0, T, false, false, true); }
}
void AKzWelt::Stimme(const FKzStand& S, float Dt, FLinearColor& Ho, FLinearColor& Ob, float& Nebel, float& Sterne) // Licht und Himmel der besonderen Tage
{
	struct FTag { const TCHAR* Ho, * Ob; float K, So; const TCHAR* Sf; float Li, Ne, St; }; static const FTag Tg[Kz::StimmZahl] = { { TEXT("FF9450"), TEXT("5B4A92"), .8f, 3.4f, TEXT("FFB06A"), .9f, 1.3f, 0 }, { TEXT("DCE1E3"), TEXT("B4C1CB"), .85f, 2.3f, TEXT("E8F0F6"), 1.1f, 5, 0 }, { TEXT("22345E"), TEXT("070D24"), .92f, 1.9f, TEXT("A4BEFF"), 1.7f, 1, .8f }, { TEXT("FFC2C0"), TEXT("7D9FDC"), .75f, 3.5f, TEXT("FFD2BE"), 1, 1.6f, 0 }, { TEXT("F8D692"), TEXT("3F7DB6"), .7f, 4.4f, TEXT("FFDD9C"), 1, 1, 0 } };
	const int32 I = bLauf ? S.Stimmung() : -1; const float Alt_ = StimmG; if (I != StimmI) { StimmG = FMath::Max(0.f, StimmG - Dt * .5f); if (StimmG <= 0 || StimmI < 0) StimmI = I; } else StimmG = FMath::Min(1.f, StimmG + (Dt > 0 ? Dt * .4f : 0)); float So = 4.65f, Li = 1.05f; FLinearColor Sf(FColor(255, 241, 218));
	if (StimmI >= 0) { const FTag& T = Tg[StimmI]; const float G = Sanft(StimmG); Ho = FMath::Lerp(Ho, FLinearColor(FColor::FromHex(T.Ho)), T.K * G); Ob = FMath::Lerp(Ob, FLinearColor(FColor::FromHex(T.Ob)), T.K * G); So = FMath::Lerp(So, T.So, G); Li = FMath::Lerp(1.05f, T.Li * 1.2f, G); Sf = FMath::Lerp(Sf, FLinearColor(FColor::FromHex(T.Sf)), G); Nebel = FMath::Lerp(1.f, T.Ne, G); Sterne = T.St * G; }
	if (Alt_ != StimmG || FMath::Abs(So - SonneS) > .001f) { SonneS = So; if (Dunkel <= 0) Sonne->SetIntensity(So); Sonne->SetLightColor(Sf); Licht->SetIntensity(Li); }
}
