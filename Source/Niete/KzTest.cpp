#include "KzLogik.h"
#include "KzTurm.h"
#include "KzKlang.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#if WITH_DEV_AUTOMATION_TESTS
#define KZTEST(K, N) IMPLEMENT_SIMPLE_AUTOMATION_TEST(K, N, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
KZTEST(FKzZahlTest, "Niete.Zahlen") bool FKzZahlTest::RunTest(const FString&)
{
	using namespace Kz; TestEqual("Punkte", De(1234567, 0), FString(TEXT("1.234.567"))); TestEqual("Komma", Fmt(FKzZahl(2.5), true), FString(TEXT("2,5"))); TestEqual("Mio", Fmt(FKzZahl(1.5, 6)), FString(TEXT("1,50 Mio"))); TestEqual("Gross", Fmt(FKzZahl(3, 100)), FString(TEXT("3,00e100")));
	TestTrue("Summe", FMath::IsNearlyEqual((FKzZahl(999) + FKzZahl(1)).Num(), 1000.0, 1e-6)); TestTrue("Minus", (FKzZahl(5) - FKzZahl(7)).M == 0); TestTrue("Vergleich", FKzZahl(1, 5) >= FKzZahl(9, 4)); TestEqual("Laenge", Laenge(Kz::Ding(13).L), FString(TEXT("330 m"))); TestEqual("Eisen", WareText(0, FKzZahl(18038)), FString(TEXT("7.305 t"))); return true;
}
KZTEST(FKzTurmTest, "Niete.Turm") bool FKzTurmTest::RunTest(const FString&)
{
	const FKzTurm& T = FKzTurm::Get(); UE_LOG(LogTemp, Display, TEXT("KZTURM %d Teile, Hoehe %.1f"), T.Teile.Num(), T.Gipfel.Last()); TestTrue("Hoehe", FMath::IsNearlyEqual(T.Gipfel.Last(), FKzTurm::H, 1.f)); int32 S = 0; for (const FKzTeil& Q : T.Teile) { TestTrue("Reihenfolge", Q.Abschnitt >= S); S = Q.Abschnitt; }
	for (int32 I = 0; I < 10; ++I) UE_LOG(LogTemp, Display, TEXT("KZTURM %s bis %.3f"), Kz::AbschnittName[I], T.Grenze[I]); return true;
}
KZTEST(FKzStandTest, "Niete.Endlos") bool FKzStandTest::RunTest(const FString&)
{
	{ // Fabrik: Wege, Fluss, Speichern, Rueckgabe
		using namespace Kz; FKzStand F; F.Geld = FKzZahl(1e6); F.Teile = FKzZahl(100); F.Netz(); const FKzZahl G0 = F.Geld; const int32 Of = 21 * BX + 19, Pr = 13 * BX + 12; TestTrue("Ofen", F.BaueM(WOfen, Of)); TestTrue("Presse", F.BaueM(WNiete, Pr)); TestFalse("Doppelt", F.BaueM(WPlatte, Pr + 1)); TestFalse("Bohrer nur auf Ader", F.BaueM(WErz, 10 * BX + 5)); TestTrue("Bohrer", F.BaueM(WErz, 4 * BX + 27) && F.BaueM(WKohle, 38 * BX + 27));
		TestTrue("Baender", F.BaueBand(4 * BX + 27, Of) && F.BaueBand(38 * BX + 27, Of) && F.BaueBand(Of, Pr) && F.BaueBand(Pr, 21 * BX + 2)); TestEqual("Linien", F.Linien.Num(), 4); for (int32 I = 0; I < 1200; ++I) F.Fliess(.25); TestTrue("Nieten am Platz", F.Masch[0].Ein[1].M > 0); FKzStand Q; TestTrue("Fabrik laden", F.Laden(F.Packen())); TestEqual("Linien nach Laden", F.Linien.Num(), 4);
		while (F.Masch.Num() > 1) F.Reiss(F.Masch[1].Y * BX + F.Masch[1].X); for (int32 I = 0; I < BX * BY; ++I) if (F.Band[I]) F.Reiss(I); TestTrue("Geld zurueck", FMath::Abs(F.Geld.Num() - G0.Num()) < 1); FKzStand P; P.Geld = FKzZahl(1e9); P.Teile = FKzZahl(100); int32 N = 0; while (P.NachPlan() && ++N < 20) {} FKzZahl X; TestEqual("Bauplan fertig", P.PlanNaechstes(X), -1); const FKzZahl T0 = P.Teile; P.bKranFrei = true; for (int32 I = 0; I < 14400; ++I) P.Fliess(.25); UE_LOG(LogTemp, Display, TEXT("KZBALANCE Muster %d Schritte, %s Bauteile pro s"), N, *Fmt((P.Teile - T0) * (1 / 3600.), true)); TestTrue("Muster laeuft", (P.Teile - T0).Num() > 1);
	}
	{ // Mine: 500 Meter tiefer Schacht, Rand bleibt stehen, Speichern
		FKzStand M; M.GartenNeu(5); int32 N = 0; while (N < 20000 && M.Grabe(1, 0)) ++N; int32 We = 0; for (uint16 Q : M.Tief) We += Q > 2000; UE_LOG(LogTemp, Display, TEXT("KZBALANCE min Schacht %.1f m nach %d Schaufeln, %d Felder tief, Rand %.2f, Knollen %d"), M.GartenZ(1, 0), N, We, M.GartenZ(6, 0), M.Knollen.Num()); TestTrue("500 m", M.GartenZ(1, 0) < -499); TestTrue("Weit genug", We >= 25 && We < 60); TestTrue("Rand steht", M.GartenZ(6, 0) > -1); TestTrue("Wand abtragen", M.Grabe(3, 0, 5000) && M.GartenZ(3, 0) < -240);
		for (const FKzKnolle& K : M.Knollen) TestTrue("Schwebt nicht", K.N <= 0 || M.GartenZ(K.X, K.Y) > K.Z - 1); FKzStand A; TestTrue("Garten laedt", A.Laden(M.Packen())); TestTrue("Garten gleich", !FMemory::Memcmp(A.Tief, M.Tief, sizeof(M.Tief))); FKzStand C; C.GartenNeu(5); TestTrue("Unberuehrt", C.GartenZ(1, 0) == 0);
	}
	{ // alte Spielstaende aus der festen Fabrik bekommen die Musterfabrik geschenkt
		for (const TCHAR* Da : { TEXT("Spielstaende/Turm1.txt"), TEXT("Turm12_Kopie.txt") }) if (FString Tx; FFileHelper::LoadFileToString(Tx, *(FPaths::ProjectSavedDir() / Da))) { FKzStand A; const bool b = A.Laden(Tx); TestTrue("Alter Stand laedt", b); for (int32 I = 0; b && I < 400; ++I) A.Fliess(.25); UE_LOG(LogTemp, Display, TEXT("KZBALANCE Alter Stand: Turm %d, Teile %s, Werke %d %d %d %d %d, Maschinen %d, Linien %d, Fluss %s"), A.Turm, *Kz::Fmt(A.Teile), A.L[0], A.L[1], A.L[2], A.L[3], A.L[4], A.Masch.Num(), A.Linien.Num(), *Kz::Fmt(A.Fluss(), true)); }
	}
	{ FKzStand O, N; O.Netz(); for (int32 I = 0; I < 5; ++I) O.L[I] = 5 + I; O.Masch.Reset(); O.Teile = FKzZahl(300); TestTrue("Fassung 1.0 laedt", N.Laden(O.Packen())); FKzZahl X; TestEqual("Fabrik geschenkt", N.PlanNaechstes(X), -1); TestEqual("Stufe bleibt", N.L[2], 7); }
	FKzStand S; double T = 0; S.Baum[Kz::BAuto] = 1; double Naechst = 600; int32 Alt = 0; double Zul = 0, Zt_ = 0; int32 Fahrten = 0; S.bKranFrei = true;
	while (T < 6.5 * 3600) // sechs Stunden Spielzeit mit Vorarbeiter und fleissiger Hand
	{
		for (int32 I = 0; I < 2; ++I) S.Tick(.25); T += .5; static double Hz = 0; Hz += .5 * (S.Turm < 1 ? .72 : .3) * S.Tempo() / Kz::Zeug[0].Takt; const int32 N = (int32)Hz; Hz -= N; if (Zt_ > 0) { if ((Zt_ -= .5) <= 0) { ++Fahrten; const FKzZahl K = S.AutoMax(); S.Lager[4] = S.Lager[4] + K * (2 / 3.); S.Lager[5] = S.Lager[5] + K * (1 / 3.); } } else for (int32 I = 0; I < N; ++I) { const int32 V = S.Vorschlag(); if (V < 5) S.Handgriff(V); else if (Zt_ <= 0) Zt_ = 75 + FMath::Min(500., 5.3 * Fahrten) / 22 + (FMath::Pow(10., S.AutoMax().Log() - S.HackKraft().Log()) * 1.15 * Kz::Zeug[0].Takt + 30 + 48 * FMath::Pow(1.4, (double)S.Ger[Kz::GAuto])) / S.Tempo(); } if (FMath::Fmod(T, 1.) == 0) S.Polier(); while (S.Wahl.Num()) S.NimmKarte(0);
		{ static int32 Mz = 0; if (S.Turm == 0 && S.Masch.Num() != Mz) { Mz = S.Masch.Num(); UE_LOG(LogTemp, Display, TEXT("KZBALANCE %d Maschinen nach %.1f min, %s Teile"), Mz - 1, T / 60, *Kz::Fmt(S.Teile)); } }
		if (S.Turm == 0 && FMath::Fmod(T, 600.) == 0) UE_LOG(LogTemp, Display, TEXT("KZBALANCE min %.0f Fahrten %d Teile %s Francs %s Werke %d %d %d %d %d %d %d Geraete %d Fluss %.4f"), T / 60, Fahrten, *Kz::Fmt(S.Teile, true), *Kz::Fmt(S.Geld), S.L[0], S.L[1], S.L[2], S.L[3], S.L[4], S.L[5], S.L[6], S.Ger[0] + S.Ger[1] + S.Ger[2] + S.Ger[3] + S.Ger[4] + S.Ger[5] + S.Ger[6], S.Fluss().Num()); if (S.Turm > Alt) { if (Alt < 12) UE_LOG(LogTemp, Display, TEXT("KZBALANCE Turm %d nach %.1f min (%.1f) Werke %d %d %d %d %d Bohrer %d %d"), S.Turm, T / 60, (T - Zul) / 60, S.L[0], S.L[1], S.L[2], S.L[3], S.L[4], S.L[5], S.L[6]); if (Alt == 0) TestTrue("Erster Turm 3 bis 4,5 Stunden", T > 2.8 * 3600 && T < 4.5 * 3600); Alt = S.Turm; Zul = T; }
	}
	TestTrue("Mehrere Tuerme", S.Turm >= 5); FKzStand A; TestTrue("Laden", A.Laden(S.Packen())); TestEqual("Gleich", A.Packen(), S.Packen()); FString K = S.Packen(); K[20] = 'x'; TestFalse("Kaputt erkannt", A.Laden(K)); double Zt; FKzZahl X; const int32 V = S.Turm; TestTrue("Abwesend", S.Abwesend(1e6, Zt, X)); UE_LOG(LogTemp, Display, TEXT("KZBALANCE abwesend %s, Tuerme %d auf %d"), *Kz::Zeit(Zt), V, S.Turm);
	const double M = S.MedGewinn(); TestTrue("Ausstellung", S.Ausstellung() && S.Med == M && S.Turm == 0); FKzStand G; G.Turm = 5000; G.bKranFrei = true; { const int32 Q[7] = { 300000, 300000, 300000, 300000, 300000, 300000, 300000 }; G.MusterAus(Q); } G.Geld = FKzZahl(1, 15000); for (int32 I = 0; I < 200; ++I) { G.Tick(.25); G.Polier(); G.Handgriff(G.Vorschlag()); } TestTrue("Riesenzahlen", FMath::IsFinite(G.Geld.M) && FMath::IsFinite(G.Geld.E) && G.Teile.M >= 0); UE_LOG(LogTemp, Display, TEXT("KZBALANCE Riese %s %s"), *Kz::Fmt(G.Geld), *Kz::Laenge(G.Rekord)); return true;
}
KZTEST(FKzKlangTest, "Niete.Klang") bool FKzKlangTest::RunTest(const FString&)
{
	UKzKlang* K = NewObject<UKzKlang>(); TArray<float> B; B.SetNumZeroed(2 * 4800); float Sp = 0; double Q = 0; bool bOk = true; for (int32 I = 0; I < 200; ++I) { if (I % 5 == 0) K->Spiele((EKzTon)(I / 5 % 8)); K->Rechne(B.GetData(), 4800, 48000); for (float X : B) { bOk &= FMath::IsFinite(X); Sp = FMath::Max(Sp, FMath::Abs(X)); Q += X * X; } }
	UE_LOG(LogTemp, Display, TEXT("KZKLANG Spitze %.2f Mittel %.3f"), Sp, FMath::Sqrt(Q / (200 * 9600))); TestTrue("Klang gueltig", bOk && Sp > .05f && Sp <= .9f); return true;
}
#endif
