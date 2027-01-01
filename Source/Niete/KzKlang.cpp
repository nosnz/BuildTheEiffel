#include "KzKlang.h"
void UKzKlang::Rechne(float* Out, int32 Frames, float Rate)
{
	const double Tau = 2 * PI, Dt = 1.0 / Rate; auto Hz = [](double N) { return 440 * FMath::Pow(2.0, (N - 69) / 12); };
	const float ZE = Effekte.load(), ZM = Musik.load(); static const int32 Dur[8] = { 0, 2, 4, 7, 9, 12, 14, 16 };
	static const int32 Akk[4][4] = { { 0, 7, 16, 23 }, { -3, 7, 12, 16 }, { -7, 5, 12, 21 }, { -5, 7, 14, 17 } };
	if (Echo.Num() == 0) Echo.Init(0, 2 * 21600);
	for (TOptional<FKzTon> T = Schlange.Dequeue(); T.IsSet(); T = Schlange.Dequeue()) { FStimme& S = St[Naechste++ % 24]; S = FStimme(); S.T = T.GetValue(); S.Z = 0; S.Pan = S.T.Art == EKzTon::Block ? Zufall() * .5f : 0; }
	for (int32 I = 0; I < Frames; ++I)
	{
		GE += (ZE - GE) * .0004f; GM += (ZM - GM) * .0002f; float L = 0, Re = 0, Send = 0; const float N = Zufall(); Rausch += (N - Rausch) * .25f;
		for (FStimme& S : St)
		{
			if (S.Z < 0) continue; const double Z = S.Z; S.Z += Dt; double X = 0; const float H = S.T.Hoehe; float E = 0;
			auto Glocke = [&](double Ab, double F, double Lang) { const double Q = Z - Ab; return Q < 0 ? 0.0 : FMath::Exp(-Q * Lang) * FMath::Min(1.0, Q * 400) * (FMath::Sin(Tau * F * Q) + .3 * FMath::Sin(Tau * F * 2.01 * Q) * FMath::Exp(-Q * 9)); };
			switch (S.T.Art)
			{
			case EKzTon::Block: { S.Ph += (90 + 170 * FMath::Exp(-Z * 45)) * H * Dt; X = FMath::Sin(Tau * S.Ph) * FMath::Exp(-Z * 24) * .55; S.Lp += (N - S.Lp) * .22f; X += S.Lp * FMath::Exp(-Z * 90) * .8 + Glocke(0, 520 * H, 32) * .10; if (Z > .4) S.Z = -1; break; }
			case EKzTon::Kauf: X = (Glocke(0, 659 * H, 14) + Glocke(.06, 988 * H, 11)) * .22; E = .25f; if (Z > .7) S.Z = -1; break;
			case EKzTon::Karte: X = (Glocke(0, 523, 6) + Glocke(.07, 659, 6) + Glocke(.14, 784, 6) + Glocke(.21, 1175, 5)) * .17; E = .4f; if (Z > 1.6) S.Z = -1; break;
			case EKzTon::Stufe: { static const double F[6] = { 392, 494, 587, 784, 988, 1175 }; for (int32 K = 0; K < 6; ++K) X += Glocke(K * .09, F[K], K == 5 ? 1.8 : 3.2) * .15; S.Ph += (150 * FMath::Exp(-Z * 3) + 38) * Dt; X += FMath::Sin(Tau * S.Ph) * FMath::Exp(-Z * 3.2) * .5; E = .5f; if (Z > 3.5) S.Z = -1; break; }
			case EKzTon::Gold: for (int32 K = 0; K < 7; ++K) X += Glocke(K * .045, 1047 * FMath::Pow(2.0, Dur[K % 5] / 12.0 + K / 5), 8) * .10; E = .5f; if (Z > 1.4) S.Z = -1; break;
			case EKzTon::Knall: S.Ph += (30 + 220 * FMath::Exp(-Z * 2.2)) * Dt; S.Lp += (N - S.Lp) * (float)(.02 + .5 * FMath::Exp(-Z * 1.6)); X = (FMath::Sin(Tau * S.Ph) * .7 + S.Lp * 1.6) * FMath::Exp(-Z * 1.1) * FMath::Min(1.0, Z * 60); E = .5f; if (Z > 5) S.Z = -1; break;
			case EKzTon::TrainGut: { S.Ph += (95 + 105 * FMath::Exp(-Z * 55)) * Dt; S.Lp += (N - S.Lp) * .28f; X = FMath::Min(1.0, Z * 650) * (FMath::Sin(Tau * S.Ph) * FMath::Exp(-Z * 24) * .38 + (N-S.Lp) * FMath::Exp(-Z * 108) * .15) + Glocke(0, 1250, 43) * .12; if (Z > .19) S.Z=-1; break; }
            case EKzTon::TrainPerfekt: { S.Ph += (108 + 122 * FMath::Exp(-Z * 46)) * Dt; S.Lp += (N - S.Lp) * .32f; X = FMath::Min(1.0, Z * 650) * (FMath::Sin(Tau * S.Ph) * FMath::Exp(-Z * 19) * .41 + (N-S.Lp) * FMath::Exp(-Z * 95) * .17) + Glocke(0, 1730, 29) * .15 + Glocke(.022, 2350, 34) * .065; if (Z > .27) S.Z=-1; break; }
            case EKzTon::Klick: X = Glocke(0, 880 * H, 60) * .16; if (Z > .15) S.Z = -1; break;
			default: X = (Glocke(0, 196, 18) + Glocke(.08, 165, 16)) * .22; if (Z > .5) S.Z = -1; break;
			}
			const float V = (float)X * S.T.Laut * GE; L += V * (1 - S.Pan); Re += V * (1 + S.Pan); Send += V * E;
		}
		if (GM > .001f || ZM > 0)
		{
			Uhr += Dt; const double Takt = Uhr * 76 / 60; const int64 Sch = (int64)(Takt * 2); const int32 Ak = (int32)(Sch / 16) % 4, Grund = 50 + (Tonart.load() * 5) % 12;
			if (Sch != Schritt)
			{
				Schritt = Sch; const float W = Zufall() * .5f + .5f; const int32 Teil = (int32)(Sch / 64) % 4;
				if (W < (Sch % 2 ? .28f : .6f) * (Teil == 3 ? .45f : 1)) { Lage = FMath::Clamp(Lage + (int32)FMath::RoundToInt(Zufall() * 2.4f), 0, 7); FZupf& Q = Zu[NaechsterZupf++ % 10]; Q.Z = 0; Q.Ph = 0; Q.F = Hz(Grund + 12 + Dur[Lage]); Q.V = .5f + .3f * W; Q.Pan = Zufall() * .5f; }
				if (Sch % 8 == 0) { FZupf& Q = Zu[NaechsterZupf++ % 10]; Q.Z = 0; Q.Ph = 0; Q.F = Hz(Grund - 12 + Akk[Ak][0]); Q.V = .9f; Q.Pan = 0; }
			}
			double P[2] = {}; const double Im = FMath::Fmod(Takt * 2, 16.0) / 16, Hu = FMath::Min(1.0, FMath::Min(Im * 8, (1 - Im) * 10));
			for (int32 K = 0; K < 8; ++K) { Pad[K] = FMath::Frac(Pad[K] + Hz(Grund + Akk[Ak][K / 2]) * (K & 1 ? 1.003 : .998) * Dt); P[K & 1] += (1 - 4 * FMath::Abs(Pad[K] - .5)) * Hu; }
			for (int32 K = 0; K < 2; ++K) PadLp[K] += ((float)P[K] * .035f - PadLp[K]) * .05f;
			float Ml = PadLp[0], Mr = PadLp[1];
			for (FZupf& Q : Zu) { if (Q.Z > 3) continue; Q.Z += Dt; Q.Ph += Q.F * Dt; const float V = (float)((FMath::Sin(Tau * Q.Ph) + .35 * FMath::Sin(Tau * Q.Ph * 3) * FMath::Exp(-Q.Z * 7)) * FMath::Exp(-Q.Z * 2.6) * FMath::Min(1.0, Q.Z * 200)) * Q.V * .10f; Ml += V * (1 - Q.Pan); Mr += V * (1 + Q.Pan); }
			L += Ml * GM; Re += Mr * GM; Send += (Ml + Mr) * .35f * GM;
		}
		float& El = Echo[Ei * 2], & Er = Echo[Ei * 2 + 1]; const float Al = El, Ar = Er; El = Send + Ar * .42f; Er = Al * .55f; if (++Ei >= Echo.Num() / 2) Ei = 0; L += Al * .5f; Re += Ar * .5f;
		Out[I * 2] = FMath::Tanh(L * 1.1f) * .85f; Out[I * 2 + 1] = FMath::Tanh(Re * 1.1f) * .85f;
	}
}
