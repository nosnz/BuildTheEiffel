#include "KzTurm.h"
static constexpr float M = FKzTurm::H / 330.f; // ein Meter des echten Turms
static float Halb(float Z) // halbe Breite in Metern
{
	static const float P[][2] = { { 0, 62.5f }, { 30, 45 }, { 57, 34 }, { 86, 25 }, { 115, 18.5f }, { 150, 13 }, { 190, 9.2f }, { 235, 6.6f }, { 276, 5 }, { 330, 1 } };
	for (int32 I = 0; I < 9; ++I) if (Z <= P[I + 1][0]) return P[I][1] * FMath::Pow(P[I + 1][1] / P[I][1], (Z - P[I][0]) / (P[I + 1][0] - P[I][0])); return 1;
}
static float Bein(float Z) { return Z < 57 ? FMath::Lerp(25.f, 16.f, Z / 57) : FMath::Lerp(15.f, 10.5f, (Z - 57) / 58); }
FKzTurm::FKzTurm()
{
	auto T = [this](int32 S, FVector A, FVector B, float Br) { FKzTeil Q; Q.A = A * M; Q.B = B * M; Q.Br = Q.Ho = Br * M; Q.Abschnitt = S; Teile.Add(Q); };
	auto P = [this](int32 S, FVector C, FVector G) { FKzTeil Q; Q.A = C * M; Q.B = G * M; Q.bPlatte = true; Q.Abschnitt = S; Teile.Add(Q); };
	const FVector2D Ecke[4] = { { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } };
	for (int32 K = 0; K < 3; ++K) for (const FVector2D& E : Ecke) for (int32 I = 0; I < 4; ++I) { const float C = SockelM, G = SockelH - K * 1.4f; P(0, FVector(E.X * C + (I % 2 ? 1 : -1) * G * .5f, E.Y * C + (I / 2 ? 1 : -1) * G * .5f, .82f + K * 1.6f), FVector(G - .1f, G - .1f, 1.64f)); }
	// vier Beine als Fachwerk
	TArray<float> Z; for (int32 I = 0; I <= 9; ++I) Z.Add(4.3f + 53.3f * I / 9); for (int32 I = 1; I <= 8; ++I) Z.Add(60 + 55.f * I / 8);
	auto Beine = [&](int32 S, float Za, float Zb) { for (const FVector2D& E : Ecke) {
		auto Pt = [&](float Zz, int32 K) { const float W = Halb(Zz), L = Bein(Zz); return FVector(E.X * (K == 0 || K == 3 ? W : W - L), E.Y * (K < 2 ? W : W - L), Zz); };
		for (int32 K = 0; K < 4; ++K) { T(S, Pt(Za, K), Pt(Zb, K), 1.9f); }
		for (int32 K = 0; K < 4; ++K) { T(S, Pt(Zb, K), Pt(Zb, (K + 1) % 4), .9f); T(S, Pt(Za, K), Pt(Zb, (K + 1) % 4), .75f); T(S, Pt(Za, (K + 1) % 4), Pt(Zb, K), .75f); } } };
	for (int32 I = 0; I < 5; ++I) Beine(1, Z[I], Z[I + 1]);
	// Boegen zwischen den Beinen
	for (int32 S = 0; S < 4; ++S)
	{
		const FQuat Q(FVector(0, 0, 1), S * PI / 2); auto Pt = [&](float A, float R) { const float Zz = 9 + R * FMath::Sin(A); return Q.RotateVector(FVector(Halb(Zz) - 1.2f, R * .98f * FMath::Cos(A), Zz)); };
		for (int32 I = 0; I < 14; ++I) { const float A = PI * (I + .4f) / 14.8f, B = PI * (I + 1.4f) / 14.8f; T(2, Pt(A, 37), Pt(B, 37), 1.3f); T(2, Pt(A, 41.5f), Pt(B, 41.5f), 1.0f); T(2, Pt(A, 37), Pt(B, 41.5f), .55f); T(2, Pt(B, 37), Pt(B, 41.5f), .55f); }
	}
	for (int32 I = 5; I < 9; ++I) Beine(3, Z[I], Z[I + 1]);
	auto Plattform = [&](int32 S, float Zz, float W, float Loch, int32 N, float Gel) {
		const float G = 2 * W / N; for (int32 X = 0; X < N; ++X) for (int32 Y = 0; Y < N; ++Y) { const float Cx = -W + (X + .5f) * G, Cy = -W + (Y + .5f) * G; if (FMath::Max(FMath::Abs(Cx), FMath::Abs(Cy)) > Loch) P(S, FVector(Cx, Cy, Zz), FVector(G * .97f, G * .97f, 1.3f)); }
		for (int32 E = 0; E < 4; ++E) { const FQuat Q(FVector(0, 0, 1), E * PI / 2); for (int32 I = 0; I < N; ++I) { const FVector A = Q.RotateVector(FVector(W, -W + I * G, Zz + 1)), B = Q.RotateVector(FVector(W, -W + (I + 1) * G, Zz + 1)), U(0, 0, Gel); T(S, A, A + U, .5f); T(S, A + U, B + U, .6f); T(S, A, B + U, .3f); T(S, A - FVector(0, 0, 2.2f), B - FVector(0, 0, 2.2f), 1.f); } } };
	Plattform(4, 58, 37.5f, 17, 9, 4.5f);
	for (int32 I = 9; I < 17; ++I) Beine(5, I == 9 ? 58.4f : Z[I], I == 16 ? 115.6f : Z[I + 1]);
	Plattform(6, 116, 21, 7, 6, 4);
	// Schaft
	const int32 NS = 24; auto Zs = [&](int32 I) { return 116.4f + 160.2f * FMath::Pow((float)I / NS, .93f); };
	for (int32 I = 0; I < NS; ++I)
	{
		const float Za = Zs(I), Zb = Zs(I + 1); const int32 S = I < 11 ? 7 : 8;
		for (int32 K = 0; K < 4; ++K)
		{
			const FVector2D E = Ecke[K], F = Ecke[(K + 1) % 4]; auto Pt = [&](const FVector2D& Q, float Zz, float U = 1) { return FVector(Q.X * Halb(Zz) * U, Q.Y * Halb(Zz) * U, Zz); };
			T(S, Pt(E, Za), Pt(E, Zb), 1.7f); const FVector Ma = (Pt(E, Za) + Pt(F, Za)) / 2, Mb = (Pt(E, Zb) + Pt(F, Zb)) / 2; T(S, Ma, Mb, .8f); T(S, Pt(E, Zb), Pt(F, Zb), .8f);
			T(S, Pt(E, Za), Mb, .55f); T(S, Pt(F, Za), Mb, .55f); T(S, Ma, Pt(E, Zb), .55f); T(S, Ma, Pt(F, Zb), .55f);
		}
	}
	Plattform(9, 277, 8.4f, 0, 4, 3.4f);
	for (int32 K = 0; K < 4; ++K) { const FVector2D E = Ecke[K], F = Ecke[(K + 1) % 4]; T(9, FVector(E * 5, 277.4f), FVector(E * 4.6f, 287), 1.1f); T(9, FVector(E * 4.6f, 287), FVector(F * 4.6f, 287), 1.1f); T(9, FVector(E * 4.6f, 287), FVector(E * 1.6f, 299), .8f); T(9, FVector(E * 1.6f, 299), FVector(F * 1.6f, 299), .8f); T(9, FVector(E * 1.4f, 299), FVector(E * .5f, 312), .5f); }
	P(9, FVector(0, 0, 287.6f), FVector(10.5f, 10.5f, 1)); P(9, FVector(0, 0, 299.5f), FVector(4, 4, 1)); for (int32 I = 0; I < 3; ++I) T(9, FVector(0, 0, 306 + I * 8), FVector(0, 0, 314 + I * 8), 1.5f - I * .4f);
	int32 Z2[Abschnitte] = {}; float G = 0; for (const FKzTeil& Q : Teile) { ++Z2[Q.Abschnitt]; G = FMath::Max(G, Q.bPlatte ? Q.A.Z + Q.B.Z / 2 : FMath::Max(Q.A.Z, Q.B.Z)); Gipfel.Add(G); }
	int32 Su = 0; for (int32 I = 0; I < Abschnitte; ++I) { Su += Z2[I]; Grenze[I] = (double)Su / Teile.Num(); }
}
const FKzTurm& FKzTurm::Get() { static FKzTurm T; return T; }
FTransform FKzTurm::Lage(int32 I, float Laenge) const
{
	const FKzTeil& Q = Teile[I]; if (Q.bPlatte) return FTransform(FQuat::Identity, Q.A, FVector(Q.B.X * Laenge, Q.B.Y, Q.B.Z) / 100);
	const FVector D = (Q.B - Q.A) * Laenge; return FTransform(FRotationMatrix::MakeFromXZ(Q.B - Q.A, FMath::Abs((Q.B - Q.A).GetSafeNormal().Z) > .95 ? FVector(1, 0, 0) : FVector(0, 0, 1)).ToQuat(), Q.A + D / 2, FVector(FMath::Max(D.Size() + Q.Br * .3, 1.), Q.Br, Q.Ho) / 100);
}
float FKzTurm::HoeheBei(double A) const { const double X = FMath::Clamp(A, 0., 1.) * Teile.Num(); const int32 I = FMath::Min((int32)X, Teile.Num() - 1); if (I <= 0) return Gipfel[0] / H * (float)FMath::Clamp(X, .02, 1.); return FMath::Lerp(Gipfel[I - 1], Gipfel[I], (float)FMath::Clamp(X - I, 0., 1.)) / H; }
