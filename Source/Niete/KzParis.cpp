// Liest die echte Karte (Content/Karte/paris.bin, gebaut aus OpenStreetMap-Daten, ODbL) und stellt Baeume, Laternen und Wahrzeichen auf
#include "KzParis.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
enum { Fern, Baum0, Baum1, Laterne, Bank, Bruecke, Chaillot, Militaer, Invalides, Triumph, Sacre, Montparnasse, Baum2, Baum3, Baum4, Baum5, Gras, Busch, Blume, Ente, Stein, Grund, Laub0 };
const TArray<FString>& FKzParis::Netze()
{
	static const TArray<FString> N = { TEXT("SM_P_Fern"), TEXT("SM_P_Baum0"), TEXT("SM_P_Baum1"), TEXT("SM_P_Laterne"), TEXT("SM_P_Bank"), TEXT("SM_P_Bruecke"), TEXT("SM_P_Chaillot"), TEXT("SM_P_Militaer"), TEXT("SM_P_Invalides"), TEXT("SM_P_Triumph"), TEXT("SM_P_Sacre"), TEXT("SM_P_Montparnasse"), TEXT("SM_P_Baum2"), TEXT("SM_P_Baum3"), TEXT("SM_P_Baum4"), TEXT("SM_P_Baum5"), TEXT("SM_P_Gras"), TEXT("SM_P_Busch"), TEXT("SM_P_Blume"), TEXT("SM_P_Ente"), TEXT("SM_P_Stein"), TEXT("SM_P_Boden"), TEXT("SM_P_Laub0"), TEXT("SM_P_Laub1"), TEXT("SM_P_Laub2"), TEXT("SM_P_Laub3"), TEXT("SM_P_Laub4"), TEXT("SM_P_Laub5"), TEXT("SM_P_Laub6") }; return N;
}
const FKzParis& FKzParis::Get() { static FKzParis P; return P; }
FVector2f FKzParis::FWeg::Bei(float S, float& D) const
{
	if (P.Num() < 2) return FVector2f::ZeroVector; int32 A = 0, B = L.Num() - 1; while (B - A > 1) { const int32 M = (A + B) / 2; (L[M] <= S ? A : B) = M; } const FVector2f V = P[B] - P[A]; D = FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); return FMath::Lerp(P[A], P[B], FMath::Clamp((S - L[A]) / FMath::Max(.01f, L[B] - L[A]), 0.f, 1.f));
}
FKzParis::FKzParis()
{
	FRandomStream R(1889); auto D = [this](int32 N, float X, float Y, float Dreh = 0, FVector G = FVector(1), FLinearColor F = FLinearColor::White, float Z = 0) { Dinge.Add({ N, FVector(X, Y, Z), Dreh, G, F }); const int32 B = N == Baum0 ? 0 : N == Baum1 ? 1 : N >= Baum2 && N <= Baum5 ? N - Baum2 + 2 : N == Busch ? 6 : -1; if (B >= 0) Dinge.Add({ Laub0 + B, FVector(X, Y, Z), Dreh, G, F }); };
	D(Grund, 0, 0); D(Bruecke, -247, 4); D(Chaillot, -655, 4, 0, FVector(1.18f, 1.2f, 1)); D(Militaer, 908, 0); D(Invalides, 1188, -680, 0); D(Triumph, -1191, -1247, -19); D(Sacre, 283, -4744); D(Montparnasse, 2695, -155, 45);
	TArray<uint8> B; if (!FFileHelper::LoadFileToArray(B, *(FPaths::ProjectContentDir() / TEXT("Karte/paris.bin")))) { UE_LOG(LogTemp, Error, TEXT("KZFEHLER Karte fehlt")); return; }
	int32 I = 0; auto Zahl = [&]() { int32 N = 0; if (I + 4 <= B.Num()) FMemory::Memcpy(&N, &B[I], 4); I += 4; return FMath::Clamp(N, 0, 200000); }; auto Punkt = [&]() { int16 X = 0, Y = 0; if (I + 4 <= B.Num()) { FMemory::Memcpy(&X, &B[I], 2); FMemory::Memcpy(&Y, &B[I + 2], 2); } I += 4; return FVector2f(X * .1f, Y * .1f); };
	for (int32 N = Zahl(); N > 0; --N) { const FVector2f P = Punkt(); const float G = R.FRandRange(.8f, 1.2f), T = R.FRandRange(.8f, 1.1f); const float Zu = R.FRand(); const bool bMars = P.X > 130 && P.X < 850 && FMath::Abs(P.Y) < 62 && FMath::Abs(P.Y) > 25; const int32 Ar = bMars ? Baum4 : Zu < .30f ? Baum0 : Zu < .55f ? Baum1 : Zu < .84f ? Baum2 : Zu < .92f ? Baum3 : Baum5; D(Ar, P.X, P.Y, R.FRandRange(0.f, 360.f), FVector(G, G, G * R.FRandRange(.9f, 1.15f)), FLinearColor(T, T, T * .9f), .1f); }
	for (int32 N = Zahl(); N > 0; --N) { const FVector2f P = Punkt(); D(Laterne, P.X, P.Y, 0, FVector(1), FLinearColor::White, .1f); } for (int32 N = Zahl(); N > 0; --N) { const FVector2f P = Punkt(); D(Bank, P.X, P.Y, P.Y > 0 ? -90 : 90, FVector(1), FLinearColor::White, .1f); }
	for (int32 N = Zahl(); N > 0; --N) { const FVector2f P = Punkt(); const float T = R.FRandRange(.88f, 1.05f); D(Fern, P.X, P.Y, R.RandRange(0, 7) * 22.5f, FVector(1, 1, R.FRandRange(.85f, 1.2f)), FLinearColor(T, T, T)); }
	auto Streu = [&](int32 Art, float Kl, float Gr, float Z) { static const FLinearColor Bl[6] = { { 1, .12f, .10f }, { 1, .55f, .05f }, { 1, .85f, .15f }, { 1, .35f, .6f }, { .55f, .3f, .95f }, { 1, 1, .95f } }; for (int32 N = Zahl(); N > 0; --N) { const FVector2f P = Punkt(); const float G = R.FRandRange(Kl, Gr), T = R.FRandRange(.8f, 1.15f); D(Art, P.X, P.Y, R.FRandRange(0.f, 360.f), FVector(G), Art == Blume ? Bl[(FMath::Abs((int32)(P.X / 9)) + FMath::Abs((int32)(P.Y / 7)) + (R.FRand() < .2f ? 1 : 0)) % 6] : FLinearColor(T, T, T), Z); } }; Streu(Gras, .9f, 2.f, .05f); Streu(Busch, .7f, 1.5f, .05f); Streu(Blume, .9f, 1.5f, .05f); Streu(Ente, 1.2f, 1.6f, .13f); Streu(Stein, .5f, 1.3f, .05f);
	for (int32 N = Zahl(); N > 0; --N) { const FVector2f P = Punkt(), Q = Punkt(); Kanten.Add({ P, Q }); }
	auto Wege = [&](TArray<FWeg>& Z, bool bBreit) { for (int32 N = Zahl(); N > 0; --N) { FWeg& W = Z.AddDefaulted_GetRef(); const int32 M = Zahl(); if (bBreit) W.Breite = Zahl() * .1f; for (int32 J = 0; J < M; ++J) { W.P.Add(Punkt()); W.L.Add(J ? W.L.Last() + FVector2f::Distance(W.P[J], W.P[J - 1]) : 0); } } }; Wege(Autos, false); Wege(Fuss, false); Wege(Boot, false); Wege(Bruecken, true); RelN = Zahl(); RelS = Zahl(); if (I + 4 <= B.Num()) FMemory::Memcpy(&Rel0, &B[I], 4); I += 4; if (RelN > 1 && RelS > 0 && I + RelN * RelN * 2 <= B.Num()) { Rel.SetNumUninitialized(RelN * RelN); FMemory::Memcpy(Rel.GetData(), &B[I], RelN * RelN * 2); I += RelN * RelN * 2; } for (FDing& X : Dinge) if (X.Netz != Grund && X.Netz != Bruecke) X.Ort.Z += Hoehe(X.Ort.X, X.Ort.Y); if (I != B.Num()) UE_LOG(LogTemp, Error, TEXT("KZFEHLER Karte passt nicht: %d von %d"), I, B.Num());
	auto Kasten = [this](float X, float Y, float Hx, float Hy) { const FVector2f A(X - Hx, Y - Hy), C(X + Hx, Y + Hy), E(X + Hx, Y - Hy), F(X - Hx, Y + Hy); Kanten.Add({ A, E }); Kanten.Add({ E, C }); Kanten.Add({ C, F }); Kanten.Add({ F, A }); };
	Kasten(-655, 4, 28, 68); Kasten(920, 0, 14, 106); Kasten(910, 0, 24, 22); Kasten(1188, -680, 26, 26); for (int32 J = 0; J < 14; ++J) for (int32 S : { -1, 1 }) { const float A = (J + .5f) / 14 * 1.25f; Kasten(-660 + 112 * (1 - FMath::Cos(A)) * 1.05f * 1.18f, 4 + S * (51 + 112 * FMath::Sin(A) * .98f) * 1.2f, 10, 8); }
	for (int32 J = 0; J < Kanten.Num(); ++J) { const FKante& E = Kanten[J]; const FIntPoint A(FMath::FloorToInt32((FMath::Min(E.A.X, E.B.X) - 1) / 20), FMath::FloorToInt32((FMath::Min(E.A.Y, E.B.Y) - 1) / 20)), C(FMath::FloorToInt32((FMath::Max(E.A.X, E.B.X) + 1) / 20), FMath::FloorToInt32((FMath::Max(E.A.Y, E.B.Y) + 1) / 20)); for (int32 X = A.X; X <= C.X; ++X) for (int32 Y = A.Y; Y <= C.Y; ++Y) Gitter.FindOrAdd({ X, Y }).Add(J); }
}
float FKzParis::Hoehe(float X, float Y) const // Karte hat Y nach Nordost
{
	if (!Rel.Num()) return 0; const float U = FMath::Clamp((X - Rel0) / RelS, 0.f, RelN - 1.01f), V = FMath::Clamp((-Y - Rel0) / RelS, 0.f, RelN - 1.01f); const int32 I = (int32)U, J = (int32)V; const float F = U - I, G = V - J, A = Rel[I * RelN + J], B = Rel[(I + 1) * RelN + J], C = Rel[(I + 1) * RelN + J + 1], E = Rel[I * RelN + J + 1]; return .01f * (F >= G ? A + (B - A) * F + (C - B) * G : A + (E - A) * G + (C - E) * F);
}
static float Abstand(const FVector2f& P, const FVector2f& A, const FVector2f& B, FVector2f& N) { const FVector2f V = B - A; N = A + V * FMath::Clamp(FVector2f::DotProduct(P - A, V) / FMath::Max(1e-4f, V.SizeSquared()), 0.f, 1.f); return FVector2f::Distance(P, N); }
void FKzParis::Schieb(FVector2D& Q, float Z, float R) const
{
	if (Z - Hoehe(Q.X, Q.Y) > 20) return; FVector2f P(Q); for (int32 K = 0; K < 3; ++K) { const TArray<int32>* L = Gitter.Find({ FMath::FloorToInt32(P.X / 20), FMath::FloorToInt32(P.Y / 20) }); if (!L) break; bool b = false; for (int32 I : *L) { FVector2f N; const float D = Abstand(P, Kanten[I].A, Kanten[I].B, N); if (D < R && D > 1e-4f) { P = N + (P - N) * (R / D); b = true; } } if (!b) break; }
	if (P.Size() > 1280) P = P.GetSafeNormal() * 1280; Q = FVector2D(P);
}
float FKzParis::Boden(const FVector2D& P) const { for (const FWeg& W : Bruecken) for (int32 I = 1; I < W.P.Num(); ++I) { FVector2f N; if (Abstand(FVector2f(P), W.P[I - 1], W.P[I], N) < W.Breite * .5f) return .4f; } return .12f + Hoehe(P.X, P.Y); }
