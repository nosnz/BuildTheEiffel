// Regeln der Mine im Vorgarten: graben, hacken, laden, fahren; dazu die Regeln fuer den Kran
#include "KzLogik.h"
#include "KzTurm.h"
#include "KzWelt.h"
using namespace Kz;
static FKzZahl Kl(const FKzZahl& A, const FKzZahl& B) { return A >= B ? B : A; }
void FKzStand::GartenNeu(int32 Saat)
{
	GSaat = Saat; ++GNr; FMemory::Memzero(Tief); Knollen.Reset(); FRandomStream R(Saat * 7919 + 13);
	for (int32 V = 0; V < 900 && Knollen.Num() < 28; ++V)
	{
		const int32 I = Knollen.Num(); FKzKnolle K; K.Gr = R.FRandRange(.42f, .72f); K.X = I < 2 ? R.FRandRange(2.5f, 5.5f) : R.FRandRange(-12.5f, 6.5f); K.Y = I < 2 ? (I ? 3.f : -4.f) + R.FRandRange(-1.f, 1.f) : R.FRandRange(-9.5f, 9.5f); K.Z = I < 2 ? -.12f : -R.FRandRange(.45f, 1.75f); K.W = I % 3 == 1; K.N0 = K.N = FMath::RoundToInt32(8 + 26 * K.Gr);
		bool b = true; for (const FKzKnolle& Q : Knollen) b &= FMath::Square(Q.X - K.X) + FMath::Square(Q.Y - K.Y) > FMath::Square(2.1f); if (b) Knollen.Add(K);
	}
	float X = R.FRandRange(-2.f, 2.f), Y = R.FRandRange(-2.f, 2.f); for (float Z = -4.5f; Z > -497; Z -= 3) // die Ader fuehrt in Schlangenlinien nach unten
	{
		X = FMath::Clamp(X + R.FRandRange(-1.3f, 1.3f), -9.5f, 4.f); Y = FMath::Clamp(Y + R.FRandRange(-1.3f, 1.3f), -7.f, 7.f); FKzKnolle K; K.X = X; K.Y = Y; K.Z = Z + R.FRandRange(-.8f, .8f); K.Gr = R.FRandRange(.5f, .9f); K.W = Knollen.Num() % 3 == 1; K.N0 = K.N = FMath::RoundToInt32(8 + 26 * K.Gr); Knollen.Add(K);
	}
	for (FKzKnolle& K : Knollen) K.Z0 = K.Z;
}
float FKzStand::GartenZ(float X, float Y) const // Bodenhoehe, ausserhalb null
{
	const float U = (X - GX0) / GSchritt, V = (Y - GY0) / GSchritt; if (U <= 0 || V <= 0 || U >= GN - 1 || V >= GN - 1) return 0; const int32 I = (int32)U, J = (int32)V; const float A = U - I, C = V - J; auto T = [&](int32 P, int32 Q) { return (float)Tief[Q * GN + P]; };
	return -.05f * FMath::Lerp(FMath::Lerp(T(I, J), T(I + 1, J), A), FMath::Lerp(T(I, J + 1), T(I + 1, J + 1), A), C);
}
bool FKzStand::Grabe(float X, float Y, int32 Bei) // eine Schaufel. Bei: Tiefe der Stelle in 5 cm, wichtig an einer Wand. Oben rutscht Erde nach, darunter bleibt der Fels senkrecht
{
	const float U = (X - GX0) / GSchritt, V = (Y - GY0) / GSchritt; if (U < 1 || V < 1 || U > GN - 2 || V > GN - 2) return false; const float Me = FMath::Min(40.f, 4.6f * FMath::Pow(1.12f, (float)Up[VHand])); bool b = false; TArray<int32> Q;
	auto Rand = [](int32 I, int32 J) { const int32 A = FMath::Min(FMath::Min(I, J), FMath::Min(GN - 1 - I, GN - 1 - J)); return A < 3 ? A * 9 : GTief; }; if (Bei < 0) Bei = FMath::RoundToInt32(GartenZ(X, Y) * -20);
	for (int32 J = FMath::Max(1, (int32)V - 3); J <= FMath::Min(GN - 2, (int32)V + 4); ++J) for (int32 I = FMath::Max(1, (int32)U - 3); I <= FMath::Min(GN - 2, (int32)U + 4); ++I)
	{
		const float D2 = FMath::Square(I - U) + FMath::Square(J - V), D = D2 / 3.6f; const int32 C = J * GN + I; int32 N = Tief[C]; if (D < 1) N += FMath::CeilToInt32(Me * (1 - D));
		if (D2 < 10) N = FMath::Max(N, FMath::RoundToInt32(Bei + Me - 9 * FMath::Sqrt(D2))); N = FMath::Min(N, Rand(I, J)); if (N > Tief[C]) { Tief[C] = (uint16)N; b = true; Q.Add(C); } // so bleibt der Schacht drei Meter weit
	}
	while (Q.Num()) { const int32 C = Q.Pop(EAllowShrinking::No), I = C % GN, J = C / GN; for (int32 K = 0; K < 4; ++K) { const int32 A = I + (K == 0) - (K == 1), Z = J + (K == 2) - (K == 3); if (A < 1 || Z < 1 || A > GN - 2 || Z > GN - 2) continue; const int32 N = FMath::Min(FMath::Min(Tief[C] - 9, GErde), Rand(A, Z)); if (uint16& T = Tief[Z * GN + A]; T < N) { T = (uint16)N; Q.Add(Z * GN + A); } } }
	if (b) { Sacken(); ++GNr; ++Griffe; } return b;
}
void FKzStand::Sacken() { for (FKzKnolle& K : Knollen) if (const float G = GartenZ(K.X, K.Y); K.N > 0 && G < K.Z - K.Gr * .55f) K.Z = G + K.Gr * .2f; } // freigegrabene Brocken fallen auf den Grund
FKzZahl FKzStand::HackKraft() const { double F = 1; for (int32 I = 0; I < ZeugZahl; ++I) if (Zeug & (1 << I)) F = FMath::Max(F, Kz::Zeug[I].F[0]); return Griff(WErz) * F; }
FKzZahl FKzStand::KorbMax() const { FKzStand* T = const_cast<FKzStand*>(this); const double A = Schwung, B = HandRausch; T->Schwung = T->HandRausch = 0; const FKzZahl G = Griff(WErz); T->Schwung = A; T->HandRausch = B; return G * 15; }
FKzZahl FKzStand::AutoMax() const { return KorbMax() * (Nutzlast / .15 * FMath::Pow(1.4, (double)Ger[GAuto]) * (1 + .6 * Ger[GHaenger])); }
FKzZahl FKzStand::Hacke(int32 I, FKzZahl Rest)
{
	if (!Knollen.IsValidIndex(I) || !Frei(Knollen[I]) || Rest.M <= 0) return FKzZahl(); ++Griffe; Schwung = FMath::Min(1.0, Schwung + .03); --Knollen[I].N; ++GNr; if (!Knollen[I].N && Edel(I)) { EdelFund = (Rate(Engpass()) * 45 + Griff(WMontage) * 60) * Lohn(); Geld = Geld + EdelFund; } return Kl(HackKraft() * HandF() * (1 + 2 * FMath::Clamp(Knollen[I].Z0 / -500., 0., 1.)), Rest); /* ganz unten ist das Erz dreimal so reich */
}
FKzZahl FKzStand::Lade(FKzZahl* Korb) // Korb in die Ente an der Mine
{
	FKzZahl Su; for (int32 W = 0; W < 2; ++W) { const FKzZahl X = Kl(Korb[W], AutoMax() - (Fuhre[1][0] + Fuhre[1][1])); if (X.M <= 0) continue; Korb[W] = Korb[W] - X; if (!(Korb[W] >= FKzZahl(1e-9))) Korb[W] = FKzZahl(); Fuhre[1][W] = Fuhre[1][W] + X; Su = Su + X; } return Su;
}
FKzZahl FKzStand::LadeAus() // ein Arm voll aus der Ente an der Baustelle in den Vorrat
{
	FKzZahl Su; const FKzZahl Je = AutoMax() * (1 / 8.); for (int32 W = 0; W < 2; ++W) { const FKzZahl X = Kl(Kl(Fuhre[0][W], Je - Su), (Platz() * 2 + AutoMax()) - Lager[4 + W]); if (X.M <= 0) continue; Fuhre[0][W] = Fuhre[0][W] - X; if (!(Fuhre[0][W] >= FKzZahl(1e-6))) Fuhre[0][W] = FKzZahl(); Lager[4 + W] = Lager[4 + W] + X; Su = Su + X; } return Su;
}
float FKzStand::GartenRest() const { int32 A = 0, C = 0; for (const FKzKnolle& K : Knollen) { A += K.N; C += K.N0; } return C ? (float)A / C : 0; }
bool FKzStand::Fahre(bool bZurMine) // true: der Garten ist frisch aufgeschuettet
{
	if (!bZurMine) { for (int32 W = 0; W < 2; ++W) { Fuhre[0][W] = Fuhre[0][W] + Fuhre[1][W]; Fuhre[1][W] = FKzZahl(); } return false; } if (GartenRest() > .3f) return false; GartenNeu(GSaat + 1); return true;
}
// ---------------------------------------------------------------- Kran
int32 FKzStand::KranFertig() const { const TArray<int32>& G = AKzWelt::ModulGrenzen(); const int32 N = (int32)(Anteil() * G.Last() + 1e-6); int32 R = 0; for (int32 E : G) if (E <= N) R = E; else break; return R; }
int32 FKzStand::KranBis() const { const TArray<int32>& G = AKzWelt::ModulGrenzen(); int32 N = 0; for (int32 E : G) if (E > Gesetzt && ++N == 3) return E; return G.Last(); } // auf dem Bauplatz ist Platz fuer drei Grossteile
int32 FKzStand::KranWartet() const { const double X = Anteil() * AKzWelt::ModulGrenzen().Last() + 1e-6; int32 N = 0; for (int32 E : AKzWelt::ModulGrenzen()) { if (E > X) break; N += E > Gesetzt; } return N; }
bool FKzStand::Setze(int32 Ende, bool bPunkt)
{
	const TArray<int32>& G = AKzWelt::ModulGrenzen(); int32 E = -1; for (int32 Q : G) if (Q > Gesetzt) { E = Q; break; } if (E != Ende || E > KranFertig()) return false; const FKzZahl X = TeileBei((double)E / G.Last()) - TeileBei((double)Gesetzt / G.Last()); Gesetzt = E; Geld = Geld + X * Lohn() * (bPunkt ? .6 : .3); return true;
}
