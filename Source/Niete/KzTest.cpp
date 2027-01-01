#include "KzLogik.h"
#include "KzTurm.h"
#include "KzWelt.h"
#include "KzKlang.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#if WITH_DEV_AUTOMATION_TESTS
#define KZTEST(K, N) IMPLEMENT_SIMPLE_AUTOMATION_TEST(K, N, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
KZTEST(FKzZahlTest, "Niete.Zahlen") bool FKzZahlTest::RunTest(const FString&)
{
	using namespace Kz; TestEqual("Punkte", De(1234567, 0), FString(TEXT("1.234.567"))); TestEqual("Komma", Fmt(FKzZahl(2.5), true), FString(TEXT("2,5"))); TestEqual("Mio", Fmt(FKzZahl(1.5, 6)), FString(TEXT("1,50 Mio"))); TestEqual("Gross", Fmt(FKzZahl(3, 100)), FString(TEXT("3,00e100")));
	TestTrue("Summe", FMath::IsNearlyEqual((FKzZahl(999) + FKzZahl(1)).Num(), 1000.0, 1e-6)); TestTrue("Minus", (FKzZahl(5) - FKzZahl(7)).M == 0); TestTrue("Vergleich", FKzZahl(1, 5) >= FKzZahl(9, 4)); TestEqual("Laenge", Laenge(Kz::Ding(13).L), FString(TEXT("330 m"))); TestEqual("Eisen", WareText(0, FKzZahl(18038)), FString(TEXT("7.305 t"))); return true;
}
KZTEST(FKzSavePrecisionTest, "Niete.SavePrecision") bool FKzSavePrecisionTest::RunTest(const FString&)
{
 using namespace Kz; FKzStand A; A.Netz(); FKzMaschine M; M.T=WOfen; M.X=19; M.Y=21; M.L=1;
 M.Wert=FKzZahl(1.23456789012345,8); M.Aus=FKzZahl(9.87654321098765,5); for(int32 I=0;I<6;++I)M.Ein[I]=FKzZahl(1.98765432123456,I-3); A.Masch.Add(M); A.Netz();
 A.KorbSicherung[0]=FKzZahl(4.56789123456,-2);A.KorbSicherung[1]=FKzZahl(6.78901234567,-3);FKzStand B;
 auto Same=[](const FKzZahl& X,const FKzZahl& Y){return X.M==Y.M&&X.E==Y.E;};
 TestTrue("Exact round trip",B.Laden(A.Packen())); if(B.Masch.Num()!=2)return false;
 TestTrue("Refund precision",Same(M.Wert,B.Masch[1].Wert));TestTrue("Machine output precision",Same(M.Aus,B.Masch[1].Aus));for(int32 I=0;I<6;++I)TestTrue("Machine input precision",Same(M.Ein[I],B.Masch[1].Ein[I]));
 TestTrue("Personal ore",Same(A.KorbSicherung[0],B.KorbSicherung[0]));TestTrue("Personal coal",Same(A.KorbSicherung[1],B.KorbSicherung[1]));
 A.KorbSicherung[0]=A.KorbSicherung[1]=FKzZahl();const FString Legacy=A.Packen();TestFalse("Empty legacy basket key absent",Legacy.Contains(TEXT("\nKorb ")));TestTrue("Absent key remains loadable",B.Laden(Legacy));TestTrue("Absent key means empty basket",B.KorbSicherung[0].M==0&&B.KorbSicherung[1].M==0);
 return true;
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
		{ FKzStand A, Z; A.GartenNeu(5); Z.GartenNeu(5); Z.Geld = FKzZahl(1e30); for (int32 G : { Kz::GSchaufel, Kz::GHacke }) { for (int32 I = 0; I < Kz::GrabStufen; ++I) TestTrue("Stufe kaufen", Z.KaufeGeraet(G)); TestFalse("Mehr Stufen gibt es nicht", Z.KaufeGeraet(G)); } A.Grabe(1, 0); Z.Grabe(1, 0); TestTrue("Bessere Schaufel graebt tiefer", Z.GartenZ(1, 0) < A.GartenZ(1, 0) * 1.8f); TestTrue("Bessere Hacke holt mehr", Z.HackKraft() >= A.HackKraft() * 3); TestTrue("Korb waechst", Z.KorbMax() >= A.KorbMax() * 2.5); TestTrue("Ente bleibt gleich", Z.AutoMax() >= A.AutoMax() * .999 && A.AutoMax() >= Z.AutoMax() * .999); FKzStand Q; TestTrue("Speichern", Q.Laden(Z.Packen()) && Q.Ger[Kz::GSchaufel] == 4 && Q.Ger[Kz::GHacke] == 4); }
		FKzStand M; M.GartenNeu(5); int32 N = 0; while (N < 20000 && M.Grabe(1, 0)) ++N; int32 We = 0; for (uint16 Q : M.Tief) We += Q > 2000; UE_LOG(LogTemp, Display, TEXT("KZBALANCE min Schacht %.1f m nach %d Schaufeln, %d Felder tief, Rand %.2f, Knollen %d"), M.GartenZ(1, 0), N, We, M.GartenZ(6, 0), M.Knollen.Num()); TestTrue("500 m", M.GartenZ(1, 0) < -499); TestTrue("Weit genug", We >= 25 && We < 60); TestTrue("Rand steht", M.GartenZ(6, 0) > -1); TestTrue("Wand lokal abtragen", M.Grabe(3, 0, 5000) && !M.MineSolid(3,0,-250));
		for (const FKzKnolle& K : M.Knollen) TestTrue("Schwebt nicht", K.N <= 0 || M.GartenZ(K.X, K.Y) > K.Z - 1); FKzStand A; TestTrue("Garten laedt", A.Laden(M.Packen())); TestTrue("Garten gleich", !FMemory::Memcmp(A.Tief, M.Tief, sizeof(M.Tief))); FKzStand C; C.GartenNeu(5); TestTrue("Unberuehrt", C.GartenZ(1, 0) == 0);
	}
	{ // alte Spielstaende aus der festen Fabrik bekommen die Musterfabrik geschenkt
		for (const TCHAR* Da : { TEXT("Spielstaende/Turm1.txt"), TEXT("Turm12_Kopie.txt") }) if (FString Tx; FFileHelper::LoadFileToString(Tx, *(FPaths::ProjectSavedDir() / Da))) { FKzStand A; const bool b = A.Laden(Tx); TestTrue("Alter Stand laedt", b); for (int32 I = 0; b && I < 400; ++I) A.Fliess(.25); UE_LOG(LogTemp, Display, TEXT("KZBALANCE Alter Stand: Turm %d, Teile %s, Werke %d %d %d %d %d, Maschinen %d, Linien %d, Fluss %s"), A.Turm, *Kz::Fmt(A.Teile), A.L[0], A.L[1], A.L[2], A.L[3], A.L[4], A.Masch.Num(), A.Linien.Num(), *Kz::Fmt(A.Fluss(), true)); }
	}
	{ FKzStand O, N; O.Netz(); for (int32 I = 0; I < 5; ++I) O.L[I] = 5 + I; O.Masch.Reset(); O.Teile = FKzZahl(300); TestTrue("Fassung 1.0 laedt", N.Laden(O.Packen())); FKzZahl X; TestEqual("Fabrik geschenkt", N.PlanNaechstes(X), -1); TestEqual("Stufe bleibt", N.L[2], 7); }
	FKzStand S; double T = 0; S.Baum[Kz::BAuto] = 1; double Naechst = 600; int32 Alt = 0; double Zul = 0, Zt_ = 0; int32 Fahrten = 0; S.bKranFrei = true;
	while (T < 6.5 * 3600) // sechs Stunden Spielzeit mit Vorarbeiter und fleissiger Hand
	{
		for (int32 I = 0; I < 2; ++I) S.Tick(.25); T += .5; static double Hz = 0; Hz += .5 * (S.Turm < 1 ? .72 : .3) * S.HandTempo() / Kz::Zeug[0].Takt; const int32 N = (int32)Hz; Hz -= N; if (Zt_ > 0) { if ((Zt_ -= .5) <= 0) { ++Fahrten; const FKzZahl K = S.AutoMax(); S.Lager[4] = S.Lager[4] + K * (2 / 3.); S.Lager[5] = S.Lager[5] + K * (1 / 3.); } } else for (int32 I = 0; I < N; ++I) { const int32 V = S.Vorschlag(); if (V < 5) S.Handgriff(V); else if (Zt_ <= 0) Zt_ = 75 + FMath::Min(500., 5.3 * Fahrten) / 22 + (FMath::Pow(10., S.AutoMax().Log() - S.HackKraft().Log()) * 1.1 + 50 + 48 * FMath::Pow(1.4, (double)S.Ger[Kz::GAuto])) / S.Tempo(); } if (FMath::Fmod(T, 1.) == 0) S.Polier(); while (S.Wahl.Num()) S.NimmKarte(0);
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
KZTEST(FKzPatch1181Test, "Niete.Patch1181") bool FKzPatch1181Test::RunTest(const FString&)
{
 using namespace Kz;
 auto Close=[](double A,double B){return FMath::Abs(A-B)<1e-6;};
 TestTrue("Only assembly rivet requirement halves",Bedarf(WMontage,1)==.5&&Bedarf(WMontage,2)==1&&Bedarf(WMontage,3)==1&&Bedarf(WNiete,0)==.105);
 TestEqual("70 actual rivets",WareText(1,FKzZahl(.5)),FString(TEXT("70")));
 for(int32 Late=0;Late<2;++Late){
  FKzStand H;H.Netz();H.bKranFrei=true;H.Teile=Late?H.Soll()*.7:FKzZahl();H.Gesetzt=H.KranFertig();
  for(int32 K=1;K<4;++K)H.Lager[K]=FKzZahl(2);
  FKzStand Loaded;TestTrue("Existing inventory and progress survive save roundtrip",Loaded.Laden(H.Packen())&&Close(Loaded.Teile.Num(),H.Teile.Num())&&Close(Loaded.Lager[1].Num(),2)&&Loaded.Gesetzt==H.Gesetzt);
  FKzZahl Old=Loaded.Teile;const FKzZahl X=Loaded.Arbeite(WMontage,FKzZahl(.2));UE_LOG(LogTemp,Display,TEXT("KZ1181 late=%d installed=%d auto=%d delta=%.9f made=%.9f used=%.9f/%.9f/%.9f"),Late,Loaded.Gesetzt,Loaded.KranAuto(),(Loaded.Teile-Old).Num(),X.Num(),2-(Loaded.Lager[1]+Loaded.Masch[0].Ein[1]).Num(),2-(Loaded.Lager[2]+Loaded.Masch[0].Ein[2]).Num(),2-(Loaded.Lager[3]+Loaded.Masch[0].Ein[3]).Num());
  TestTrue("Manual assembly consumes exact 70:2:1 ratio",X.M>0&&Close((Loaded.Teile-Old).Num(),X.Num())&&Close(2-(Loaded.Lager[1]+Loaded.Masch[0].Ein[1]).Num(),X.Num()*.5)&&Close(2-(Loaded.Lager[2]+Loaded.Masch[0].Ein[2]).Num(),X.Num())&&Close(2-(Loaded.Lager[3]+Loaded.Masch[0].Ein[3]).Num(),X.Num()));
  FKzStand F=H;F.Masch[0].L=1;F.L[WMontage]=1;for(int32 K=1;K<4;++K)F.Masch[0].Ein[K]=FKzZahl(2);
  const FKzZahl Start=F.Teile;for(int32 I=0;I<20;++I)F.Fliess(.1);
  const double Made=(F.Teile-Start).Num();
  TestTrue("Factory assembly consumes exact 70:2:1 ratio",Made>0&&Close(2-F.Masch[0].Ein[1].Num(),Made*.5)&&Close(2-F.Masch[0].Ein[2].Num(),Made)&&Close(2-F.Masch[0].Ein[3].Num(),Made));
 }
 double Peak[2]={},Rms[2]={};TArray<float> B; B.SetNumZeroed(38400);
 for(int32 I=0;I<2;++I){UKzKlang* K=NewObject<UKzKlang>();K->Musik=0;K->Effekte=1;for(int32 J=0;J<10;++J)K->Rechne(B.GetData(),4800,48000);K->Spiele(I?EKzTon::TrainPerfekt:EKzTon::TrainGut);K->Rechne(B.GetData(),19200,48000);double Tail=0;bool Finite=true;for(int32 J=0;J<B.Num();++J){double V=B[J];Finite&=FMath::IsFinite(V);Peak[I]=FMath::Max(Peak[I],FMath::Abs(V));Rms[I]+=V*V;if(J>28800)Tail+=V*V;}TestTrue("Training cue short, finite, audible and below clipping",Finite&&Peak[I]>.1&&Peak[I]<.85&&Tail<1.e-6);Rms[I]=FMath::Sqrt(Rms[I]/B.Num());}
 TestTrue("Perfect cue has greater energy",Rms[1]>Rms[0]*1.05);
 UE_LOG(LogTemp,Display,TEXT("KZ1181 good peak %.3f rms %.4f perfect peak %.3f rms %.4f"),Peak[0],Rms[0],Peak[1],Rms[1]);return true;
}
KZTEST(FKzAusbauTest, "Niete.Ausbau") bool FKzAusbauTest::RunTest(const FString&)
{
 using namespace Kz; FKzStand S; S.Geld=FKzZahl(1e12); S.Netz(); S.GartenNeu(7);
 TestEqual("Skill nodes match persistent IDs", Skills.Num(),(int32)SkillCount); TestFalse("prerequisite blocks tool",S.SkillKaufbar(SKTool2)); TestTrue("tool unlocked",S.SkillKaufen(SKTool1)); TestTrue("tool saved in inventory",(S.Zeug & 2)!=0); TestTrue("next tool available",S.SkillKaufbar(SKTool2));
 TestTrue("legacy improvement integrated into tree",S.SkillKaufen(SKVerbHand));TestEqual("legacy boost level",S.Up[VHand],1); TestFalse("training cannot be bought",S.SkillKaufen(SKStrength)); TestEqual("partial training XP",S.TrainXPAdd(0,10),0); TestEqual("XP saved before ranking",S.TrainXP[0],10); const double W=S.GehTempo(),H=S.HandTempo(); TestTrue("strength gained",S.TrainGain(0)); TestTrue("strength improves work",S.HandTempo()>H); TestEqual("strength does not change walking",S.GehTempo(),W); const double H2=S.HandTempo(); TestTrue("speed gained",S.TrainGain(1)); TestTrue("treadmill improves walking",S.GehTempo()>W); TestEqual("running does not change item use",S.HandTempo(),H2); for(int32 I=1;I<25;++I)S.TrainGain(0); TestFalse("training cap",S.TrainGain(0));
 const double B=S.KorbMax().Num(), V=S.AutoMax().Num(); TestTrue("backpack purchased",S.SkillKaufen(SKBag)); TestTrue("backpack raises carrying capacity",S.KorbMax().Num()>B*1.3); TestTrue("van independent",FMath::IsNearlyEqual(S.AutoMax().Num(),V,1e-5));
 S.Ger[GLampe]=2;TestTrue("lamp can be placed",S.LampeSetzen(FVector(100,0,0)));TestFalse("duplicate lamp blocked",S.LampeSetzen(FVector(100.1,0,0)));TestTrue("another lamp",S.LampeSetzen(FVector(103,0,0)));TestFalse("lamp limit",S.LampeSetzen(FVector(106,0,0)));
 S.Ger[GFrachtLift]=1;const int32 FC=S.MineColumn(.24f,.24f),FW=FKzStand::MineWidthCells;for(int32 J=-4;J<=4;++J)for(int32 I=-4;I<=4;++I)S.MineAir.Add(FC+J*FW+I,{FIntPoint(0,8)});const FVector P=AKzWelt::MineO()+FVector(.24,.24,-4); FKzZahl Korb[2]={S.KorbMax()*.25,S.KorbMax()*.25};const double Last=(Korb[0]+Korb[1]).Num(); TestTrue("empty cage requested",S.FrachtRufen(P));S.FrachtTick(S.FrachtDauer+1);TestTrue("freight load at arrived cage",S.FrachtLaden(Korb,P).M>0);TestTrue("basket transferred",(Korb[0]+Korb[1]).Num()<1e-8);TestTrue("cage in motion",S.FrachtRest>0);
 FKzStand T;TestTrue("new state saves",T.Laden(S.Packen()));TestEqual("training persists",T.Train[0],25);TestEqual("backpack persists",T.Ger[GRucksack],1);TestEqual("lights persist",T.MinenLampen.Num(),2);TestTrue("cargo persists",FMath::IsNearlyEqual((T.Fracht[0]+T.Fracht[1]).Num(),Last,1e-6));TestTrue("flight time persists",T.FrachtRest>0);AKzWelt::WagenZurueck();T.bFrachtAutoMine=true;T.Fuhre[1][0]=T.AutoMax();T.FrachtTick(T.FrachtDauer+1);TestTrue("full van leaves cargo safe",FMath::IsNearlyEqual((T.Fracht[0]+T.Fracht[1]).Num(),Last,1e-6));T.Fuhre[1][0]=FKzZahl();T.FrachtEntladen();TestTrue("cargo unloaded without loss",FMath::IsNearlyEqual((T.Fuhre[1][0]+T.Fuhre[1][1]+T.Fracht[0]+T.Fracht[1]).Num(),Last,1e-6));
 return true;
}
KZTEST(FKzMineAutomationTest, "Niete.MineAutomation") bool FKzMineAutomationTest::RunTest(const FString&)
{
	using namespace Kz;
	FKzStand A; A.Geld=FKzZahl(1e9); A.GartenNeu(4); A.Netz();
	TestFalse("Workers require mine progression",A.SkillKaufbar(SKMineWorkers));
	TestTrue("Basic shovel radius perk",A.SkillKaufen(SKShovelRadius));
	TestTrue("Basic shovel speed perk",A.SkillKaufen(SKShovelSpeed));
	TestTrue("Radius increases",A.MineDigRadius()>1); TestTrue("Dig cadence improves",A.MineDigTempo()>1);
	FKzStand Narrow, Wide; Narrow.GartenNeu(4);Wide.GartenNeu(4);Wide.SkillRanks[SKShovelRadius]=5;
	Narrow.Grabe(0,0); Wide.Grabe(0,0); int32 N=0,W=0;
	for(int32 I=0;I<GN*GN;++I){N+=Narrow.Tief[I]>0;W+=Wide.Tief[I]>0;}
	TestTrue("Wider shovel affects more cells",W>N);
	TestTrue("Shovel progresses",A.SkillKaufen(SKShovel));TestTrue("Pickaxe progresses",A.SkillKaufen(SKPick));TestTrue("Ore perk unlocks crew",A.SkillKaufen(SKOre));TestTrue("Hire one worker",A.SkillKaufen(SKMineWorkers));
	// Expose the first ore deposit, letting the real worker target it.
	for(int32 I=0;I<30&&!A.Frei(A.Knollen[0]);++I)A.Grabe(A.Knollen[0].X,A.Knollen[0].Y);
	const int32 Target=A.MineWorkerTarget(0);
	TestTrue("Worker target present",A.Knollen.IsValidIndex(Target)); if(!A.Knollen.IsValidIndex(Target))return false;
	const int32 Chunks=A.Knollen[Target].N;const double Before=A.GartenRest();
	A.MineAutomationTick(2.5f);
	TestTrue("Worker consumes actual chunk",A.Knollen[Target].N<Chunks);
	TestTrue("Deposit remaining decreases",A.GartenRest()<Before);
	TestTrue("Ore delivered to pickup",A.Fuhre[1][0].M>0||A.Fuhre[1][1].M>0);
	FKzStand B=A;B.SkillRanks[SKMineBlast]=2; const float Rest=A.GartenRest();A.MineAutomationTick(2.5f);B.MineAutomationTick(2.5f);
	TestTrue("Burst upgrade mines more actual chunks",B.GartenRest()<A.GartenRest()&&A.GartenRest()<Rest);
	FKzStand Guest=B;Guest.bSpiegel=true; const FString Snap=Guest.Packen();Guest.MineAutomationTick(10);TestEqual("Client does not simulate mining",Guest.Packen(),Snap);
	FKzStand Full=B;Full.Fuhre[1][0]=Full.AutoMax();Full.Fuhre[1][1]=FKzZahl();const float FullRest=Full.GartenRest();Full.MineAutomationTick(10);TestEqual("Full pickup blocks mining",Full.GartenRest(),FullRest);
	FKzStand H=B; H.SkillRanks[SKMineHaul]=1;H.SkillRanks[SKMineWorkers]=0;H.MineAutomationTick(3); // no crew means no automation
	TestEqual("Disabled automation leaves mine stock intact",H.Fuhre[1][0].Num(),B.Fuhre[1][0].Num());
	H.SkillRanks[SKMineWorkers]=1;const double Total=(H.Fuhre[1][0]+H.Fuhre[1][1]+H.Lager[4]+H.Lager[5]).Num();
	H.MineWorkClock=-10;H.MineAutomationTick(3);
	TestTrue("Auto haul actually fills central stock",H.Lager[4].M>0||H.Lager[5].M>0);
	TestTrue("Auto haul preserves material",FMath::IsNearlyEqual((H.Fuhre[1][0]+H.Fuhre[1][1]+H.Lager[4]+H.Lager[5]).Num(),Total,1e-6));
	FKzStand Save;TestTrue("Crew save loads",Save.Laden(H.Packen()));TestEqual("Crew rank persists",Save.SkillLevel(SKMineWorkers),1);TestEqual("Haul rank persists",Save.SkillLevel(SKMineHaul),1);TestEqual("Remaining deposit persists",Save.GartenRest(),H.GartenRest());
	return true;
}
KZTEST(FKzVoxelMineTest, "Niete.VoxelMine") bool FKzVoxelMineTest::RunTest(const FString&)
{
	using namespace Kz;FKzStand S;S.GartenNeu(4);S.Netz();
	TestTrue("Virgin ground solid",S.MineSolid(0,0,-4));
	// Open a vertical entry shaft; advance a horizontal gallery at its bottom.
	for(int32 I=0;I<40;++I)S.Grabe(0,0);
	const float Floor=S.GartenZ(0,0);
	TestTrue("Entry shaft deep enough",Floor< -5.f);
	const float Z=FMath::Max(-20.f,Floor+1.05f);
	for(float X=.5f;X<=5.f;X+=.4f){S.MineCarve(X,0,Z);S.MineCarve(X,0,Z-.4f);S.MineCarve(X,0,Z+.4f);}
	TestTrue("Voxel mode",S.MineVoxelMode());
	TestFalse("Tunnel center becomes real air",S.MineSolid(4,0,Z));
	TestTrue("Undisturbed roof remains solid",S.MineSolid(4,0,Z+2));
	TestTrue("Surface above tunnel retained",S.GartenZ(4,0)>Z+1.5f);
	const float Ground=S.MineFloor(4,0,Z);
	TestTrue("Cavity floor below player",Ground<Z);
	TestTrue("Player body fits tunnel",S.MineFits(4,0,Ground));
	TestTrue("Tunnel has ceiling at local height",S.MineCeiling(4,0,Z)<0&&S.MineCeiling(4,0,Z)>Ground+1.4f);
	TestFalse("Walls reject crossing",S.MineFits(4,2.4f,Ground));
	TestFalse("Roof prevents rope through solid",S.MineSky(4,0,Z));
	const FString Enc=S.MineAirPack();TestTrue("Sparse save bounded",Enc.Len()<FKzStand::MineMaxSpans*8);
	FKzStand R;TestTrue("Tunnel full save loads",R.Laden(S.Packen()));TestEqual("Air spans roundtrip",R.MineAirPack(),Enc);
	TestFalse("Tunnel persists",R.MineSolid(4,0,Z));TestTrue("Roof persists",R.MineSolid(4,0,Z+2));
	TestFalse("Malformed terrain rejected",R.MineAirLoad(TEXT("invalid!")));
	TestEqual("Failed load keeps original cells",R.MineAirPack(),Enc);
	R.GartenNeu(5);TestFalse("New terrain reset",R.MineVoxelMode());TestTrue("Rock restored on refill",R.MineSolid(4,0,Z));
	return true;
}
KZTEST(FKzVoxelBodyTest,"Niete.VoxelMineBody") bool FKzVoxelBodyTest::RunTest(const FString&)
{
	FKzStand S;S.GartenNeu(4);S.Netz();
	const float X=.24f,Y=.24f;const int32 C=S.MineColumn(X,Y);
	// Reproduce a center voxel excavated deeper than surrounding supporting rock.
	S.MineAir.Add(C,{FIntPoint(0,4)});
	TestEqual("Old center-only support drops into rock",S.MineFloor(X,Y,.53f),-2.f);
	TestEqual("Footprint support stays on ledge",S.MineBodyFloor(X,Y,0),0.f);
	TestFalse("Body does not fit at center-only floor",S.MineFits(X,Y,-2.f));
	TestTrue("Standing at ledge is still valid",S.MineFits(X,Y,0));
	TestTrue("Downward sweep cannot enter rock",S.MineSweepHeight(X,Y,0,-2.f)>-.02f);
	FVector Bad(X,Y,-2.f);TestTrue("Recover old embedded body",S.MineRecoverBody(Bad));TestTrue("Recovery is collision free",S.MineFits(Bad.X,Bad.Y,Bad.Z));
	// Repeated legal dig operations underfoot open a broad shaft. No new mutation format.
	for(float Z=-.15f;Z>=-2.2f;Z-=.5f)S.MineCarve(X,Y,Z);
	const float F=S.MineBodyFloor(X,Y,0);
	TestTrue("Wider underfoot dig removes body support",F<-1.49f);
	TestTrue("Full cylinder can land on real shaft floor",S.MineFits(X,Y,F));
	TestTrue("Downward sweep reaches cleared floor",FMath::IsNearlyEqual(S.MineSweepHeight(X,Y,0,F),F,.005f));
	TestTrue("Does not continue into solid rock",S.MineSweepHeight(X,Y,F,F-.5f)>F-.02f);
	const FString Enc=S.MineAirPack();FKzStand Loaded;TestTrue("Save still loads",Loaded.Laden(S.Packen()));TestEqual("Excavation roundtrip",Loaded.MineAirPack(),Enc);
	TestEqual("Same footprint support after synchronization",Loaded.MineBodyFloor(X,Y,0),F);
	return true;
}
KZTEST(FKzMineWallTest,"Niete.MineWallRecovery") bool FKzMineWallTest::RunTest(const FString&)
{
 FKzStand S;S.GartenNeu(4);const int32 C=S.MineColumn(.25,.25),W=FKzStand::MineWidthCells;
 for(int32 J=-3;J<=3;++J)for(int32 I=-3;I<=3;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(2,8)});
 S.MineAir.Add(C,{FIntPoint(2,3),FIntPoint(4,8)});FVector Hit;float T=0;
 TestTrue("Exact ray detects grazing thin wall before old 0.4 m start",S.MineRay(FVector(-.31,.4712,-1.75),FVector(1,.09,0),3.2f,Hit,T)&&T<.4f&&S.MineColumn(Hit.X,Hit.Y)==C);
 TestTrue("Centered voxel target is genuinely solid",S.MineSolid(Hit.X,Hit.Y,Hit.Z));TestTrue("Thin wall is diggable",S.MineCarve(Hit.X,Hit.Y,Hit.Z));TestFalse("Actual wall disappears",S.MineSolid(Hit.X,Hit.Y,Hit.Z));TestTrue("Roof remains intact",S.MineSolid(.25,.25,-.25));
 TestTrue("Outer protected metre remains protected",S.MineDigProtected(FVector(-13.25,0,-1)));TestFalse("Interior wall is not a permanent border",S.MineDigProtected(FVector(.25,.25,-1.75)));TestTrue("500 m depth remains protected",S.MineDigProtected(FVector(0,0,-500.25)));
 FVector Walk(0,0,-4),Original=Walk;bool Door=false;TestTrue("Roofed tunnel is walkable but no open winch",S.MineCanWalk(Walk)&&!S.MineBodySky(Walk.X,Walk.Y,Walk.Z));TestTrue("Walkable roofed tunnel can return to real exit",S.MineRescue(Walk,Door)&&Door&&Walk.X>8.3&&Walk.Z==0);
 FKzStand Shaft;Shaft.GartenNeu(4);for(int32 J=-2;J<=2;++J)for(int32 I=-2;I<=2;++I)Shaft.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});Walk=Original;TestFalse("Normal open shaft uses F winch and cannot teleport",Shaft.MineRescue(Walk,Door));TestEqual("Open shaft pose unchanged",Walk,Original);
 FKzStand Trapped;Trapped.GartenNeu(5);const int32 P=Trapped.MineColumn(.25,.25);for(int32 J=-1;J<=0;++J)for(int32 I=-1;I<=0;++I)Trapped.MineAir.Add(P+J*W+I,{FIntPoint(4,8)});
 for(int32 J=-2;J<=2;++J)for(int32 I=3;I<=6;++I)Trapped.MineAir.Add(P+J*W+I,{FIntPoint(0,8)});
 FVector Stuck(0,0,-4);TestTrue("Pocket fits but no walking space",Trapped.MineFits(Stuck.X,Stuck.Y,Stuck.Z)&&!Trapped.MineCanWalk(Stuck));const uint32 Hash=Trapped.MineAirHash();TestTrue("Nearby safe cavity recovery",Trapped.MineRescue(Stuck,Door)&&!Door&&Trapped.MineFits(Stuck.X,Stuck.Y,Stuck.Z)&&Trapped.MineCanWalk(Stuck,.75f)&&Trapped.MineBodySky(Stuck.X,Stuck.Y,Stuck.Z));TestEqual("Recovery never changes excavation",Trapped.MineAirHash(),Hash);
 Trapped.MineAir.Reset();for(int32 J=-1;J<=0;++J)for(int32 I=-1;I<=0;++I)Trapped.MineAir.Add(P+J*W+I,{FIntPoint(4,8)});Stuck=FVector(0,0,-4);TestTrue("Pocket without nearby safe floor falls back to mine entrance",Trapped.MineRescue(Stuck,Door)&&Door&&Stuck.X>8.3&&Stuck.Z==0);
 return true;
}
KZTEST(FKzMineHoistTest,"Niete.MineHoist") bool FKzMineHoistTest::RunTest(const FString&)
{
	using namespace Kz;FKzStand S;S.GartenNeu(4);S.Netz();S.Ger[GFrachtLift]=1;S.Ger[GLampe]=2;
	const float X=.24f,Y=.24f;const int32 C=S.MineColumn(X,Y),W=FKzStand::MineWidthCells;
	// Open centre but neighbouring roof at -2m: body fits below this roof, not through it.
	for(int32 J=-1;J<=1;++J)for(int32 I=-1;I<=1;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(I||J?4:0,8)});
	TestTrue("Body stands below lateral roof",S.MineFits(X,Y,-4));TestTrue("Old point detector sees sky",S.MineSky(X,Y,-4));
	TestFalse("Full body cable clearance rejects side roof",S.MineBodySky(X,Y,-4));
	TestTrue("Swept upward motion meets side roof",S.MineSweepHeight(X,Y,-4,0)<-3.45f);
	FKzZahl Korb[2]={S.KorbMax()*.2,S.KorbMax()*.2};const double Vorrat=(Korb[0]+Korb[1]).Num();const FVector M=AKzWelt::MineO();
	TestTrue("Cargo call and load refuse obstructed shaft",!S.FrachtRufen(M+FVector(X,Y,-4))&&S.FrachtLaden(Korb,M+FVector(X,Y,-4)).M==0);
	TestTrue("Rejected cargo preserved",FMath::IsNearlyEqual((Korb[0]+Korb[1]).Num(),Vorrat,1e-8));
	for(int32 J=-4;J<=4;++J)for(int32 I=-4;I<=4;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});
	TestTrue("Widened shaft supports player and cage",S.MineBodySky(X,Y,-4)&&S.MineBodySky(X,Y,-4,.62f));
	FVector Landing,Base;TestTrue("Winch finds solid nearby rim",S.MineHoistLanding(FVector(X,Y,-4),Landing,Base));
	TestTrue("Landing outside shaft",Landing.Z>-.1&&S.MineSolid(Landing.X,Landing.Y,-.08));TestTrue("Winch base solid",S.MineSolid(Base.X,Base.Y,-.08));
	TestTrue("Open shaft lamp fits",S.LampeSetzen(M+FVector(X,Y,-4)));TestFalse("Duplicate lamp blocked",S.LampeSetzen(M+FVector(X,Y,-4)));
	TestTrue("Widened shaft cargo called",S.FrachtRufen(M+FVector(X,Y,-4)));S.FrachtTick(S.FrachtDauer+1);TestTrue("Widened shaft cargo accepted",S.FrachtLaden(Korb,M+FVector(X,Y,-4)).M>0);S.FrachtTick(S.FrachtDauer+1);
	TestTrue("Cargo delivered conserved",FMath::IsNearlyEqual((S.Fuhre[1][0]+S.Fuhre[1][1]+S.Fracht[0]+S.Fracht[1]).Num(),Vorrat,1e-6));
	FKzStand Copy;TestTrue("Hoist scenario save loads",Copy.Laden(S.Packen()));TestEqual("Saved shaft matches",Copy.MineAirPack(),S.MineAirPack());TestEqual("Saved lamp matches",Copy.MinenLampen.Num(),1);
	return true;
}
// Abreissen gibt genau das Bezahlte zurueck, auch nach Rabatt, Speichern und Weltausstellung
KZTEST(FKzDampfWertTest, "Niete.DampfWert") bool FKzDampfWertTest::RunTest(const FString&)
{
	FKzStand S; S.Turm = Kz::AusstellungAb; S.Geld = FKzZahl(1e12); TArray<int32> Z; for (int32 C = 0; C < Kz::BX * Kz::BY && Z.Num() < 2; ++C) if (S.PasstDampf(C) && (!Z.Num() || C > Z[0] + 3)) Z.Add(C); if (!TestEqual("Zwei freie Plaetze", Z.Num(), 2)) return false;
	TestTrue("Bauen", S.BaueDampf(Z[0]) && S.BaueDampf(Z[1])); TestTrue("Bezahlt", FMath::IsNearlyEqual(S.Geld.Num(), 1e12 - 4e6 * 31, 10.)); S.KRabatt = -1; FKzStand L; TestTrue("Speichern", L.Laden(S.Packen()) && L.DampfWert.Num() == 2);
	TestTrue("Abreissen in anderer Reihenfolge", L.Reiss(Z[0]) && FMath::IsNearlyEqual(L.Geld.Num(), 1e12 - 4e6 * 30, 10.)); TestTrue("Alles zurueck", L.Reiss(Z[1]) && FMath::IsNearlyEqual(L.Geld.Num(), 1e12, 10.) && !L.Dampf.Num() && !L.DampfWert.Num());
	TestTrue("Weltausstellung", S.Ausstellung() && S.Dampf.Num() == 2); const FKzZahl Vor = S.Geld; TestTrue("Danach gibt es kein Geld", S.Reiss(Z[0]) && S.Geld.M == Vor.M && S.Geld.E == Vor.E); FKzStand Q; TestTrue("Wert null bleibt null", Q.Laden(S.Packen()) && Q.Reiss(Z[1]) && Q.Geld.M == Vor.M && Q.Geld.E == Vor.E);
	TestFalse("Falscher Index", S.KaufeVerb(-1) || S.KaufeVerb(9999) || S.KaufeBaum(-1) || S.KaufeBaum(9999)); return true;
}
#endif
