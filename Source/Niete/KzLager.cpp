// Fuellt die Welt: Material und Wagen auf der Baustelle, Gaerten im Vorort, Tauben, Leute mit Aufgaben. Alles in Metern
#include "KzWelt.h"
#include "KzParis.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
static float Zf(int32 I) { return FMath::Frac(FMath::Sin(I * 78.233f) * 43758.547f); }
TArray<AKzWelt::FHind> AKzWelt::Hinder;
void AKzWelt::LagerBau()
{
	struct FO { const TCHAR* N; float X, Y, D; }; Hinder.Reset(); LagerZ.Reset();
	static const FO Bau[] = {
		// Suedstreifen neben dem Baufeld
		{ TEXT("LMast"), 73, 47.5f, -90 }, { TEXT("LWagen"), 80, 52, 180 }, { TEXT("LPause"), 80.5f, 47.4f, 8 }, { TEXT("LWagen"), 88.5f, 53, 176 }, { TEXT("LPlan"), 95, 49.5f, -90 }, { TEXT("LKarre"), 98.5f, 47.6f, 30 }, { TEXT("LTraeger"), 104, 51.5f, 0 }, { TEXT("LMast"), 108.5f, 47.5f, -90 }, { TEXT("LBleche"), 111, 51, 4 }, { TEXT("LKisten"), 117, 51.5f, 15 }, { TEXT("LZiegel"), 98, 52.5f, 10 }, { TEXT("LSand"), 117, 56.5f, 0 }, { TEXT("LTraeger"), 104, 56, 3 }, { TEXT("LTrommel"), 111, 55.5f, 40 },
		// Nordstreifen, der Aufzug bei x 70 bleibt frei
		{ TEXT("LMast"), 82, -47.5f, 90 }, { TEXT("LRohre"), 85, -51.5f, 0 }, { TEXT("LSaecke"), 90.5f, -50, 5 }, { TEXT("LTrommel"), 94, -50.5f, 0 }, { TEXT("LTrommel"), 96.5f, -51.5f, 70 }, { TEXT("LGeruest"), 102, -52, 180 }, { TEXT("LFass"), 108, -50, 0 }, { TEXT("LMast"), 112, -47.5f, 90 }, { TEXT("LWagen"), 116, -53.5f, 2 }, { TEXT("LKarre"), 105, -47.8f, 160 }, { TEXT("LTraeger"), 88, -56.5f, 0 }, { TEXT("LSaecke"), 90.6f, -47.8f, 88 }, { TEXT("LKisten"), 96, -56, 0 },
		// zwischen den Turmfuessen
		{ TEXT("LTraeger"), -12, 20, 0 }, { TEXT("LTraeger"), -12, 23, 2 }, { TEXT("LBleche"), -3, 21, 90 }, { TEXT("LRohre"), 6, 22, 0 }, { TEXT("LGeruest"), 17, 25, 0 }, { TEXT("LFass"), 13, 19, 20 }, { TEXT("LMast"), -24, 16, 0 }, { TEXT("LMast"), 24, -16, 180 }, { TEXT("LSaecke"), -20, 19, 0 }, { TEXT("LKisten"), 22, 20, 40 },
		{ TEXT("LSand"), -14, -22, 0 }, { TEXT("LZiegel"), -9.5f, -20, 5 }, { TEXT("LZiegel"), -7.8f, -20.2f, -4 }, { TEXT("LKarre"), -11, -18, 200 }, { TEXT("LTrommel"), -2, -21, 20 }, { TEXT("LTraeger"), 7, -22, 0 }, { TEXT("LBleche"), 15, -21, 0 }, { TEXT("LFass"), 20, -22, 60 }, { TEXT("LRohre"), 6.5f, -26, 0 }, { TEXT("LGeruest"), -21, -26, 180 },
		{ TEXT("LWagen"), -47, 15, 180 }, { TEXT("LPause"), -47, 10.5f, 0 }, { TEXT("LWagen"), -47, -15, 0 }, { TEXT("LKisten"), -40, -13, 25 }, { TEXT("LMast"), -38, 9, 0 }, { TEXT("LPlan"), -38, -9, 0 }, { TEXT("LTraeger"), -47, -21, 0 }, { TEXT("LFass"), -40, 15, 0 },
		// lose auf dem Baufeld, bis dort gebaut wird
		{ TEXT("LTraeger"), 80, 24, 90 }, { TEXT("LBleche"), 86, 27, 0 }, { TEXT("LFass"), 92, 23, 30 }, { TEXT("LKisten"), 98, 28, 10 }, { TEXT("LSaecke"), 104, 34, 0 }, { TEXT("LTrommel"), 91, 34, 60 }, { TEXT("LZiegel"), 80, 34, 0 }, { TEXT("LSand"), 99, 38, 0 }, { TEXT("LKarre"), 95.6f, 36, 70 }, { TEXT("LGeruest"), 74, 38, 90 },
		{ TEXT("LRohre"), 82, -24, 0 }, { TEXT("LKisten"), 90, -26, 40 }, { TEXT("LSand"), 97, -24, 0 }, { TEXT("LKarre"), 100.5f, -23, 200 }, { TEXT("LTraeger"), 94, -35, 0 }, { TEXT("LFass"), 86, -34, 0 }, { TEXT("LBleche"), 103, -32, 90 }, { TEXT("LSaecke"), 78, -33, 45 }, { TEXT("LZiegel"), 105, -38, 0 }, { TEXT("LTrommel"), 81, -39, 10 } };
	static const FO Vor[] = {
		{ TEXT("LBeet"), 1.5f, 15.5f, 0 }, { TEXT("LBeet"), 1.5f, 18.3f, 0 }, { TEXT("LSchaukel"), -14, 22, 0 }, { TEXT("LGartentisch"), -5, 22.5f, 30 }, { TEXT("LVogel"), 6, 14.5f, 0 }, { TEXT("LHund"), 3.5f, -15.5f, 0 }, { TEXT("LBeet"), -13, -23, 90 }, { TEXT("LGartentisch"), 0, -26, 0 }, { TEXT("LVogel"), -2, -14, 40 }, { TEXT("LBeet"), 3, -35, 0 }, { TEXT("LSchaukel"), 0, 38, 20 }, { TEXT("LGartentisch"), -7, 53, 0 }, { TEXT("LBeet"), 2, 46, 0 }, { TEXT("LHund"), 3, -52, 0 },
		{ TEXT("LTonne"), 9.35f, 16, 0 }, { TEXT("LTonne"), 9.35f, -13.5f, 0 }, { TEXT("LTonne"), 9.35f, 46, 0 }, { TEXT("LTonne"), 9.35f, -44, 0 }, { TEXT("LTonne"), 26.3f, -9, 180 }, { TEXT("LTonne"), 26.3f, 29, 180 }, { TEXT("LTonne"), 26.3f, -51, 180 }, { TEXT("LRad"), 9.1f, 9, 90 }, { TEXT("LRad"), 9.1f, -20, 90 }, { TEXT("LRad"), 26.5f, 12, 90 },
		{ TEXT("LBeet"), 31, 9, 90 }, { TEXT("LBeet"), 31, -7, 90 }, { TEXT("LGartentisch"), 31, 26, 0 }, { TEXT("LHund"), 30.5f, 20.5f, 180 }, { TEXT("LSchaukel"), 31, -21, 0 }, { TEXT("LGartentisch"), 31.5f, -36, 0 }, { TEXT("LBeet"), 31, 48, 90 }, { TEXT("LVogel"), 29, 2, 180 }, { TEXT("LBeet"), 31, -47, 90 },
		{ TEXT("LStrom"), 26, -108, 0 }, { TEXT("LStrom"), 26, -84, 0 }, { TEXT("LStrom"), 26, -60, 0 }, { TEXT("LStrom"), 26, -36, 0 }, { TEXT("LStrom"), 26, -12, 0 }, { TEXT("LStrom"), 26, 12, 0 }, { TEXT("LStrom"), 26, 36, 0 }, { TEXT("LStrom"), 26, 60, 0 }, { TEXT("LStrom"), 26, 84, 0 } };
	TArray<FVector> Fest; for (const FKzParis::FDing& D : FKzParis::Get().Dinge) if (D.Ort.X > -90 && D.Ort.X < 150 && FMath::Abs(D.Ort.Y) < 90) { const FString& N = FKzParis::Netze()[D.Netz]; if (N.StartsWith(TEXT("SM_P_Baum")) || N == TEXT("SM_P_Laterne") || N == TEXT("SM_P_Bank")) Fest.Add(D.Ort); }
	auto Reihe = [&](const FO* L, int32 Zahl, bool bM)
	{
		TMap<FString, int32> Nr; for (int32 I = 0; I < Zahl; ++I)
		{
			const FO& O = L[I]; const FString N = FString(TEXT("SM_G_")) + O.N; UStaticMesh* Ne = Netz(N); if (!Ne) { UE_LOG(LogTemp, Error, TEXT("KZFEHLER Modell fehlt %s"), *N); continue; } const FBox B = Ne->GetBoundingBox(); FHind H; H.O = FVector2D(O.X, O.Y); H.G = O.D; H.Mi = FVector2D(B.GetCenter()) / 100; H.H = FVector2D(B.GetExtent()) / 100;
			if (FCString::Strcmp(O.N, TEXT("LStrom")) == 0) { H.Mi = FVector2D::ZeroVector; H.H = FVector2D(.12, .12); } if (FCString::Strcmp(O.N, TEXT("LMast")) == 0) { H.Mi = FVector2D::ZeroVector; H.H = FVector2D(.45, .45); }
			if (!bM) { const FVector2D Mi = H.O + FVector2D(FRotator(0, H.G, 0).RotateVector(FVector(H.Mi, 0))); bool bWeg = false; for (const FVector& F : Fest) if (FVector2D::Distance(FVector2D(F), Mi) < H.H.Size() + 1) bWeg = true; if (bWeg) { UE_LOG(LogTemp, Display, TEXT("KZLAGER %s bei %.0f %.0f steht einem Baum im Weg"), O.N, O.X, O.Y); continue; } } else H.O += FVector2D(MineO());
			int32& K = Nr.FindOrAdd(N, -1); if (K < 0) { auto* C = Schar(N); if (bM) C->AttachToComponent(MineW, FAttachmentTransformRules::KeepRelativeTransform); C->SetRelativeScale3D(FVector(bM ? 1 : 1 / W)); K = LagerK.Add(C); }
			const FTransform T(FRotator(0, O.D, 0), FVector(O.X, O.Y, bM ? (O.X > 23 && O.X < 27 ? .02f : .0f) : .02f) * 100); H.K = K; H.I = LagerK[K]->AddInstance(T); Setz(LagerK[K], H.I, FLinearColor(.9f + .2f * Zf(I), .9f + .2f * Zf(I), .9f + .2f * Zf(I)));
			if (!bM) for (int32 C = 0; C < Kz::BX * Kz::BY; ++C) { const FVector2D V = FVector2D(FRotator(0, H.G, 0).UnrotateVector(FVector(Kz::ZellOrt(C) - H.O, 0))) - H.Mi; if (FMath::Abs(V.X) < H.H.X + 1 && FMath::Abs(V.Y) < H.H.Y + 1) H.Zellen.Add(C); } H.bMine = bM; Hinder.Add(H);
		}
	};
	Reihe(Bau, UE_ARRAY_COUNT(Bau), false); Reihe(Vor, UE_ARRAY_COUNT(Vor), true);
	{ // Bauzaun an den langen Seiten, zwischendurch offen
		auto* C = Schar(TEXT("SM_G_LZaun")); C->SetRelativeScale3D(FVector(1 / W)); for (int32 S = -1; S < 2; S += 2) for (float X = 74; X < 122; X += 3.05f) { const FVector2D P(X, S * 60.5f); bool bWeg = false; for (const FVector& F : Fest) bWeg |= FVector2D::Distance(FVector2D(F), P) < 2; if (bWeg || (X > 95 && X < 99)) continue; C->AddInstance(FTransform(FRotator(0, 90, 0), FVector(P, .02) * 100)); FHind H; H.O = P; H.G = 90; H.H = FVector2D(.12, 1.5); Hinder.Add(H); } for (int32 I = 0; I < C->GetInstanceCount(); ++I) Setz(C, I, FLinearColor::White);
	}
	Tauben = Schar(TEXT("SM_G_STaube")); Tauben->SetRelativeScale3D(FVector(1 / W)); Tauben->SetBoundsScale(100); Tauben->SetCullDistances(9000, 11000); TArray<FTransform> T; T.Init(FTransform(FQuat::Identity, FVector(0, 0, -900000)), 60); Tauben->AddInstances(T, false); for (int32 I = 0; I < 60; ++I) { const float H = .7f + .6f * Zf(I + 5); Setz(Tauben, I, FLinearColor(H, H, H)); } LagerNr = MAX_uint32;
}
// Was auf dem Baufeld lose herumliegt, macht Maschinen und Baendern Platz
void AKzWelt::Lager(const FKzStand& S, float Dt)
{
	if (LagerNr != S.NetzNr)
	{
		LagerNr = S.NetzNr; for (FHind& H : Hinder) { if (!H.Zellen.Num()) continue; bool b = false; for (int32 C : H.Zellen) if (S.Band[C] || S.Dampf.Contains(C) || S.MaschineBei(C) > 0 || Kz::Gesperrt(C % Kz::BX, C / Kz::BX)) { b = true; break; } if (b == H.bWeg) continue; H.bWeg = b; FTransform T; LagerK[H.K]->GetInstanceTransform(H.I, T); T.SetScale3D(FVector(b ? .0001f : 1.f)); LagerK[H.K]->UpdateInstanceTransform(H.I, T, false, true, true); }
	}
	const bool bMi = bMine; Tauben->SetVisibility(!bMi && bLauf); if (!bLauf) return; const FVector2D Ich = FVector2D(Fuesse) / 100;
	if (!bMi) // Tauben picken und fliegen auf, wenn jemand kommt
	{
		static const FVector2D Ort[5] = { { 62, 10 }, { 100, 9 }, { 20, 10 }, { -32, -4 }, { 131, 12 } }; TArray<FTransform> T; for (int32 I = 0; I < 60; ++I)
		{
			const int32 G = I / 12; const float D = (float)FVector2D::Distance(Ich, Ort[G]); if (I % 12 == 0) { if (D < 7 && TaubT[G] > 24) TaubT[G] = 0; TaubT[G] += Dt; } const float A = Zf(I * 3) * 6.28f, R = .6f + 3.2f * Zf(I * 7 + 1); const float Gz = FMath::Floor((Uhr + Zf(I) * 5) / 5), Gf = FMath::Frac((Uhr + Zf(I) * 5) / 5); auto Pl = [&](float N) { return Ort[G] + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R + FVector2D(Zf(I * 11 + (int32)N) - .5, Zf(I * 13 + (int32)N) - .5) * 1.1; };
			const FVector2D P0 = Pl(Gz), P1 = Pl(Gz + 1); const float Ge = Glatt3(FMath::Clamp((Gf - .7f) / .3f, 0.f, 1.f)); FVector P(FMath::Lerp(P0, P1, (double)Ge), .02); const float Yaw = (float)FMath::RadiansToDegrees(FMath::Atan2(P1.Y - P0.Y, P1.X - P0.X)); float Pick = Gf < .7f ? FMath::Max(0.f, FMath::Sin(Uhr * 5 + I)) * 32 : 0, Yw = Yaw, Rol = 0;
			if (TaubT[G] < 24) { const float t = FMath::Max(0.f, TaubT[G] - Zf(I * 5) * .5f), Zu = FMath::Clamp((24 - TaubT[G]) / 4, 0.f, 1.f), W0 = FMath::DegreesToRadians(200 + 90 * Zf(I) + G * 40), Hin = FMath::Min(t * 7, 60.f) * Zu, Ho = FMath::Min(t * 3.4f, 24.f) * Glatt3(Zu); P += FVector(FMath::Cos(W0) * Hin, FMath::Sin(W0) * Hin, Ho); if (t > 0) { Pick = 0; Yw = FMath::RadiansToDegrees(W0) + (Zu < 1 ? 180 : 0); Rol = 28 * FMath::Sin(Uhr * 34 + I); } }
			T.Add(FTransform(FRotator(-Pick, Yw, Rol), P * 100, FVector(1.25f)));
		}
		Tauben->BatchUpdateInstancesTransforms(0, T, false, true, true);
	}
	auto Leut = [&](const FVector& P, float D, float An, int32 Zg, int32 I, float Te = 0, float Ga = 0) { FArbeiter A; A.P = P; A.Dreh = D; A.An = An; A.Zeug = Zg; A.Tempo = Te; A.Gang = Ga; A.Ph = Uhr * (.6f + .14f * Zf(I)) + Zf(I * 9); A.F = Tuch(I); Arbeiter.Add(A); };
	auto Weg = [&](const FVector2D& A, const FVector2D& B, float V, float Ph, int32 Zg, int32 I) { const float L = (float)FVector2D::Distance(A, B), Pau = 3, U = FMath::Fmod(Uhr + Ph * 40, 2 * (L / V + Pau)), H = L / V + Pau; const bool bR = U > H; const float u = bR ? U - H : U, s = FMath::Clamp(u * V, 0.f, L); const FVector2D P = FMath::Lerp(bR ? B : A, bR ? A : B, (double)(s / L)), D = bR ? A - B : B - A; Leut(FVector(P, .02), (float)FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), 0, Zg, I, s > 0 && s < L ? V : 0, s * 1.5f); }; // hin und her, am Ende kurz stehen bleiben
	if (!bMi)
	{
		struct FPl { float X, Y, Z, W; }; static const FPl An[] = { { 104, 49.2f, 90, 0 }, { 111.2f, 48.9f, 90, 3 }, { 98.2f, 50.9f, 90, 0 }, { 85, -49, -90, 3 }, { 108.4f, -47.9f, -90, 0 }, { -12, 18, 90, 0 }, { -3, 18.6f, 90, 1 }, { 7, -20, -90, 0 }, { 15.5f, -18.9f, -90, 3 }, { -14, -19.6f, -90, 7 }, { 117, 54, 90, 7 }, { -40, 13, 90, 0 } }; int32 I = 0; for (const FPl& A : An) { Leut(FVector(A.X, A.Y, .02), A.Z, 1, (int32)A.W, 40 + I); ++I; }
		Weg({ 74, 45.6 }, { 120, 45.6 }, 1.5f, .1f, 0, 60); Weg({ 122, 45.9 }, { 90, 46.1 }, 1.3f, .6f, -1, 61); Weg({ 78, -45.6 }, { 119, -45.6 }, 1.4f, .3f, 3, 62); Weg({ -28, 14 }, { 30, 14 }, 1.4f, .5f, 0, 63); Weg({ 28, -14 }, { -30, -14.5 }, 1.5f, .8f, 7, 64); Weg({ -36, 4 }, { -36, -7 }, 1.2f, .2f, -1, 65); Weg({ 34, -12 }, { 34, 12 }, 1.3f, .7f, 1, 66);
		for (int32 K = 0; K < 3; ++K) Leut(FVector(80.5f + (K - 1) * 1.3f, 46.3f, .02), 90 + (K - 1) * 20, 0, -1, 70 + K);
	}
	else { const FVector2D M(MineO()); Weg(M + FVector2D(14.9, -62), M + FVector2D(14.9, 60), 1.4f, .2f, -1, 80); Weg(M + FVector2D(14.5, 55), M + FVector2D(14.5, -40), 1.2f, .7f, -1, 81); Weg(M + FVector2D(24.7, -58), M + FVector2D(24.7, 62), 1.3f, .5f, -1, 82); Weg(M + FVector2D(24.9, 40), M + FVector2D(24.9, -66), 1.5f, .1f, -1, 83); Leut(MineO() + FVector(-.4, 17, 0), -20, 1, 7, 84); Leut(MineO() + FVector(29.4, 9, 0), 0, 1, 7, 85); Leut(MineO() + FVector(3, -29, 0), 120, 0, -1, 86); }
}
bool AKzWelt::LagerSchieb(FVector2D& P, float R) // haelt Spieler und Ente aus allem heraus, was hier steht
{
	bool b = false; for (const FHind& H : Hinder) { if (H.bWeg || FMath::Abs(P.X - H.O.X) > 8 || FMath::Abs(P.Y - H.O.Y) > 8) continue; const FRotator D(0, H.G, 0); FVector2D L = FVector2D(D.UnrotateVector(FVector(P - H.O, 0))) - H.Mi; const double A = H.H.X + R - FMath::Abs(L.X), C = H.H.Y + R - FMath::Abs(L.Y); if (A <= 0 || C <= 0) continue; if (A < C) L.X += L.X < 0 ? -A : A; else L.Y += L.Y < 0 ? -C : C; P = H.O + FVector2D(D.RotateVector(FVector(L + H.Mi, 0))); b = true; } return b;
}
