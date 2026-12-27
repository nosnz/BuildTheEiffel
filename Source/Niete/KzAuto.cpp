// Die Ente zum Selberfahren und der Aufzug am Kran. Meter und Grad
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzParis.h"
#include "KzKlang.h"
#include "KzHoer.h"
void AKzSteuerung::Einsteigen() { const bool bM = InMine(); HandAus(); BauAn(-1); bFahrt = true; FahrV = FahrL = 0; FahrIn = FVector2D::ZeroVector; MausRuhe = 9; Pos = AKzWelt::WagenO[bM]; Blick = FRotator(-10, AKzWelt::WagenG[bM], 0); Laut(EKzLaut::Tuer); }
void AKzSteuerung::Aussteigen(bool bSofort)
{
	if (!bFahrt) return; if (!bSofort && (FMath::Abs(FahrV) > 3 || AutoT >= 0)) { Ton((int32)EKzTon::Nein); return; } bFahrt = false; FahrV = 0; VZ = 0; bBoden = true; const bool bM = InMine(); if (bSofort) return; const FVector A = AKzWelt::AutoOrt(bM, 2), C = AKzWelt::AutoOrt(bM, 3); auto Frei = [&](const FVector& Q) { FVector2D P(Q); const FVector2D V = P; float Bo; if (bM) MineSchritt(P, Bo); else if (Welt->StadtStufe() == 0) FKzParis::Get().Schieb(P, .1f, .4f); return FVector2D::Distance(P, V) < .2f; }; const FVector Q = Frei(A) || !Frei(C) ? A : C; Pos = FVector(Q.X, Q.Y, AKzWelt::WagenO[bM].Z + .05); Laut(EKzLaut::Tuer);
}
void AKzSteuerung::FahrLauf(float Dt)
{
	const bool bM = InMine(); FVector& O_ = AKzWelt::WagenO[bM]; float& G = AKzWelt::WagenG[bM]; auto T = [this](FKey K) { return !bLauf && !bTest && Laeuft() && IsInputKeyDown(K) ? 1.f : 0.f; };
	float Gas = T(O.Tasten[O.KVor]) + T(EKeys::Up) - T(O.Tasten[O.KZurueck]) - T(EKeys::Down), Le = T(O.Tasten[O.KRechts]) + T(EKeys::Right) - T(O.Tasten[O.KLinks]) - T(EKeys::Left); bool bBremse = T(O.Tasten[O.KHoch]) > 0; if (bPad && Laeuft()) { if (FMath::Abs(PadL.X) > .15) Le += PadL.X; if (FMath::Abs(PadL.Y) > .2) Gas += PadL.Y; bBremse |= PadLT > .4f; } if (bTest || bLauf) { Gas = FahrIn.X; Le = FahrIn.Y; } if (AutoT >= 0) { Gas = AutoT < 1.1f ? .5f : 0; Le = 0; }
	Gas = FMath::Clamp(Gas, -1.f, 1.f); Le = FMath::Clamp(Le, -1.f, 1.f); const float V0 = FahrV, Vm = 14 + 2.5f * S.Ger[Kz::GMotor], Zug = 1 + .2f * S.Ger[Kz::GMotor]; if (bBremse) FahrV = FMath::FInterpConstantTo(FahrV, 0, Dt, 15); else if (Gas > .05f) FahrV = FMath::Min(FahrV + Gas * (FahrV < 0 ? 13 : 5.2f * Zug * (1 - FahrV / (Vm * 1.36f))) * Dt, Vm); else if (Gas < -.05f) FahrV = FMath::Max(FahrV + Gas * (FahrV > 0 ? 13 : 4) * Dt, -5.f); else FahrV = FMath::FInterpConstantTo(FahrV, 0, Dt, 2.2f);
	FahrL = FMath::FInterpTo(FahrL, Le, Dt, 6); const float Lenk = FahrL * 32 / (1 + FMath::Max(0.f, FMath::Abs(FahrV) - 4) * .26f), Kr = FahrV * FMath::Tan(FMath::DegreesToRadians(Lenk)) / 2.46f, Dg = FMath::RadiansToDegrees(Kr) * Dt; Welt->WagenLenk = Lenk; const FVector2D F0(FRotator(0, G, 0).Vector()); G = FRotator::NormalizeAxis(G + Dg); const FVector2D F(FRotator(0, G, 0).Vector()), Alt(O_); FVector2D P = Alt - F0 * 1.22 + F0 * FahrV * Dt + F * 1.22; const int32 K = bM ? 0 : Welt->StadtStufe();
	for (int32 E = -1; E < 2; E += 2) // zwei Kreise vorn und hinten halten den Wagen aus allem heraus
	{
		FVector2D Q = P + F * (E * 1.3); const FVector2D V = Q; auto Kiste = [&](double X, double Y, double Hx, double Hy) { const double Dx = Q.X - X, Dy = Q.Y - Y, A = Hx + .95 - FMath::Abs(Dx), C = Hy + .95 - FMath::Abs(Dy); if (A <= 0 || C <= 0) return; if (A < C) Q.X += Dx < 0 ? -A : A; else Q.Y += Dy < 0 ? -C : C; };
		if (bM) { const FVector2D Mo(AKzWelt::MineO()); Q -= Mo; Kiste(21.6, 21, .85, 2.1); Kiste(21.6, -31, .85, 2.1); Kiste(10.6, 3.4, .4, .5); for (float Y = -84; Y < 90; Y += 24) { Kiste(15.3, Y + 8, .1, .1); Kiste(23.8, Y - 4, .1, .1); } Q.X = FMath::Clamp(Q.X, 10.3, 24.6); Q += Mo; }
		else
		{
			for (const FKzMaschine& Ma : S.Masch) if (Ma.T != Kz::WMontage) { const FVector2D C = Kz::ZellOrt(Ma.Y * Kz::BX + Ma.X); Kiste(C.X, C.Y, 2.55, 2.55); } for (int32 Z : S.Dampf) { const FVector2D C = Kz::ZellOrt(Z); Kiste(C.X, C.Y, .9, .9); } for (int32 I = 0; I < 2; ++I) { const FVector C = AKzWelt::AktOrt(I), D = AKzWelt::TrainOrt(I); Kiste(C.X, C.Y, 1.35, 1.35); Kiste(D.X, D.Y, .9, .9); } if (S.Turm || S.Anteil() > .001) for (int32 I = 0; I < 4; ++I) Kiste(I & 1 ? 47.07 : -47.07, I & 2 ? 47.07 : -47.07, 17, 17); Kiste(1, 0, 2.2, 1.6);
			if (K == 0) FKzParis::Get().Schieb(Q, .1f, .95f);
		}
		AKzWelt::LagerSchieb(Q, .95f);
		P += Q - V;
	}
	if (Dt > 0) { const float Ist = (float)((P - Alt) | F) / Dt; if (FMath::Abs(Ist) < FMath::Abs(FahrV) - .3f) { if (FMath::Abs(FahrV - Ist) > 3) { Laut(EKzLaut::Abriss, .7f, .8f); if (bPad && O.bWackeln) PlayDynamicForceFeedback(.5f, .15f, true, true, true, true); } FahrV = FMath::Abs(FahrV - Ist) > 3 ? -FahrV * .15f : Ist; } }
	float B = bM ? .02f : K == 0 ? FKzParis::Get().Boden(P) : .1f; O_ = FVector(P.X, P.Y, FMath::FInterpTo((float)O_.Z, B, Dt, 14)); Pos = O_; const float Be = Dt > 0 ? (FahrV - V0) / Dt : 0; Welt->NickZ = FMath::Clamp(Be * .6f, -5.f, 3.5f); Welt->RollZ = FMath::Clamp(-FahrV * Kr * .85f, -7.5f, 7.5f); // die Ente neigt sich kraeftig
	Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + Dg); MausRuhe += Dt; if (MausRuhe > .9f && FMath::Abs(FahrV) > 1.5f) { Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + FMath::FindDeltaAngleDegrees((float)Blick.Yaw, G) * FMath::Min(1.f, Dt * 2.4f)); Blick.Pitch = FMath::FInterpTo(Blick.Pitch, -10., Dt, 1.6f); }
	if (AutoT < 0 && (bM ? FMath::Abs(P.Y) > 66 : P.Size() > (K < 9 ? 210 : 140))) { const float V = FahrV; Losfahren(); FahrV = V; }
}
FVector AKzSteuerung::FahrKamera() const
{
	const bool bM = InMine(); const FVector C = AKzWelt::WagenO[bM]; if (bHaube) return Welt->WagenT(bM).TransformPosition(FVector(1.0, 0, 1.75)); FVector K = C + FVector(0, 0, 2.1) - FRotator(FMath::Clamp(Blick.Pitch, -60., 12.), Blick.Yaw, 0).Vector() * 6.6; K.Z = FMath::Max(K.Z, C.Z + .6); if (bM) K.X = FMath::Max(K.X, AKzWelt::MineO().X + 5); return K;
}
FString AKzSteuerung::FahrText(bool bZwei) const
{
	const bool bM = InMine(); if (bZwei) return bPad ? TEXT("Linker Stick  fahren und lenken   LT  bremsen   Ansicht  Kamera") : TEXT("{W} und {S}  Gas und rückwärts   {A} und {D}  lenken   {LEER}  bremsen   {V}  Kamera   Linksklick  hupen"); if (FMath::Abs(FahrV) < 3) return TEXT("[{F}]  aussteigen"); return bM ? TEXT("Am Ende der Straße geht es zurück zur Baustelle") : S.Fuhre[0][0].M > 0 || S.Fuhre[0][1].M > 0 ? TEXT("Park auf der Baustelle") : TEXT("Fahr auf die Straße und dann geradeaus zur Mine");
}
// ---------------------------------------------------------------- Aufzug am Kranmast
void AKzSteuerung::LiftAn(bool bHoch) { HandAus(); BauAn(-1); if (!bHoch) KranSelbst(false); bSteg = false; bLiftHoch = bHoch; LiftT = 0; VZ = 0; if (bHoch) Blick = FRotator(-6, 0, 0); Ton((int32)EKzTon::Kauf, .5f); }
void AKzSteuerung::LiftLauf(float Dt)
{
	const float Oben = Welt->LiftOben(), D = FMath::Clamp(Oben / 20, 3.f, 9.f), V = LiftT; LiftT = FMath::Min(1.f, LiftT + Dt / D); const float U = LiftT * LiftT * (3 - 2 * LiftT); Welt->LiftZ = FMath::Lerp(AKzWelt::LiftOrt().Z, (double)Oben, (double)(bLiftHoch ? U : 1 - U)); Pos = FVector(AKzWelt::LiftOrt().X, 0, Welt->LiftZ + .12); (void)V;
	if (LiftT >= 1) { LiftT = -1; Ton((int32)EKzTon::Klick); if (bLiftHoch) { KranTurm = S.Turm; KranSelbst(true); bSteg = true; StegG = Welt->KH.G; } else { Pos = AKzWelt::PultOrt() + FVector(.6, 0, .1); Blick = FRotator(0, 0, 0); bBoden = true; } Laut(EKzLaut::Haken, .5f); }
}
// ---------------------------------------------------------------- Oben auf der Galerie: vom Aufzug zur Kabine gehen
bool AKzSteuerung::StegFrei(const FVector2D& P) const
{
	const FVector L = FRotator(0, -Welt->KH.G, 0).RotateVector(FVector(P, 0)); const double R = P.Size(); if (L.Y < -4.25) return L.X > -.32 && L.X < .62 && L.Y > -5.75; if (L.Y < -3.2 && FMath::Abs(L.X) < .32) return true; // Kabine und Tuer
	return R > 1.6 && R < 3.55 && !(P.X > .9 && P.X < 3.1 && FMath::Abs(P.Y) > .6 && FMath::Abs(P.Y) < 1.05); // Aufzugkorb hat Seitenwaende
}
void AKzSteuerung::StegLauf(float Dt)
{
	if (S.Turm != KranTurm) { AnStart(); return; } if (S.Steht()) { LiftAn(false); return; } const float Dg = FMath::FindDeltaAngleDegrees(StegG, Welt->KH.G); StegG = Welt->KH.G; FVector2D P(Pos); const FVector L = FRotator(0, -StegG + Dg, 0).RotateVector(FVector(P, 0));
	if (L.Y < -3.6) { P = FVector2D(FRotator(0, Dg, 0).RotateVector(FVector(P, 0))); Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + Dg); } // in der Kabine dreht man mit
	auto T = [this](FKey K) { return !bLauf && IsInputKeyDown(K) ? 1.f : 0.f; }; const FRotator G(0, Blick.Yaw, 0); const FVector V0 = G.Vector(), Q0 = FRotationMatrix(G).GetScaledAxis(EAxis::Y); FVector R = V0 * (T(O.Tasten[O.KVor]) + T(EKeys::Up) - T(O.Tasten[O.KZurueck]) - T(EKeys::Down)) + Q0 * (T(O.Tasten[O.KRechts]) + T(EKeys::Right) - T(O.Tasten[O.KLinks]) - T(EKeys::Left)); if (bPad && PadL.Size() > .2) R += V0 * PadL.Y + Q0 * PadL.X; R = R.GetClampedToMaxSize(1);
	if (!StegFrei(P)) P = L.Y < -3.9 ? FVector2D(Welt->StegOrt(.1f, -5.05f)) : P.GetSafeNormal() * FMath::Clamp(P.Size(), 1.7, 3.5); const FVector2D Ve(R.X * 3.6 * Dt, R.Y * 3.6 * Dt); double Weg = 0; for (const FVector2D& D : { FVector2D(Ve.X, 0), FVector2D(0, Ve.Y) }) if (StegFrei(P + D)) { P += D; Weg += D.Size(); }
	Pos = FVector(P, Welt->StegOrt(0, 0).Z); Welt->LiftZ = Welt->LiftOben(); VZ = 0; bBoden = true; Welt->Gang += Weg * .8f; if ((Schritt += Weg) > 1.1f) { Schritt = 0; SchrittTon(.5f); }
}
int32 AKzSteuerung::StegNah() const { const FVector L = FRotator(0, -Welt->KH.G, 0).RotateVector(FVector(Pos.X, Pos.Y, 0)); if (L.Y < -2.9 && FMath::Abs(L.X) < 1.1) return 1; return FVector2D::Distance(FVector2D(Pos), FVector2D(AKzWelt::LiftOrt())) < 1.4 ? 2 : 0; }
void AKzSteuerung::StegTat(bool bF) { const int32 N = StegNah(); if (N == 1 && !bF) KranAn(true); else if (N == 2) LiftAn(false); else Ton((int32)EKzTon::Nein); }
FString AKzSteuerung::StegText(bool bZwei) const { const int32 N = StegNah(); if (bZwei) return N == 2 ? FString(TEXT("Zur Kabine: um den Mast herum und durch die rote Tür")) : FString(TEXT("Zurück nach unten geht es mit dem Aufzug")); return N == 1 ? TEXT("[{E}]  an das Pult setzen") : N == 2 ? TEXT("[{E}]  mit dem Aufzug hinunter") : TEXT("Galerie am Kran"); }
