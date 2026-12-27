#include "KzLogik.h"
#include "KzTurm.h"
#include "Misc/ScopeExit.h"
#include "Misc/Crc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
using namespace Kz;

FKzZahl::FKzZahl(double InM, double InE)
{
	if (!(InM > 0) || !FMath::IsFinite(InM)) return;
	const double L = FMath::FloorToDouble(FMath::LogX(10.0, InM));
	M = L != 0 ? InM / FMath::Pow(10.0, L) : InM; E = InE + L;
	if (M >= 10) { M /= 10; ++E; } else if (M < 1) { M *= 10; --E; }
}
FKzZahl FKzZahl::operator+(const FKzZahl& O) const
{
	if (M <= 0) return O; if (O.M <= 0) return *this;
	const double D = E - O.E; if (D > 17) return *this; if (D < -17) return O;
	return D >= 0 ? FKzZahl(M + O.M * FMath::Pow(10.0, -D), E) : FKzZahl(O.M + M * FMath::Pow(10.0, D), O.E);
}
FKzZahl FKzZahl::operator-(const FKzZahl& O) const
{
	if (O.M <= 0) return *this; const double D = E - O.E; if (D > 17) return *this; if (D < -1) return FKzZahl();
	return FKzZahl(M - O.M * FMath::Pow(10.0, -D), E);
}

namespace Kz
{
bool bWissenschaftlich = false;
FString De(double X, int32 Komma)
{
	FString S = FString::Printf(TEXT("%.*f"), Komma, X), Nach; int32 P;
	if (S.FindChar('.', P)) { Nach = TEXT(",") + S.Mid(P + 1); S = S.Left(P); }
	for (int32 I = S.Len() - 3; I > (S.StartsWith(TEXT("-")) ? 1 : 0); I -= 3) S.InsertAt(I, TEXT("."));
	return S + Nach;
}
static const TCHAR* Gross[] = { TEXT(""), TEXT(""), TEXT(" Mio"), TEXT(" Mrd"), TEXT(" Bio"), TEXT(" Brd"), TEXT(" Trio"), TEXT(" Trd"), TEXT(" Quadrio"), TEXT(" Quadrd"), TEXT(" Quintio"), TEXT(" Quintrd"), TEXT(" Sextio"), TEXT(" Sextrd"), TEXT(" Septio"), TEXT(" Septrd"), TEXT(" Oktio"), TEXT(" Oktrd") };
FString Fmt(const FKzZahl& X, bool bKomma)
{
	if (X.E < 6) { const double V = X.Num(); return V < 100 && bKomma ? De(V, FMath::Fractional(V + 1e-4) > .002 ? 1 : 0) : De(FMath::FloorToDouble(V + 1e-6), 0); }
	const int32 G = X.E < 1000 ? (int32)(X.E / 3) : 999;
	if (G < UE_ARRAY_COUNT(Gross) && !bWissenschaftlich) { const double V = X.M * FMath::Pow(10.0, X.E - G * 3); return De(V, V < 10 ? 2 : V < 100 ? 1 : 0) + Gross[G]; }
	return De(X.M, 2) + TEXT("e") + De(X.E, 0);
}
static const double LUni = FMath::LogX(10.0, 8.8e28), LJ = FMath::LogX(10.0, 9.461e17);
FString Laenge(double L)
{
	if (L < 2) return De(FMath::Pow(10.0, L), 1) + TEXT(" cm");
	if (L < 5) return De(FMath::Pow(10.0, L - 2), L < 4 ? 2 : 0) + TEXT(" m");
	if (L < LJ - 1) return (L < 7 ? De(FMath::Pow(10.0, L - 5), 1) : Fmt(FKzZahl::P10(L - 5))) + TEXT(" km");
	if (L < LUni) return (L < LJ + 2 ? De(FMath::Pow(10.0, L - LJ), 1) : Fmt(FKzZahl::P10(L - LJ))) + TEXT(" Lichtjahre");
	return (L < LUni + 2 ? De(FMath::Pow(10.0, L - LUni), 1) : Fmt(FKzZahl::P10(L - LUni))) + TEXT(" Universen");
}
FString Zeit(double S)
{
	if (!FMath::IsFinite(S) || S > 3.15e9) return TEXT("sehr lange");
	const int64 T = (int64)FMath::CeilToDouble(S);
	if (T < 60) return FString::Printf(TEXT("%lld s"), T);
	if (T < 3600) return FString::Printf(TEXT("%lld min %lld s"), T / 60, T % 60);
	if (T < 172800) return FString::Printf(TEXT("%lld h %lld min"), T / 3600, T % 3600 / 60);
	return De((double)(T / 86400), 0) + TEXT(" Tage");
}
const FWerk Werk[WerkZahl] = {
	{ TEXT("Hochofen"), TEXT("Eisen"), TEXT("Eisen schmelzen"), TEXT("Macht aus Erz und Kohle Eisen."), 300 }, { TEXT("Nietenpresse"), TEXT("Nieten"), TEXT("Nieten schmieden"), TEXT("Presst Eisen zu Nieten. Jedes Bauteil braucht 140."), 120 },
	{ TEXT("Walzwerk"), TEXT("Platten"), TEXT("Platten hämmern"), TEXT("Rollt glühendes Eisen zu Platten."), 180 }, { TEXT("Trägerwerkstatt"), TEXT("Träger"), TEXT("Träger bauen"), TEXT("Macht aus Eisen das Rückgrat des Turms."), 240 },
	{ TEXT("Montage"), TEXT("Bauteile"), TEXT("Montieren"), TEXT("Setzt 1 Träger, 2 Platten und 140 Nieten ein."), 250 },
	{ TEXT("Erzlieferung"), TEXT("Erz"), TEXT("Erz holen"), TEXT("Bergleute graben für dich im Vorort und bringen das Erz mit ihren Enten. Passt nur auf eine Erzrampe."), 250 }, { TEXT("Kohlelieferung"), TEXT("Kohle"), TEXT("Kohle holen"), TEXT("Bergleute graben für dich im Vorort und bringen die Kohle mit ihren Enten. Passt nur auf eine Kohlerampe."), 250 } };
FString WerkName(int32 I, int32 S)
{
	static const TCHAR* R[] = { TEXT(""), TEXT("Dampf-"), TEXT("Elektro-"), TEXT("Turbo-"), TEXT("Roboter-"), TEXT("Laser-"), TEXT("Quanten-"), TEXT("Gravitations-"), TEXT("Antimaterie-"), TEXT("Sternen-"), TEXT("Galaxien-") }; const int32 T = S / 25, N = UE_ARRAY_COUNT(R);
	return T < N ? FString(R[T]) + Werk[I].N : FString::Printf(TEXT("Kosmos-%s %d"), Werk[I].N, T - N + 1);
}
FString WareText(int32 I, const FKzZahl& X)
{
	switch (I) { case 0: case 5: case 6: { const FKzZahl K = X * 405; return K.E >= 3 ? Fmt(K * .001, true) + TEXT(" t") : Fmt(K) + TEXT(" kg"); } case 1: return Fmt(X * 140); case 2: return Fmt(X * 2, true); default: return Fmt(X, true); }
}
const TCHAR* AbschnittName[10] = { TEXT("Fundamente"), TEXT("Die vier Füße"), TEXT("Die Bögen"), TEXT("Pfeiler bis zur ersten Etage"), TEXT("Erste Etage"), TEXT("Pfeiler bis zur zweiten Etage"), TEXT("Zweite Etage"), TEXT("Unterer Schaft"), TEXT("Oberer Schaft"), TEXT("Dritte Etage und Spitze") };
FString TurmName(int32 K) { return K == 0 ? FString(TEXT("Der Eiffelturm")) : FString::Printf(TEXT("Eiffelturm Nr. %d"), K + 1); }
const FVerb Verb[VerbZahl] = {
	{ TEXT("Kraft"), TEXT("Jeder Handgriff schafft 30 % mehr."), 60, 2.6, 0 }, { TEXT("Patent"), TEXT("Alle Werke arbeiten 40 % schneller."), 800, 14, 0 },
	{ TEXT("Bauvertrag"), TEXT("20 % mehr Francs für jedes Bauteil."), 1500, 15, 0 }, { TEXT("Schwung"), TEXT("Wer am Stück arbeitet, wird um weitere 25 % schneller."), 300, 40, 20 },
	{ TEXT("Goldgräber"), TEXT("Goldene Nieten kommen 6 % öfter."), 3000, 60, 15 }, { TEXT("Geschwindigkeit"), TEXT("Du arbeitest und läufst 7 % schneller."), 120, 4, 15 } };
const FVerb Geraet[GeraetZahl] = {
	{ TEXT("Förderbänder"), TEXT("Schnellere Bänder: Jedes schafft achtmal so viel."), 250, 8, 0 },
	{ TEXT("Elektrokarren"), TEXT("Fahren die Vorräte herum. Alle Lager werden 60 % größer."), 250, 9, 12 },
	{ TEXT("Sortierweichen"), TEXT("Sortieren Ausschuss aus. Nieten, Platten und Träger 25 % schneller, Eisen 10 %."), 900, 24, 0 },
	{ TEXT("Kranführer"), TEXT("Bedient den Kran für dich. Jede Stufe macht die Montage 30 % schneller."), 4000, 22, 0 },
	{ TEXT("Druckluftschleuder"), TEXT("Schießt dir Teile zu. Deine Montage von Hand schafft 50 % mehr."), 1500, 12, 0 },
	{ TEXT("Drohnennest"), TEXT("Drohnen bringen Nieten hinauf. Montage 20 % schneller."), 6000, 26, 0 },
	{ TEXT("Stromaggregat"), TEXT("Strom für die ganze Baustelle. Alles 15 % schneller."), 2500, 30, 0 }, { TEXT("Stärkere Ente"), TEXT("Bessere Federn: Die Ente trägt 40 % mehr Erz und Kohle."), 150, 3, 12 },
	{ TEXT("Stärkerer Motor"), TEXT("Die Ente fährt schneller und zieht besser an."), 400, 6, 6 }, { TEXT("Anhänger"), TEXT("Hängt hinten an der Ente. Jede Stufe bringt 60 % mehr Ladung."), 1200, 9, 6 }, { TEXT("Lackiererei"), TEXT("Acht Farben für die Ente. Stell dich an die Fahrertür und wechsle mit {R}."), 500, 1, 1 } };
const TCHAR* GeraetKurz[GeraetZahl] = { TEXT("Die Bänder laufen schneller"), TEXT("Der erste Karren rollt"), TEXT("Kein Ausschuss mehr"), TEXT("Der Kran fährt ab jetzt von allein"), TEXT("Die Schleuder ist geladen"), TEXT("Die Drohnen starten"), TEXT("Der Strom ist da"), TEXT("Mehr Platz auf der Ladefläche"), TEXT("Die Ente schnurrt"), TEXT("Der Anhänger ist angekuppelt"), TEXT("Wechsle die Farbe mit {R} an der Fahrertür") };
const TCHAR* KartenName[KartenZahl] = { TEXT("Überstunden"), TEXT("Nachtschicht"), TEXT("Lieblingswerk"), TEXT("Schwielen"), TEXT("Trinkgeld"), TEXT("Mengenrabatt"), TEXT("Goldhändchen"), TEXT("Zeitsprung") };
static const double KartenGewicht[KartenZahl] = { 24, 6, 22, 14, 18, 12, 8, 6 };
FString KartenText(int32 K, int32 A)
{
	switch (K)
	{
	case KAlle: return TEXT("Alle Werke arbeiten 25 % schneller"); case KNacht: return TEXT("Alle Werke arbeiten 50 % schneller"); case KWerk: return FString(Werk[FMath::Clamp(A, 0, 6)].N) + TEXT(" arbeitet doppelt so schnell"); case KHand: return TEXT("Deine Handgriffe schaffen halb so viel mehr");
	case KLohn: return TEXT("25 % mehr Francs pro Bauteil"); case KRabatt: return TEXT("Ausbau kostet 15 % weniger"); case KGold: return TEXT("Goldene Nieten wirken 30 % stärker"); default: return TEXT("Sofort der Lohn von 5 Minuten Bauzeit"); }
}
const FZeug Zeug[ZeugZahl] = {
	{ TEXT("Niethammer"), TEXT("Gehört zur Ausrüstung und kann alles."), 0, { 1, 1, 1, 1, 1 }, .5f },
	{ TEXT("Vorschlaghammer"), TEXT("Doppelt so viel Erz, Kohle, Eisen und Platten."), 150, { 2, 1, 2, 1, 1 }, .5f },
	{ TEXT("Nietzange"), TEXT("Zweieinhalbmal so viele Nieten."), 600, { 1, 2.5, 1, 1, 1 }, .5f },
	{ TEXT("Schraubenschlüssel"), TEXT("Doppelt so viele Träger und doppelte Montage."), 3000, { 1, 1, 1, 2, 2 }, .5f },
	{ TEXT("Drucklufthammer"), TEXT("Alles halb so viel mehr und schneller im Takt."), 60000, { 1.5, 1.5, 1.5, 1.5, 1.5 }, .36f },
	{ TEXT("Schneidbrenner"), TEXT("Dreimal so viel Erz, Kohle, Eisen, Platten und Träger."), 2e6, { 3, 1, 3, 3, 1 }, .5f },
	{ TEXT("Goldener Niethammer"), TEXT("Alles dreimal so viel und schneller im Takt."), 5e9, { 3, 3, 3, 3, 3 }, .36f } };
const FVerb Baum[BaumZahl] = {
	{ TEXT("Weltruhm"), TEXT("Alle Werke dauerhaft dreimal so schnell."), 2, 1.5, 0 }, { TEXT("Gönner"), TEXT("Dauerhaft doppelt so viele Francs."), 3, 1.6, 0 }, { TEXT("Vorsprung"), TEXT("Jeder Neustart beginnt einen Turm weiter."), 4, 2.2, 0 },
	{ TEXT("Vorarbeiter"), TEXT("Baut Werke und Verbesserungen von allein aus."), 4, 1, 1 }, { TEXT("Kartenspürsinn"), TEXT("Eine Karte mehr zur Auswahl."), 6, 3, 2 }, { TEXT("Magnet"), TEXT("Goldene Nieten sammeln sich selbst ein."), 10, 1, 1 },
	{ TEXT("Nachtwächter"), TEXT("Abwesend 10 % mehr Leistung und 4 Stunden länger."), 3, 2, 5 } };
const TCHAR* StimmName[StimmZahl] = { TEXT("Tag der langen Abendsonne"), TEXT("Kühler Morgennebel"), TEXT("Die Nachtbaustelle"), TEXT("Rosa Morgenröte"), TEXT("Goldener Herbst") };
const TCHAR* StimmText[StimmZahl] = { TEXT("Schaulustige zahlen: 30 % mehr Francs bei diesem Turm."), TEXT("Die Maschinen bleiben kühl und laufen 25 % schneller."), TEXT("Im Dunkeln fällt Gold auf: Es kommt doppelt so oft."), TEXT("Ausgeschlafen: Deine Handgriffe schaffen halb so viel mehr."), TEXT("Alles läuft rund: 15 % schneller.") };
void NeuText(int32 K, FString& N, FString& T)
{
	switch (K) { case 1: N = TEXT("Neu: Dampfmaschine"); T = TEXT("Stell sie im Baumodus zwischen deine Maschinen. Alles in der Nähe läuft halb so schnell mehr."); break; case 2: N = TEXT("Neu: Edelsteine"); T = TEXT("In der Mine funkeln jetzt manche Brocken. Hack sie ganz ab, dann gibt es Francs."); break; case 3: N = TEXT("Neu: Das Luftschiff"); T = TEXT("Es wirft Kisten mit Fallschirm ab. Lauf hin und mach sie auf."); break; default: if (K < 1) { N.Empty(); T.Empty(); return; } N = StimmName[(K - 4) % StimmZahl]; T = StimmText[(K - 4) % StimmZahl]; }
}
static const struct { const TCHAR* N; double Cm; } DingListe[DingeFest] = {
	{ TEXT("Ameise"), .8 }, { TEXT("Spielwürfel"), 1.6 }, { TEXT("Münze"), 2.3 }, { TEXT("Streichholz"), 5 }, { TEXT("Tasse"), 10 }, { TEXT("Flasche"), 30 }, { TEXT("Katze"), 46 }, { TEXT("Stuhl"), 95 }, { TEXT("Mensch"), 175 }, { TEXT("Auto"), 450 }, { TEXT("Haus"), 1000 }, { TEXT("Baum"), 2400 },
	{ TEXT("Windrad"), 15000 }, { TEXT("Eiffelturm"), 33000 }, { TEXT("Burj Khalifa"), 82800 }, { TEXT("Zugspitze"), 296200 }, { TEXT("Mount Everest"), 884900 }, { TEXT("Großstadt"), 4e6 }, { TEXT("Hurrikan"), 6e7 }, { TEXT("Mond"), 3.47e8 }, { TEXT("Erde"), 1.27e9 }, { TEXT("Saturn"), 1.2e10 }, { TEXT("Sonne"), 1.39e11 }, { TEXT("Rigel"), 1.1e13 },
	{ TEXT("Beteigeuze"), 1.1e14 }, { TEXT("Sonnensystem"), 9e14 }, { TEXT("Heliosphäre"), 3.6e15 }, { TEXT("Lichtjahr"), 9.461e17 }, { TEXT("Orionnebel"), 2.3e19 }, { TEXT("Kugelsternhaufen"), 1.4e20 }, { TEXT("Zwerggalaxie"), 1.3e22 }, { TEXT("Milchstraße"), 1e23 }, { TEXT("Andromeda"), 2.1e23 }, { TEXT("Galaxienhaufen"), 2e25 }, { TEXT("Kosmisches Netz"), 1.2e27 }, { TEXT("Sichtbares Universum"), 8.8e28 } };
FDing Ding(int32 I)
{
	if (I < DingeFest) return { DingListe[I].N, FMath::LogX(10.0, DingListe[I].Cm) };
	static const TCHAR* J[DingeJenseits] = { TEXT("Universenschaum"), TEXT("Multiversum"), TEXT("Riesenmurmel"), TEXT("Hosentasche eines Riesen"), TEXT("Traum einer Schildkröte"), TEXT("Große Schublade"), TEXT("Alles, plus eins"), TEXT("Noch ein Universum"), TEXT("Sehr viel Nichts"), TEXT("Karton für Unendlichkeiten") };
	const int32 K = I - DingeFest, R = K / DingeJenseits; FString N = J[K % DingeJenseits]; if (R) N += FString::Printf(TEXT(" Nr. %d"), R + 1);
	return { N, 30 + K * .8 };
}
int32 DingeUnter(double L)
{
	if (L >= 30) return DingeFest + (int32)FMath::Min(1e8, FMath::FloorToDouble((L - 30) / .8 + 1e-9)) + 1;
	int32 N = 0; while (N < DingeFest && FMath::LogX(10.0, DingListe[N].Cm) <= L) ++N; return N;
}
}

// Werte stammen aus Werkzeug/simulation.js
static double Lg(double X) { return FMath::LogX(10.0, X); }
#if UE_BUILD_SHIPPING
static constexpr double Pr(int32, double V) { return V; } /* Startoptionen gibt es beim Anlegen globaler Werte noch nicht */
#else
static double Pr(int32 I, double V) { static double W[12]; static bool b[12] = {}; if (!b[I]) { b[I] = true; W[I] = V; FParse::Value(FCommandLine::Get(), *FString::Printf(TEXT("P%d="), I), W[I]); } return W[I]; }
#endif
static const double KostG = Pr(0, 1.15), LG = Lg(KostG), L2 = Lg(2);

static double GerLog(const FKzStand& S, int32 I) { const int32 St = S.Stimmung(); return S.Ger[GStrom] * Lg(1.15) + (St == 1 && I != WMontage ? Lg(1.25) : St == 4 ? Lg(1.15) : 0.) + (I > WMontage ? 0. : (I < WMontage ? (I > 0 ? S.Ger[GWeiche] * Lg(1.25) : S.Ger[GWeiche] * Lg(1.1)) : S.Ger[GKran] * Lg(1.3) + S.Ger[GNest] * Lg(1.2))); }
double FKzStand::RoheRate(int32 I) const { double R = 0, H = -1e300; for (const FKzMaschine& M : Masch) if (M.T == I && M.L > 0) H = FMath::Max(H, RoheM(I, M.L) + M.Dampf * Lg(1.5)); for (const FKzMaschine& M : Masch) if (M.T == I && M.L > 0) R += FMath::Pow(10.0, RoheM(I, M.L) + M.Dampf * Lg(1.5) - H); return R > 0 ? H + Lg(R) : -1e300; }
double FKzStand::RoheM(int32 I, int32 St) const { return St <= 0 ? -1e300 : Lg((I > WMontage ? 1.2 : 1) * Pr(1, .03) * St) + (St / 10) * Lg(Pr(2, 2.3)) + KWerk[I] + Up[VPatent] * Lg(1.4) + GerLog(*this, I) + KAlle + Baum[BKraft] * Lg(3) + DingeUnter(Rekord) * Lg(1.01); }
static double Ueber(const FKzStand& S, double R) { return R + Lg((60.0 + 20.0 * S.Turm) * 5) - S.Soll().Log(); }
FKzZahl FKzStand::Rate(int32 I) const
{
	if (L[I] <= 0) return FKzZahl(); double R = RoheRate(I) + (Rausch > 0 ? Lg(RauschFaktor()) : 0);
	if (I == WMontage && !bProbe) { const double X = Ueber(*this, R); if (X > 0) R -= X * .75; } // Gedraenge auf der Baustelle: verhindert Durchrasen
	return FKzZahl::P10(R);
}
FKzZahl FKzStand::RateM(const FKzMaschine& M) const { if (M.T == WMontage) return Rate(WMontage); return M.L <= 0 ? FKzZahl() : FKzZahl::P10(RoheM(M.T, M.L) + M.Dampf * Lg(1.5) + (Rausch > 0 ? Lg(RauschFaktor()) : 0)); }
bool FKzStand::Gedraenge() const { return L[WMontage] > 0 && Ueber(*this, RoheRate(WMontage)) > .3; }
int32 FKzStand::Engpass() const { int32 E = 0; for (int32 I = 1; I < WerkZahl; ++I) if (RoheRate(I) < RoheRate(E)) E = I; return E; }
FKzZahl FKzStand::Lohn() const { return FKzZahl::P10(Lg(Pr(4, 100)) + Up[VLohn] * Lg(1.2) + KLohn + Baum[BLohn] * L2 + (Stimmung() == 0 ? Lg(1.3) : 0)); }
FKzZahl FKzStand::Griff(int32 I) const
{
	static const double G[WerkZahl] = { .0125, .0075, .05, .04, .05, .01, .01 }; const FKzZahl W = (FKzZahl::P10(Lg(G[I]) + Up[VHand] * Lg(1.3) + KHand + (Stimmung() == 3 ? Lg(1.5) : 0) + (I == WMontage ? Ger[GSchleuder] * Lg(1.5) : 0)) + Rate(I) * (I == WMontage ? .25 : .05)) * (1 + (SchwungMax() - 1) * Schwung); return HandRausch > 0 ? W * (4 * (1 + KGold)) : W;
}
FKzZahl FKzStand::Platz() const { return (FKzZahl(12) + Rate(WMontage) * 30 + Griff(WTraeger) * 8) * (1 + .6 * Ger[GKarren]); }
static FKzZahl Min(const FKzZahl& A, const FKzZahl& B) { return A >= B ? B : A; }
FKzZahl FKzStand::Montiere(FKzZahl X)
{
	FKzMaschine& M = Masch[0]; if (!bProbe) { X = Min(X, Soll() - Teile); if (!KranAuto()) { const FKzZahl R = TeileBei((double)KranBis() / FKzTurm::Get().Teile.Num()) - Teile; if (!(R >= X)) { X = R; Stau[WMontage] = 2; } } } if (X.M <= 0) return X; for (int32 J = 1; J < 4; ++J) M.Ein[J] = M.Ein[J] - X; Teile = Teile + X; if (!bProbe && Teile.Log() > Soll().Log() - 1e-9) Teile = Soll(); Geld = Geld + X * Lohn(); return X;
}
FKzZahl FKzStand::Arbeite(int32 I, FKzZahl X) // Handarbeit aus dem Vorrat
{
	if (!Masch.Num()) Netz(); Stau[I] = 0; if (I == WMontage) { FKzMaschine& M = Masch[0]; Fuell(0); const FKzZahl V = Min(M.Ein[1], Min(M.Ein[2], M.Ein[3])); if (!(V >= X)) { X = V; Stau[I] = 1; } return Montiere(X); }
	const int32 W = WareVon(I); const FKzZahl R = Platz() * (W == 0 || W > 3 ? 2 : 1) - Lager[W]; if (!(R >= X)) { X = R; Stau[I] = 2; } for (int32 K = 0; K < 6; ++K) if (const double Bd = Bedarf(I, K); Bd > 0) { const FKzZahl E = Lager[K] * (1 / Bd); if (!(E >= X)) { X = E; Stau[I] = 1; } }
	if (X.M <= 0) return X; for (int32 K = 0; K < 6; ++K) if (const double Bd = Bedarf(I, K); Bd > 0) Lager[K] = Lager[K] - X * Bd; Lager[W] = Lager[W] + X; return X;
}
static FKzZahl AmPlatz(const FKzStand& S, int32 J) { return S.Lager[J] + (S.Masch.Num() ? S.Masch[0].Ein[J] : FKzZahl()); }
bool FKzStand::Geht(int32 I) const
{
	if (I == WMontage) return (KranAuto() || KranWartet() < 3) && Min(AmPlatz(*this, 1), Min(AmPlatz(*this, 2), AmPlatz(*this, 3))) >= FKzZahl(.002); const int32 W = WareVon(I); if (Lager[W] >= Platz() * (W == 0 || W > 3 ? 1.99 : .995)) return false; for (int32 K = 0; K < 6; ++K) if (Bedarf(I, K) > 0 && !(Lager[K] >= FKzZahl(.002))) return false; return true;
}
int32 FKzStand::Vorschlag() const // bleibt bei einer Arbeit, bis genug fuer ein paar Bauteile da ist
{
	const FKzZahl A[4] = { FKzZahl(), AmPlatz(*this, 1), AmPlatz(*this, 2), AmPlatz(*this, 3) }, V = Min(A[1], Min(A[2], A[3])), Q = Min(Turm == 0 && !(Teile >= FKzZahl(1)) ? FKzZahl(.25) : FKzZahl(Turm == 0 ? .5 : 6) + Griff(WMontage) * 2, Platz() * .9);
	auto Noch = [&](int32 I) { return Geht(I) && (I == WMontage ? V >= FKzZahl(.002) : I == 0 ? !(Lager[0] >= Q) : I > 4 ? !(Lager[I - 1] >= Q) : !(A[I] >= Q * .95)); }; if (VorJob >= 0 && Noch(VorJob)) return VorJob;
	int32 K = 1; for (int32 I = 2; I < 4; ++I) if (!(A[I] >= A[K])) K = I; if (V >= Q * .9 && Geht(WMontage)) return VorJob = WMontage; if (Noch(K) && Lager[0] >= FKzZahl(.01)) return VorJob = K;
	if (Noch(5) && !(Lager[4] >= Q * .9)) return VorJob = 5; if (Noch(6) && !(Lager[5] >= Q * .9)) return VorJob = 6; if (Geht(0)) return VorJob = 0; if (Geht(WMontage)) return VorJob = WMontage; for (int32 I : { 5, 6, 1, 2, 3 }) if (Geht(I)) return VorJob = I; return VorJob = 5;
}
int32 FKzStand::Schwach(int32 T) const { int32 R = -1; for (int32 I = 0; I < Masch.Num(); ++I) if (Masch[I].T == T && (R < 0 || Masch[I].L < Masch[R].L)) R = I; return R; }
static FKzZahl PreisL(int32 T, int32 St, int32 K, double Rabatt) { const double Q = K * LG, Su = Q < 15 ? Lg((FMath::Pow(KostG, (double)K) - 1) / (KostG - 1)) : Q - Lg(KostG - 1); return FKzZahl::P10(Lg(Werk[T].Preis * (St > 0 ? Pr(3, .3) : 1)) + St * LG + Rabatt + Su); }
FKzZahl FKzStand::PreisM(int32 I, int32 K) const { return PreisL(Masch[I].T, Masch[I].L, K, KRabatt); }
FKzZahl FKzStand::Preis(int32 I, int32 K) const { const int32 M = Schwach(I); return PreisL(I, M < 0 ? 0 : Masch[M].L, K, KRabatt); }
int32 FKzStand::MaxKaufM(int32 I) const
{
	const double X = Geld.Log() - PreisM(I, 1).Log(); if (X < -1e-9) return 0;
	int32 K = (int32)FMath::Min(1e6, X < 15 ? FMath::FloorToDouble(Lg(FMath::Pow(10.0, X) * (KostG - 1) + 1) / LG + 1e-9) : FMath::FloorToDouble((X + Lg(KostG - 1)) / LG)); while (K > 0 && !(Geld >= PreisM(I, K))) --K; return K;
}
int32 FKzStand::MaxKauf(int32 I) const { const int32 M = Schwach(I); return M < 0 ? 0 : MaxKaufM(M); }
bool FKzStand::KaufeM(int32 I, int32 K) { if (!Masch.IsValidIndex(I) || K < 1 || (Masch[I].T == WMontage && !Frei(WMontage))) return false; const FKzZahl P = PreisM(I, K); if (!(Geld >= P)) return false; Geld = Geld - P; Masch[I].Wert = Masch[I].Wert + P; Masch[I].L += K; Zaehl(); return true; }
bool FKzStand::Kaufe(int32 I, int32 K) { return I >= 0 && I < WerkZahl && KaufeM(Schwach(I), K); }
FKzZahl FKzStand::VerbPreis(int32 V) const { return FKzZahl::P10(Lg(Verb[V].C) + Up[V] * Lg(Verb[V].F)); }
bool FKzStand::KaufeVerb(int32 V) { if (Verb[V].Max && Up[V] >= Verb[V].Max) return false; const FKzZahl P = VerbPreis(V); if (!(Geld >= P)) return false; Geld = Geld - P; ++Up[V]; return true; }
// Preis steigt immer steiler (nur nicht bei den Baendern), sonst rasen die Tuerme (nachgerechnet mit Werkzeug/tempo.js)
FKzZahl FKzStand::GerPreis(int32 G) const { return FKzZahl::P10(Lg(Geraet[G].C) + Ger[G] * Lg(Geraet[G].F) + (G == GBand ? 0 : .3) * Ger[G] * Ger[G]); }
bool FKzStand::KaufeGeraet(int32 G) { if (G < 0 || G >= GeraetZahl || (Geraet[G].Max && Ger[G] >= Geraet[G].Max)) return false; const FKzZahl P = GerPreis(G); if (!(Geld >= P)) return false; Geld = Geld - P; ++Ger[G]; return true; }
bool FKzStand::Steht() const { return Fertig() && Gesetzt >= FKzTurm::Get().Teile.Num(); }
FKzZahl FKzStand::FeierLohn() const { return Soll() * Lohn() * .06; }
bool FKzStand::Schneide(double A) { if (!Steht() || bSchnitt) return false; bSchnitt = true; Geld = Geld + FeierLohn() * A; return true; }
int32 FKzStand::Pruefe()
{
	if (bSpiegel) return 0; const FKzTurm& T = FKzTurm::Get(); int32 R = 0; const double A = Anteil(); Rekord = FMath::Max(Rekord, Lg(33000.0 * FMath::Max(1e-5, T.HoeheBei(A))) + Turm);
	if (KranAuto()) Gesetzt = FMath::Max(Gesetzt, KranFertig()); while (Abschnitt < FKzTurm::Abschnitte && A >= T.Grenze[Abschnitt] - 1e-9) { ++Abschnitt; ++Offen; R |= 1; }
	if (Steht() && !bHalt) { Gesetzt = 0; bSchnitt = false; ++Turm; ++Gesamt; Abschnitt = 0; Teile = FKzZahl(); R |= 2; }
	if (R && !Wahl.Num()) Mischen(); return R;
}
void FKzStand::Mischen()
{
	Wahl.Reset(); if (Offen <= 0) return; TArray<int32> Pool; for (int32 I = 0; I < KartenZahl; ++I) Pool.Add(I);
	while (Wahl.Num() < 3 + Baum[BKarte] && Pool.Num())
	{
		double Su = 0; for (int32 P : Pool) Su += KartenGewicht[P]; double R = FMath::FRand() * Su; int32 Id = Pool[0]; for (int32 P : Pool) { R -= KartenGewicht[P]; if (R <= 0) { Id = P; break; } } Pool.Remove(Id);
		Wahl.Add({ Id, Id == Kz::KWerk ? FMath::RandRange(0, 6) : 0 });
	}
}
int32 FKzStand::NimmKarte(int32 J)
{
	if (!Wahl.IsValidIndex(J)) return -1; const FKzWahl W = Wahl[J]; --Offen; Wahl.Reset(); ++KListe[W.K];
	switch (W.K)
	{
	case Kz::KAlle: KAlle += Lg(1.25); break; case Kz::KNacht: KAlle += Lg(1.5); break; case Kz::KWerk: KWerk[FMath::Clamp(W.A, 0, 6)] += L2; break; case Kz::KHand: KHand += Lg(1.5); break; case Kz::KLohn: KLohn += Lg(1.25); break;
	case Kz::KRabatt: KRabatt += Lg(.85); break; case Kz::KGold: KGold += .3; break; default: Geld = Geld + (Rate(Engpass()) * 300 + Griff(WMontage) * 40) * Lohn(); }
	if (Offen > 0) Mischen(); return W.K;
}
FString FKzStand::GoldNehmen()
{
	++GoldGes; const float R = FMath::FRand(); if (NeuDa(3)) { Rausch = FMath::Max(Rausch, 20.); const FKzZahl K = (Rate(Engpass()) * (180 * (1 + KGold)) + Griff(WMontage) * 60) * Lohn(); Geld = Geld + K; return TEXT("In der Kiste: ") + Fmt(K) + TEXT(" Francs und 20 Sekunden Goldrausch"); } if (R < .4f) { Rausch = 25; return TEXT("Goldrausch! Alle Werke mal ") + De(RauschFaktor(), 1) + TEXT(" für 25 Sekunden"); }
	if (R < .7f) { HandRausch = 15; return TEXT("Goldene Hände! Handgriffe mal ") + De(4 * (1 + KGold), 0) + TEXT(" für 15 Sekunden"); }
	const FKzZahl X = (Rate(Engpass()) * (120 * (1 + KGold)) + Griff(WMontage) * 30) * Lohn(); Geld = Geld + X; return TEXT("Ein Gönner zahlt ") + Fmt(X) + TEXT(" Francs");
}
double FKzStand::BaumPreis(int32 I) const { return FMath::FloorToDouble(Kz::Baum[I].C * FMath::Pow(Kz::Baum[I].F, (double)Baum[I])); }
bool FKzStand::KaufeBaum(int32 I) { if (Kz::Baum[I].Max && Baum[I] >= Kz::Baum[I].Max) return false; const double P = BaumPreis(I); if (Med < P) return false; Med -= P; ++Baum[I]; return true; }
double FKzStand::MedGewinn() const { return Turm < AusstellungAb ? 0 : FMath::FloorToDouble(5 * FMath::Pow(1.35, FMath::Min(Turm - AusstellungAb, 60)) * FMath::Pow(1 + FMath::Max(0, Turm - AusstellungAb - 60) / 20.0, 3)); }
bool FKzStand::Ausstellung()
{
	const double F = MedGewinn(); if (F <= 0) return false; FKzStand A; A.Med = Med + F; A.MedGes = MedGes + F; A.Ausstellungen = Ausstellungen + 1; FMemory::Memcpy(A.Baum, Baum, sizeof(Baum));
	A.Rekord = Rekord; A.Spielzeit = Spielzeit; A.Griffe = Griffe; A.GoldGes = GoldGes; A.Gesamt = Gesamt; A.Menge = Menge; A.bPolier = bPolier; A.Zeit = Zeit; A.Zeug = Zeug; A.Lack = Lack; A.Ger[GLack] = Ger[GLack]; A.Dampf = Dampf; A.Tut = Tut; A.Masch = Masch; for (FKzMaschine& M : A.Masch) { M.L = M.T == WMontage ? 0 : 1; M.Wert = FKzZahl(); M.Aus = M.Ist = FKzZahl(); for (FKzZahl& E : M.Ein) E = FKzZahl(); } FMemory::Memcpy(A.Band, Band, sizeof(Band)); A.Netz(); const int32 V = FMath::Min(Baum[BStart], Turm - 2); *this = MoveTemp(A);
	if (V > 0) { Turm = V; Offen = V * 3; Geld = FKzZahl(1.8, 5.0 + 3.0 * (V - 1)); Mischen(); } return true;
}
void FKzStand::Polier()
{
	for (int32 V = 0; V < VerbZahl; ++V) if (Geld * (V == VHand || V == VTempo ? .1 : .5) >= VerbPreis(V)) KaufeVerb(V);
	for (int32 G = 0; G < GLack; ++G) if (Geld * .5 >= GerPreis(G)) KaufeGeraet(G);
	while (NachPlan()) {} { FKzZahl P; if (Turm == 0 && PlanFrei(PlanNaechstes(P))) return; } for (int32 N = 0; N < 25; ++N) { const int32 E = Engpass(); if (E != WMontage && !Zahl(E)) break; int32 K = 1; if (N == 0) { const FKzZahl A = Geld; Geld = A * .15; K = FMath::Max(1, MaxKauf(E)); Geld = A; } if (!Kaufe(E, K)) break; }
}
int32 FKzStand::Tick(double Dt)
{
	Spielzeit += Dt; Fliess(Dt);
	Rausch = FMath::Max(0.0, Rausch - Dt); HandRausch = FMath::Max(0.0, HandRausch - Dt); Schwung = FMath::Max(0.0, Schwung - Dt * .12); return Pruefe();
}
bool FKzStand::Abwesend(double Sek, double& T, FKzZahl& X)
{
	if (Sek < 30) return false; bHalt = false; const bool bKf = bKranFrei; bKranFrei = true; ON_SCOPE_EXIT { bKranFrei = bKf; }; T = FMath::Min(Sek, AbwesendMax()); Rausch = HandRausch = Schwung = 0; X = FKzZahl(); const double Dt = T / 400 * (.5 + .1 * Baum[BSchlaf]);
	FKzStand A = *this; A.bProbe = true; A.Teile = FKzZahl(); for (int32 I = 0; I < 480; ++I) { if (I == 320) A.Teile = FKzZahl(); A.Fliess(.5); } const FKzZahl F = A.Teile * (1 / 80.); // so viel schafft die Fabrik auf Dauer
	for (int32 I = 0; I < 400; ++I) { FKzZahl M = Min(Min(F, Rate(WMontage)) * Dt, Soll() - Teile); if (M.M <= 0) break; Teile = Teile + M; if (Teile.Log() > Soll().Log() - 1e-9) Teile = Soll(); Geld = Geld + M * Lohn(); X = X + M; Pruefe(); }
	return X >= FKzZahl(.05);
}
FString FKzStand::Packen() const
{
	FString S = TEXT("NIETE 1\n"); auto Z = [&S](const TCHAR* N, const FString& W) { S += FString::Printf(TEXT("%s %s\n"), N, *W); }; auto D = [](double X) { return FString::Printf(TEXT("%.17g"), X); }; auto G = [&D](const FKzZahl& X) { return D(X.M) + TEXT(" ") + D(X.E); };
	auto LI = [](const int32* P, int32 N) { FString W; for (int32 I = 0; I < N; ++I) W += FString::Printf(TEXT("%d "), P[I]); return W.TrimEnd(); }; auto LD = [&D](std::initializer_list<double> A) { FString W; for (double X : A) W += D(X) + TEXT(" "); return W.TrimEnd(); };
	Z(TEXT("Geld"), G(Geld)); Z(TEXT("Teile"), G(Teile)); Z(TEXT("Lager"), G(Lager[0]) + TEXT(" ") + G(Lager[1]) + TEXT(" ") + G(Lager[2]) + TEXT(" ") + G(Lager[3]) + TEXT(" ") + G(Lager[4]) + TEXT(" ") + G(Lager[5])); Z(TEXT("Turm"), FString::Printf(TEXT("%d %d"), Turm, Abschnitt)); Z(TEXT("Werke"), LI(L, WerkZahl)); Z(TEXT("Up"), LI(Up, VerbZahl)); Z(TEXT("Geraete"), LI(Ger, GeraetZahl));
	Z(TEXT("Karten"), LD({ KAlle, KHand, KLohn, KRabatt, KGold, KWerk[0], KWerk[1], KWerk[2], KWerk[3], KWerk[4], KWerk[5], KWerk[6] })); Z(TEXT("KListe"), LI(KListe, KartenZahl)); FString T; for (auto& W : Wahl) T += FString::Printf(TEXT("%d %d "), W.K, W.A); if (T.Len()) Z(TEXT("Wahl"), T.TrimEnd());
	Z(TEXT("Offen"), FString::FromInt(Offen)); Z(TEXT("Medaillen"), LD({ Med, MedGes })); Z(TEXT("Baum"), LI(Baum, BaumZahl)); Z(TEXT("Ausstellungen"), FString::FromInt(Ausstellungen)); Z(TEXT("Rekord"), D(Rekord)); Z(TEXT("Statistik"), LD({ Spielzeit, Griffe, GoldGes, Gesamt }));
	auto Kurz = [](const FKzZahl& X) { return X.M > 0 ? FString::Printf(TEXT(" %.4g %.0f"), X.M, X.E) : FString(TEXT(" 0 0")); }; for (const FKzMaschine& M : Masch) { FString Q = FString::Printf(TEXT("%d %d %d %d"), M.T, M.X, M.Y, M.L) + Kurz(M.Wert) + Kurz(M.Aus); for (const FKzZahl& E : M.Ein) Q += Kurz(E); Z(TEXT("Masch"), Q); }
	{ FString Q; for (uint8 B : Band) Q += TEXT(".>v<^+")[B]; Z(TEXT("Band"), Q); } Z(TEXT("Zeug"), FString::FromInt(Zeug)); Z(TEXT("Fuhre"), G(Fuhre[0][0]) + TEXT(" ") + G(Fuhre[0][1]) + TEXT(" ") + G(Fuhre[1][0]) + TEXT(" ") + G(Fuhre[1][1])); Z(TEXT("Tut"), FString::FromInt(Tut)); if (Lack) Z(TEXT("Lack"), FString::FromInt(Lack)); if (bSchnitt) Z(TEXT("Schnitt"), TEXT("1")); if (Dampf.Num()) Z(TEXT("Dampf"), LI(Dampf.GetData(), Dampf.Num())); Z(TEXT("Kran"), FString::FromInt(Gesetzt) + (bKranSelbst ? TEXT(" 1") : TEXT(" 0")));
	if (Knollen.Num()) { FString Q, K; bool b = false; for (uint16 T1 : Tief) { b |= T1 > 0; Q.AppendChar((TCHAR)((T1 < 75 ? '0' : 0x4E00) + T1)); } for (const FKzKnolle& N : Knollen) K += FString::Printf(TEXT(" %d"), N.N); Z(TEXT("Garten"), FString::FromInt(GSaat) + TEXT(" ") + (b ? Q : FString(TEXT("-"))) + K); } Z(TEXT("Zeit"), LexToString(Zeit)); Z(TEXT("Menge"), FString::FromInt(Menge)); Z(TEXT("Polier"), bPolier ? TEXT("1") : TEXT("0")); return S + FString::Printf(TEXT("Ende %u\n"), FCrc::StrCrc32(*S));
}
bool FKzStand::Laden(const FString& Text)
{
	const int32 P = Text.Find(TEXT("Ende "), ESearchCase::CaseSensitive, ESearchDir::FromEnd); if (!Text.StartsWith(TEXT("NIETE 1\n")) || P < 0 || (uint32)FCString::Strtoui64(*Text.Mid(P + 5), nullptr, 10) != FCrc::StrCrc32(*Text.Left(P))) return false;
	bool bKran = false; FKzStand S; TArray<FString> Zeilen, W; Text.Left(P).ParseIntoArray(Zeilen, TEXT("\n")); auto D = [&W](int32 I) { return W.IsValidIndex(I) ? FCString::Atod(*W[I]) : 0.0; }; auto LI = [&](int32* Z, int32 N) { for (int32 I = 0; I < N; ++I) Z[I] = FMath::Max(0, (int32)D(I + 1)); }; auto G = [&](FKzZahl& X, int32 I) { X.M = D(I); X.E = D(I + 1); };
	for (const FString& Z : Zeilen)
	{
		Z.ParseIntoArray(W, TEXT(" ")); if (W.Num() < 2) continue; const FString N = W[0];
		if (N == TEXT("Geld")) G(S.Geld, 1); else if (N == TEXT("Teile")) G(S.Teile, 1); else if (N == TEXT("Lager")) { for (int32 I = 0; I < 6; ++I) G(S.Lager[I], 1 + I * 2); } else if (N == TEXT("Turm")) { S.Turm = (int32)D(1); S.Abschnitt = FMath::Clamp((int32)D(2), 0, 10); }
		else if (N == TEXT("Werke")) LI(S.L, WerkZahl); else if (N == TEXT("Up")) LI(S.Up, VerbZahl); else if (N == TEXT("Masch")) { FKzMaschine M; M.T = FMath::Clamp((int32)D(1), 0, WerkZahl - 1); M.X = FMath::Clamp((int32)D(2), 1, BX - 2); M.Y = FMath::Clamp((int32)D(3), 1, BY - 2); M.L = FMath::Max(0, (int32)D(4)); G(M.Wert, 5); G(M.Aus, 7); for (int32 I = 0; I < 6; ++I) G(M.Ein[I], 9 + I * 2); if (S.Masch.Num() < 64) S.Masch.Add(M); } else if (N == TEXT("Band")) { for (int32 I = 0; I < FMath::Min(W[1].Len(), BX * BY); ++I) { static const TCHAR* Zg = TEXT(".>v<^+"); const TCHAR* Q = W[1][I] ? FCString::Strchr(Zg, W[1][I]) : nullptr; S.Band[I] = Q ? (uint8)(Q - Zg) : 0; } } else if (N == TEXT("Geraete")) LI(S.Ger, GeraetZahl); else if (N == TEXT("Karten")) { S.KAlle = D(1); S.KHand = D(2); S.KLohn = D(3); S.KRabatt = D(4); S.KGold = D(5); for (int32 I = 0; I < WerkZahl; ++I) S.KWerk[I] = D(6 + I); } else if (N == TEXT("KListe")) LI(S.KListe, KartenZahl);
		else if (N == TEXT("Wahl")) { for (int32 I = 1; I + 1 < W.Num(); I += 2) S.Wahl.Add({ FMath::Clamp((int32)D(I), 0, KartenZahl - 1), FMath::Clamp((int32)D(I + 1), 0, 6) }); } else if (N == TEXT("Offen")) S.Offen = (int32)D(1); else if (N == TEXT("Medaillen")) { S.Med = D(1); S.MedGes = D(2); }
		else if (N == TEXT("Baum")) LI(S.Baum, BaumZahl); else if (N == TEXT("Ausstellungen")) S.Ausstellungen = (int32)D(1); else if (N == TEXT("Rekord")) S.Rekord = D(1); else if (N == TEXT("Statistik")) { S.Spielzeit = D(1); S.Griffe = D(2); S.GoldGes = D(3); S.Gesamt = D(4); }
		else if (N == TEXT("Fuhre")) { for (int32 I = 0; I < 4; ++I) G(S.Fuhre[I / 2][I % 2], 1 + I * 2); } else if (N == TEXT("Tut")) S.Tut = FMath::Clamp((int32)D(1), 0, 2); else if (N == TEXT("Kran")) { bKran = true; S.Gesetzt = (int32)D(1); S.bKranSelbst = W.Num() > 2 && D(2) > 0; } else if (N == TEXT("Garten")) { S.GartenNeu(FMath::Max(1, (int32)D(1))); if (W.Num() > 2 && W[2].Len() == GN * GN) for (int32 I = 0; I < GN * GN; ++I) S.Tief[I] = (uint16)FMath::Clamp<int32>((int32)W[2][I] - (W[2][I] >= 0x4E00 ? 0x4E00 : '0'), 0, GTief); for (int32 I = 0; I < S.Knollen.Num() && I + 3 < W.Num(); ++I) S.Knollen[I].N = FMath::Clamp((int32)D(I + 3), 0, S.Knollen[I].N0); S.Sacken(); }
		else if (N == TEXT("Lack")) S.Lack = FMath::Clamp((int32)D(1), 0, LackZahl - 1); else if (N == TEXT("Schnitt")) S.bSchnitt = true; else if (N == TEXT("Dampf")) { for (int32 I = 1; I < FMath::Min(W.Num(), 40); ++I) if (const int32 Q = (int32)D(I); Q >= 0 && Q < BX * BY) S.Dampf.AddUnique(Q); }
		else if (N == TEXT("Zeug")) S.Zeug = ((int32)D(1) & ((1 << ZeugZahl) - 1)) | 1; else if (N == TEXT("Zeit")) S.Zeit = FCString::Atoi64(*W[1]); else if (N == TEXT("Menge")) S.Menge = (int32)D(1); else if (N == TEXT("Polier")) S.bPolier = D(1) > 0;
	}
	if (S.Offen > 0 && !S.Wahl.Num()) S.Mischen(); if (!S.Masch.Num()) { bool bAlt = false; for (int32 Q : S.L) bAlt |= Q > 0; if (bAlt) { const FKzStand K = S; S.MusterAus(K.L); } } S.Netz(); S.Gesetzt = bKran ? FMath::Clamp(S.Gesetzt, 0, S.KranFertig()) : S.KranFertig(); *this = MoveTemp(S); return true;
}
