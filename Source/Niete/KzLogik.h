// Build the Eiffel - Spielregeln ohne Anzeige: Zahlen, Werke, Karten, Weltausstellung, Spielstand
#pragma once
#include "CoreMinimal.h"

/** Zahl ohne Obergrenze: M * 10^E */
struct FKzZahl
{
	double M = 0, E = 0;
	FKzZahl() {}
	FKzZahl(double InM, double InE = 0);
	static FKzZahl P10(double L) { const double F = FMath::FloorToDouble(L); return FKzZahl(FMath::Pow(10.0, L - F), F); }
	double Log() const { return M > 0 ? FMath::LogX(10.0, M) + E : -1e300; }
	double Num() const { return M > 0 ? M * FMath::Pow(10.0, E) : 0; }
	FKzZahl operator+(const FKzZahl& B) const;
	FKzZahl operator-(const FKzZahl& B) const; // nie unter null
	FKzZahl operator*(const FKzZahl& B) const { return M > 0 && B.M > 0 ? FKzZahl(M * B.M, E + B.E) : FKzZahl(); }
	bool operator>=(const FKzZahl& B) const { return B.M <= 0 ? true : M <= 0 ? false : E != B.E ? E > B.E : M >= B.M; }
};

namespace Kz
{
	extern bool bWissenschaftlich;
	FString De(double X, int32 Komma);
	FString Fmt(const FKzZahl& X, bool bKomma = false);
	FString Laenge(double LogCm);
	FString Zeit(double Sek);
	enum EWerk { WOfen, WNiete, WPlatte, WTraeger, WMontage, WErz, WKohle, WerkZahl }; // die letzten beiden sind Bohrer
	struct FWerk { const TCHAR* N; const TCHAR* Ware; const TCHAR* Tat; const TCHAR* T; double Preis; };
	extern const FWerk Werk[WerkZahl];
	FString WerkName(int32 I, int32 Stufe);
	FString WareText(int32 I, const FKzZahl& X); // X in Bauteil-Einheiten: 405 kg Eisen, 140 Nieten, 2 Platten, 1 Traeger
	extern const TCHAR* AbschnittName[10];
	FString TurmName(int32 K);
	struct FVerb { const TCHAR* N; const TCHAR* T; double C, F; int32 Max; };
	enum EVerb { VHand, VPatent, VLohn, VSchwung, VGold, VTempo, VerbZahl };
	extern const FVerb Verb[VerbZahl];
	enum EKarte { KAlle, KNacht, KWerk, KHand, KLohn, KRabatt, KGold, KZeit, KartenZahl };
	extern const TCHAR* KartenName[KartenZahl];
	FString KartenText(int32 K, int32 A);
	enum EBaum { BKraft, BLohn, BStart, BAuto, BKarte, BMagnet, BSchlaf, BaumZahl };
	extern const FVerb Baum[BaumZahl];
	struct FZeug { const TCHAR* N; const TCHAR* T; double Preis, F[5]; float Takt; }; // F = Faktor je Werk, Takt = Sekunden je Handgriff
	constexpr int32 ZeugZahl = 7; extern const FZeug Zeug[ZeugZahl];
	constexpr int32 DingeFest = 36, DingeJenseits = 10, AusstellungAb = 4;
	constexpr double TurmTeile = 18038;
	enum EGeraet { GBand, GKarren, GWeiche, GKran, GSchleuder, GNest, GStrom, GAuto, GMotor, GHaenger, GLack, GeraetZahl }; extern const FVerb Geraet[GeraetZahl]; extern const TCHAR* GeraetKurz[GeraetZahl];
	// Fabrik: Raster aus 2-m-Zellen, Zelle = Y * BX + X
	constexpr int32 BX = 30, BY = 43; inline FVector2D ZellOrt(int32 C) { return FVector2D(68 + C % BX * 2, -42 + C / BX * 2); } inline int32 ZellBei(const FVector2D& P) { const int32 X = FMath::RoundToInt32((P.X - 68) / 2), Y = FMath::RoundToInt32((P.Y + 42) / 2); return X < 0 || Y < 0 || X >= BX || Y >= BY ? -1 : Y * BX + X; }
	enum { BaBand = 10, BaWeiche, BaSchieb, BaWeg, BaDampf }; constexpr int32 BauZahl = 11; struct FBauArt { int32 B, Ab; }; extern const FBauArt BauArt[BauZahl]; FString BauName(int32 B); FString BauText(int32 B); constexpr double BandPreis = 6, WeichenPreis = 30;
	double Bedarf(int32 T, int32 W); int32 WareVon(int32 T); bool Gesperrt(int32 X, int32 Y); extern const TCHAR* WarenName[6]; inline int32 HalbM(int32 T) { return T == WMontage ? 2 : 1; } extern const int32 AderX, AderY[4];
	struct FDing { FString N; double L; };
	constexpr int32 LackZahl = 8, StimmZahl = 5; /* Neues je Turm: 1 Dampfmaschine, 2 Edelsteine, 3 Luftschiff, danach wechselnde Tage */ extern const TCHAR* StimmName[StimmZahl]; extern const TCHAR* StimmText[StimmZahl]; void NeuText(int32 Turm, FString& N, FString& T);
	FDing Ding(int32 I);
	int32 DingeUnter(double L);
	inline int32 DingModell(int32 I) { return I < DingeFest ? I : DingeFest + (I - DingeFest) % DingeJenseits; }
}

// Garten mit der Mine: Hoehenfeld aus 45 x 45 Punkten, alle 50 cm, Tiefe in 5-cm-Schritten. Meter ab Gartenmitte der Karte
namespace Kz { constexpr int32 GN = 45, GTief = 10000 /* 500 m */, GErde = 40 /* so weit rutscht Erde nach, darunter steht der Fels */; constexpr float GX0 = -14, GY0 = -11, GSchritt = .5f; constexpr double Nutzlast = 475. / 405; }
struct FKzKnolle { float X = 0, Y = 0, Z = 0, Gr = .5f, Z0 = 0; uint8 W = 0; int32 N = 0, N0 = 1; float Jetzt() const { return Gr * (.42f + .58f * N / FMath::Max(1, N0)); } }; // W: 0 Erz, 1 Kohle; N = Schlaege bis nichts mehr da ist
struct FKzWahl { int32 K = 0, A = 0; };

struct FKzMaschine { int32 T = 0, X = 0, Y = 0, L = 1; FKzZahl Wert, Ein[6], Aus, Ist; uint8 Stau = 0; int32 Fehlt = -1; int32 Dampf = 0; /* Dampfmaschinen in der Naehe */ }; // Stau: 1 = es fehlt Ware Fehlt, 2 = Ausgang voll, 3 = Band zu langsam
struct FKzLinie { int32 Von = 0; TArray<int32> Nach; struct FZelle { int32 C, Her, Tief; }; TArray<FZelle> Zellen; float Lauf = 0, An = 0; bool bFalsch = false, bVoll = false; };
struct FKzStand
{
	FKzZahl Geld, Lager[6], Teile;   // Francs; Vorrat von Hand: Eisen, Nieten, Platten, Traeger, Erz, Kohle; montierte Teile dieses Turms
	int32 Turm = 0, Abschnitt = 0;   // fertige Tuerme, fertige Abschnitte dieses Turms
	int32 L[Kz::WerkZahl] = {}, Up[Kz::VerbZahl] = {}, Ger[Kz::GeraetZahl] = {}; // Ger: Stufe je Geraet
	double KAlle = 0, KHand = 0, KLohn = 0, KRabatt = 0, KGold = 0, KWerk[Kz::WerkZahl] = {}; int32 KListe[Kz::KartenZahl] = {};
	int32 Offen = 0; TArray<FKzWahl> Wahl;
	double Med = 0, MedGes = 0; int32 Baum[Kz::BaumZahl] = {}; int32 Ausstellungen = 0;
	double Rekord = -1, Rausch = 0, HandRausch = 0, Schwung = 0, Spielzeit = 0, Griffe = 0, GoldGes = 0, Gesamt = 0;
	int64 Zeit = 0; int32 Menge = 1, Zeug = 1; /* Zeug: ein Bit je gekauftem Werkzeug, der Niethammer ist immer da */ bool bPolier = true;
	bool bSpiegel = false; // Mitspieler: Abschnitte und Tuerme zaehlt nur der Gastgeber
	bool bHalt = false; // fertigen Turm stehen lassen, bis der Spieler weitermacht (nicht gespeichert)
	bool Fertig() const { return Abschnitt >= 10; } bool Steht() const; /* auch das letzte Grossteil sitzt */ bool bSchnitt = false; /* das rote Band ist durch */ FKzZahl FeierLohn() const; bool Schneide(double Anteil_);
	bool NeuDa(int32 K) const { return Turm >= K || Ausstellungen > 0; } int32 Stimmung() const { return Turm >= 4 ? (Turm - 4) % Kz::StimmZahl : -1; } int32 Lack = 0; TArray<int32> Dampf; /* Zellen */ FKzZahl PreisDampf() const; bool PasstDampf(int32 C) const; bool BaueDampf(int32 C); static constexpr int32 DampfWeit = 3; bool Edel(int32 K) const { return NeuDa(2) && K % 4 == 2; } FKzZahl EdelFund; /* zuletzt gefunden */
	// Fabrik (KzFabrik.cpp). Masch[0] ist immer der Montageplatz. Band: 0 leer, 1-4 Richtung, 5 Weiche. L ist die hoechste Stufe je Art
	TArray<FKzMaschine> Masch; uint8 Band[Kz::BX * Kz::BY] = {}; TArray<FKzLinie> Linien; uint32 NetzNr = 0; bool bProbe = false; mutable int32 VorJob = -1;
	bool Frei(int32 B) const; int32 MaschineBei(int32 C) const; int32 Zahl(int32 T) const; bool PasstM(int32 T, int32 C, int32 Ohne = -1) const; bool PasstWeiche(int32 C) const; FKzZahl PreisNeu(int32 T) const; bool BaueM(int32 T, int32 C); bool Schieb(int32 A, int32 B); bool Reiss(int32 C); bool Weg(int32 A, int32 B, TArray<int32>& Z) const; FKzZahl PreisWeg(const TArray<int32>& Z) const; bool BaueBand(int32 A, int32 B); bool BaueWeiche(int32 C);
	void Netz(); void Zaehl(); void Uebernimm(const FKzStand& A); FKzZahl Puffer(const FKzMaschine& M) const; FKzZahl BandKraft() const; void Fliess(double Dt); bool Fuell(int32 I); FKzZahl Fluss() const; FKzZahl RateM(const FKzMaschine& M) const; double RoheM(int32 T, int32 St) const;
	int32 PlanNaechstes(FKzZahl& P) const; int32 PlanSuche(FKzZahl& P) const; mutable uint32 PlanK = 0; mutable int32 PlanI = -1; mutable FKzZahl PlanP; FString PlanName(int32 I) const; bool PlanFrei(int32 I) const; bool NachPlan(); void MusterAus(const int32* Stufen);
	int32 Schwach(int32 T) const; FKzZahl PreisM(int32 I, int32 K) const; int32 MaxKaufM(int32 I) const; bool KaufeM(int32 I, int32 K); FKzZahl Montiere(FKzZahl X);
	uint8 Stau[Kz::WerkZahl] = {};   // 1 = wartet auf Material, 2 = Lager voll (nicht gespeichert)

	FKzZahl Soll() const { return FKzZahl(Kz::TurmTeile, 3.0 * Turm); }
	// Mine und Ente (KzMine.cpp). Fuhre[Ort][Ware]: Ort 0 Baustelle, 1 Mine; Ware 0 Erz, 1 Kohle
	int32 GSaat = 1; uint16 Tief[Kz::GN * Kz::GN] = {}; TArray<FKzKnolle> Knollen; FKzZahl Fuhre[2][2]; uint32 GNr = 0; void GartenNeu(int32 Saat); float GartenZ(float X, float Y) const; bool Grabe(float X, float Y, int32 Bei = -1); void Sacken(); bool Frei(const FKzKnolle& K) const { return K.N > 0 && GartenZ(K.X, K.Y) < K.Z + K.Gr * .45f; } FKzZahl Hacke(int32 K, FKzZahl Rest); FKzZahl HackKraft() const; FKzZahl KorbMax() const; FKzZahl AutoMax() const; bool Fahre(bool bZurMine); float GartenRest() const; FKzZahl Lade(FKzZahl* Korb); FKzZahl LadeAus();
	int32 Tut = 0; /* Tutorial: 0 ohne, 1 laeuft, 2 geschafft */ int32 Gesetzt = 0; bool bKranFrei = false; bool bKranSelbst = false; bool KranAuto() const { return bKranFrei || (Ger[Kz::GKran] > 0 && !bKranSelbst); } int32 KranFertig() const; int32 KranBis() const; bool Setze(int32 Ende, bool bPunkt); int32 KranWartet() const; // Gesetzt: so viele Turmteile hat der Kran schon abgesetzt
	static constexpr double Kurve = .6; FKzZahl TeileBei(double An) const { return Soll() * FMath::Pow(FMath::Clamp(An, 0., 1.), 1 / Kurve); } // am Anfang waechst der Turm sichtbar schneller
	double Anteil() const { return Teile.M > 0 ? FMath::Clamp(FMath::Pow(10.0, (Teile.Log() - Soll().Log()) * Kurve), 0.0, 1.0) : 0; }
	double RoheRate(int32 I) const;  // log10, ohne Rausch
	FKzZahl Rate(int32 I) const;     // Bauteil-Einheiten je Sekunde
	bool Gedraenge() const;
	int32 Engpass() const;           // langsamstes Werk
	double RauschFaktor() const { return 3 * (1 + KGold); }
	FKzZahl Lohn() const;            // Francs je Bauteil
	double SchwungMax() const { return 1.5 + .25 * Up[Kz::VSchwung]; }
	FKzZahl Griff(int32 I) const;    // ein Handgriff
	FKzZahl Platz() const;           // Lagergroesse
	FKzZahl Arbeite(int32 I, FKzZahl X);
	FKzZahl Handgriff(int32 I, int32 Z = 0) { ++Griffe; Schwung = FMath::Min(1.0, Schwung + .03); return Arbeite(I, Griff(I) * (Kz::Zeug[Z].F[I < 5 ? I : 0] * 1.6 * HandF())); }
	bool KaufeZeug(int32 I) { if (I < 0 || I >= Kz::ZeugZahl || (Zeug & (1 << I)) || !(Geld >= FKzZahl(Kz::Zeug[I].Preis))) return false; Geld = Geld - FKzZahl(Kz::Zeug[I].Preis); Zeug |= 1 << I; return true; }
	int32 Vorschlag() const;         // sinnvollster Handgriff: 0 schmelzen, 1-3 Werkbank, 4 montieren, 5 Erz, 6 Kohle
	bool Geht(int32 I) const;
	FKzZahl Preis(int32 I, int32 K) const;
	int32 MaxKauf(int32 I) const;
	bool Kaufe(int32 I, int32 K);
	FKzZahl VerbPreis(int32 V) const;
	bool KaufeVerb(int32 V);
	FKzZahl GerPreis(int32 G) const;
	bool KaufeGeraet(int32 G);
	double HandTempo() const { return FMath::Min(1.6, Tempo()); } double HandF() const { return Tempo() / HandTempo(); }
	double Tempo() const { return 1 + .07 * Up[Kz::VTempo]; } // Handgriffe und Beine
	int32 Pruefe();                  // Bits: 1 = Abschnitt fertig, 2 = Turm fertig
	void Mischen();
	int32 NimmKarte(int32 J);
	FString GoldNehmen();
	double GoldAbstand() const { return 80 * FMath::Pow(.94, Up[Kz::VGold]) * (Stimmung() == 2 ? .5 : 1); }
	double BaumPreis(int32 I) const;
	bool KaufeBaum(int32 I);
	double MedGewinn() const;
	bool Ausstellung();
	void Polier();
	int32 Tick(double Dt);
	bool Abwesend(double Sek, double& T, FKzZahl& X);
	double AbwesendMax() const { return (8 + 4 * Baum[Kz::BSchlaf]) * 3600.0; }
	FString Packen() const;
	bool Laden(const FString& Text);
};
