// Build the Eiffel - Spielregeln ohne Anzeige: Zahlen, Werke, Karten, Weltausstellung, Spielstand
#pragma once
#include "CoreMinimal.h"
#include "KzSkillTree.h"
#include "KzPlayerTraining.h"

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
	constexpr int32 ZeugZahl = 7, GrabStufen = 4, ZeugAlle = ZeugZahl + 2 * (GrabStufen + 1); /* danach Schaufeln und Hacken im Wechsel */ FString ZeugNetz(int32 I); extern const TCHAR* GrabName[2][GrabStufen + 1]; extern const FZeug Zeug[ZeugZahl];
	constexpr int32 DingeFest = 36, DingeJenseits = 10, AusstellungAb = 4;
	constexpr double TurmTeile = 18038;
	enum EGeraet { GBand, GKarren, GWeiche, GKran, GSchleuder, GNest, GStrom, GAuto, GMotor, GHaenger, GLack, GSchaufel, GHacke, GHelm, GLampe, GFrachtLift, GRucksack, GeraetZahl }; extern const FVerb Geraet[GeraetZahl]; extern const TCHAR* GeraetKurz[GeraetZahl];
	// Fabrik: Raster aus 2-m-Zellen, Zelle = Y * BX + X
	constexpr int32 BX = 30, BY = 43; constexpr int32 RohQuelle0=BX*BY; inline bool IstRohQuelle(int32 C){return C>=RohQuelle0&&C<RohQuelle0+2;} inline int32 RohEinlass(int32 Art){return (Art?10:12)*BX+BX-1;} inline FVector2D ZellOrt(int32 C) { return FVector2D(68 + C % BX * 2, -42 + C / BX * 2); } inline int32 ZellBei(const FVector2D& P) { const int32 X = FMath::RoundToInt32((P.X - 68) / 2), Y = FMath::RoundToInt32((P.Y + 42) / 2); return X < 0 || Y < 0 || X >= BX || Y >= BY ? -1 : Y * BX + X; }
	enum { BaBand = 10, BaWeiche, BaSchieb, BaWeg, BaDampf, BaHandOfen, BaHandBank }; inline bool IstHandBau(int32 Art){return Art==BaHandOfen||Art==BaHandBank;} inline int32 BauNetzKodieren(int32 Art,int32 Von,int32 Dreh=-1){return (Art+100*(Dreh+1))*10000+FMath::Max(0,Von);} inline bool BauNetzLesen(int32 Wert,int32 Ziel,int32& Art,int32& Von,int32& Dreh){if(Wert<0||Ziel<0||Ziel>=BX*BY)return false;const int32 Code=Wert/10000;Art=Code%100;Dreh=Code/100-1;Von=Wert%10000;return Dreh>=-1&&Dreh<=3&&(Art<WerkZahl||(Art>=BaBand&&Art<=BaHandBank))&&(Dreh<0||Art<WMontage||Art==BaSchieb||IstHandBau(Art))&&(Von<BX*BY||(Art==BaBand&&IstRohQuelle(Von)));} constexpr int32 BauZahl = 13; struct FBauArt { int32 B, Ab; }; extern const FBauArt BauArt[BauZahl]; FString BauName(int32 B); FString BauText(int32 B); constexpr double BandPreis = 6, WeichenPreis = 30;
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

struct FKzMaschine { int32 T = 0, X = 0, Y = 0, L = 1; FKzZahl Wert, Ein[6], Aus, Ist; uint8 Stau = 0; int32 Fehlt = -1; int32 Dampf = 0; /* Dampfmaschinen in der Naehe */ int32 Dreh = 0; /* Vierteldrehungen, 0..3 */ }; // Stau: 1 = es fehlt Ware Fehlt, 2 = Ausgang voll, 3 = Band zu langsam
struct FKzLinie { int32 Von = 0; TArray<int32> Nach; struct FZelle { int32 C, Her, Tief; bool bNutzbar=false; }; TArray<FZelle> Zellen; float Lauf = 0, An = 0; bool bFalsch = false, bVoll = false; };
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
	bool NeuDa(int32 K) const { return Turm >= K || Ausstellungen > 0; } int32 Stimmung() const { return Turm >= 4 ? (Turm - 4) % Kz::StimmZahl : -1; } int32 Lack = 0; TArray<int32> Dampf; /* Zellen */ TArray<FKzZahl> DampfWert; /* so viel wurde je Dampfmaschine bezahlt, gleiche Reihenfolge */ FKzZahl PreisDampf() const; bool PasstDampf(int32 C) const; bool BaueDampf(int32 C); static constexpr int32 DampfWeit = 3; bool Edel(int32 K) const { return NeuDa(2) && K % 4 == 2; } FKzZahl EdelFund; /* zuletzt gefunden */
	// Fabrik (KzFabrik.cpp). Masch[0] ist immer der Montageplatz. Band: 0 leer, 1-4 Richtung, 5 Weiche. L ist die hoechste Stufe je Art
	TArray<FKzMaschine> Masch; uint8 Band[Kz::BX * Kz::BY] = {}; bool RohAus[2]={false,false}; int32 LinienWare(const FKzLinie& Li) const; TArray<FKzLinie> Linien; uint32 NetzNr = 0; bool bProbe = false; mutable int32 VorJob = -1;
	static constexpr int32 WerkZelle0=13*Kz::BX+23, WerkZelle1=29*Kz::BX+23; static constexpr int32 HandWerkMax=8;
	int32 WerkZelle[HandWerkMax]={WerkZelle0,WerkZelle1,-1,-1,-1,-1,-1,-1}; int32 WerkDreh[HandWerkMax]={};
	bool HatHandWerk(int32 H) const {return H>=0&&H<HandWerkMax&&WerkZelle[H]>=0&&WerkZelle[H]<Kz::BX*Kz::BY;}
	int32 HandWerkErstes(int32 Art) const; int32 HandWerkFrei(int32 Art) const;
	FVector HandWerkOrt(int32 H) const; FKzZahl HandWerkPreis(int32 H) const;
	bool BaueHandWerk(int32 Art,int32 C,int32 Dreh); bool ReissHandWerk(int32 H); bool HandWerkValid() const;
	 FVector AktOrt(int32 I) const; int32 HandWerkBei(int32 C) const; bool Gesperrt(int32 X,int32 Y,int32 Ohne=-1) const; bool PasstHandWerk(int32 I,int32 C) const; bool Frei(int32 B) const; int32 MaschineBei(int32 C) const; int32 Zahl(int32 T) const; bool PasstM(int32 T, int32 C, int32 Ohne = -1) const; bool PasstWeiche(int32 C) const; FKzZahl PreisNeu(int32 T) const; bool BaueM(int32 T, int32 C, int32 Dreh = 0); bool Schieb(int32 A, int32 B, int32 Dreh = -1); bool Reiss(int32 C); bool Weg(int32 A, int32 B, TArray<int32>& Z) const; FKzZahl PreisWeg(const TArray<int32>& Z) const; bool BaueBand(int32 A, int32 B); bool BaueWeiche(int32 C);
	void Netz(); void Zaehl(); void Uebernimm(const FKzStand& A); FKzZahl Puffer(const FKzMaschine& M) const; FKzZahl BandKraft() const; void Fliess(double Dt); bool Fuell(int32 I); FKzZahl Fluss() const; FKzZahl RateM(const FKzMaschine& M) const; double RoheM(int32 T, int32 St) const;
	int32 PlanNaechstes(FKzZahl& P) const; int32 PlanSuche(FKzZahl& P) const; mutable uint32 PlanK = 0; mutable int32 PlanI = -1; mutable FKzZahl PlanP; FString PlanName(int32 I) const; bool PlanFrei(int32 I) const; bool NachPlan(); void MusterAus(const int32* Stufen);
	int32 Schwach(int32 T) const; FKzZahl PreisM(int32 I, int32 K) const; int32 MaxKaufM(int32 I) const; bool KaufeM(int32 I, int32 K); FKzZahl Montiere(FKzZahl X);
	uint8 Stau[Kz::WerkZahl] = {};   // 1 = wartet auf Material, 2 = Lager voll (nicht gespeichert)

	FKzZahl Soll() const { return FKzZahl(Kz::TurmTeile, 3.0 * Turm); }
	// Mine und Ente (KzMine.cpp). Fuhre[Ort][Ware]: Ort 0 Baustelle, 1 Mine; Ware 0 Erz, 1 Kohle
	int32 GSaat = 1; uint16 Tief[Kz::GN * Kz::GN] = {}; TArray<FKzKnolle> Knollen; FKzZahl Fuhre[2][2]; uint32 GNr = 0; void GartenNeu(int32 Saat); float GartenZ(float X, float Y) const; bool Grabe(float X, float Y, int32 Bei = -1); void Sacken(); bool Frei(const FKzKnolle& K) const; FKzZahl Hacke(int32 K, FKzZahl Rest); FKzZahl HackKraft() const; FKzZahl KorbMax() const; FKzZahl AutoMax() const; bool Fahre(bool bZurMine); float GartenRest() const; FKzZahl Lade(FKzZahl* Korb); FKzZahl LadeAus();
	// True 3D terrain: implicit solid rock below ground, sparse sorted vertical air spans.
	// Existing 5 cm heightfield is preserved as the original surface excavation.
	static constexpr int32 MineDepthCells = 1000, MineWidthCells = Kz::GN-1, MineMaxSpans = 4096;
	TMap<int32,TArray<FIntPoint>> MineAir;
	bool MineVoxelMode() const { return !MineAir.IsEmpty(); }
	// The active plot is simulated; inactive plots are compact, validated, disk-only snapshots.
	static constexpr int32 MinePlotMax=8;
	int32 MinePlotActive=1, MinePlotCount=1, MinePlotSeedBase=0;
	FString MinePlotArchive[MinePlotMax]; float MinePlotRestCache[MinePlotMax]={}; int32 MinePlotLampCache[MinePlotMax]={};
	FKzZahl MinePlotPrice() const; float MinePlotRest(int32 Id) const; int32 MinePlotLampTotal() const;
	bool MinePlotSelect(int32 Id,bool bPurchase); FString MinePlotCapture() const; bool MinePlotRestore(const FString& Data);
	FString MinePlotPack(bool bNetz) const; bool MinePlotReadArchive(int32 Id,const FString& Data); bool MinePlotValidate(bool bNetz) const;
	void MinePlotCopyPersistent(const FKzStand& From);
	int32 MineColumn(float X,float Y) const;
	void MineAirSpans(int32 Column,TArray<FIntPoint>& Air) const;
	bool MineSolid(float X,float Y,float Z) const;
	float MineSurface(float X,float Y) const;
	float MineFloor(float X,float Y,float RefZ) const;
	float MineCeiling(float X,float Y,float RefZ) const;
	bool MineFits(float X,float Y,float Feet,float Height=1.48f,float Radius=.29f) const;
	float MineBodyFloor(float X,float Y,float Feet,float Radius=.29f) const;
	bool MineRecoverBody(FVector& Local,float Height=1.48f,float Radius=.29f) const;
	float MineSweepHeight(float X,float Y,float From,float To,float Height=1.48f,float Radius=.29f) const;
	bool MineSky(float X,float Y,float Z) const;
	bool MineBodySky(float X,float Y,float Feet,float Radius=.29f) const;
	bool MineHoistLanding(const FVector& Local,FVector& Landing,FVector& Base) const;
	bool MineCarve(float X,float Y,float Z); bool MineRay(const FVector& Origin,const FVector& Direction,float Reach,FVector& Hit,float& Distance) const; bool MineDigProtected(const FVector& Hit) const; bool MineCanWalk(const FVector& Local,float Reach=.36f) const; bool MineRescue(FVector& Local,bool& bEntrance) const;
	FString MineAirPack() const;
	bool MineAirLoad(const FString& Text);
	uint32 MineAirHash() const;
	// Disk-only personal basket snapshot; the controller owns the active basket.
	FKzZahl KorbSicherung[2];
	TArray<FVector> MinenLampen; FKzZahl Fracht[2]; FVector FrachtOrt = FVector::ZeroVector; float FrachtRest=0, FrachtDauer=0;
    enum EFrachtPhase : uint8 { FrachtOben, FrachtRunter, FrachtUnten, FrachtHoch };
    int32 FrachtPhase=FrachtOben;
    FVector FrachtBasis=FVector::ZeroVector;
    bool bFrachtAutoMine=false;
    bool FrachtRufen(const FVector& P); bool FrachtRueckruf(const FVector& P);
    bool FrachtNahOben(const FVector& P) const; bool FrachtAutoDa() const;
    bool FrachtBlockiert() const; float FrachtKorbZ() const;
    void FrachtRestore(bool bNeuePhase);
	bool LampeSetzen(const FVector& P); FKzZahl FrachtLaden(FKzZahl* Korb,const FVector& P); void FrachtTick(float Dt); FKzZahl FrachtEntladen();
	float MineWorkClock = 0, MineHaulClock = 0; // ephemeral host-side timers; earned inventory is saved normally
	int32 MineWorkerModes[5] = {}; // 0=both, 1=ore, 2=coal; shared persistent assignments
	bool MineWorkerSet(int32 Slot,int32 Mode); void MineWorkerTargets(int32 (&Targets)[5]) const;
	int32 MineWorkerTarget(int32 Slot) const; void MineAutomationTick(float Dt);
	// Independent staff at the two movable hand-workstations. Jobs: -1 idle, 0 furnace, 1..3 workbench recipes.
	static constexpr int32 HandStaffMax=12;
	int32 HandStaffCount=0, HandStaffJob[HandStaffMax]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}, HandStaffPlace[HandStaffMax]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
	float HandStaffClock[HandStaffMax]={}, HandStaffSwing[HandStaffMax]={}; int32 HandStaffStatus[HandStaffMax]={}; uint32 HandStaffPulse[HandStaffMax]={};
	int32 HandStaffAt(int32 H,int32 Ohne=-1) const; int32 HandStaffCapacity(int32 H) const {return (H&1)?3:2;}
	static int32 HandStaffCode(int32 H,int32 Job){return 4+H*4+Job;}
	
	FKzZahl HandStaffPrice() const; bool HandStaffHire(int32 Slot); bool HandStaffAssign(int32 Slot,int32 Job); int32 HandStaffNextJob(int32 Slot) const; void HandStaffTick(float Dt); bool HandStaffValidate() const;
	static int32 HandStaffStation(int32 Job){return Job==0?0:Job>=1&&Job<=3?1:-1;}
	double MineDigTempo() const { return 1+.12*SkillRanks[Kz::SKShovelSpeed]; } double MineDigRadius() const { return 1+.15*SkillRanks[Kz::SKShovelRadius]; }
	int32 Train[2] = {}; int32 TrainXP[2] = {}; TMap<FString,FKzPlayerTraining> GuestTrain; int32 SkillRanks[Kz::SkillCount] = {};
	int32 SkillLevel(int32 I) const; int32 SkillMax(int32 I) const; FKzZahl SkillPreis(int32 I) const; bool SkillFrei(int32 I) const; bool SkillKaufbar(int32 I) const; bool SkillTraining(int32 I) const; bool SkillKaufen(int32 I); bool TrainGain(int32 I); int32 TrainXPGoal(int32 I) const; int32 TrainXPAdd(int32 I,int32 XP); double GehTempo() const;
	double MineFaktor() const { return (1+.08*SkillRanks[Kz::SKOre])*(1+.06*SkillRanks[Kz::SKMine]); } double KorbFaktor() const { return FMath::Pow(1.35,Ger[Kz::GRucksack])*(1+.08*SkillRanks[Kz::SKCarry]); } double TransportFaktor() const { return 1+.05*SkillRanks[Kz::SKTransport]; }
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
	FKzZahl Handgriff(int32 I, int32 Z = 0) { if(I<0||I>=Kz::WerkZahl||(I<4&&HandWerkErstes(I>0)<0)||Z<0||Z>=Kz::ZeugZahl||!(Zeug&(1<<Z)))return FKzZahl(); ++Griffe; Schwung = FMath::Min(1.0, Schwung + .03); return Arbeite(I, Griff(I) * (Kz::Zeug[Z].F[I < 5 ? I : 0] * 1.6 * HandF())); }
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
	double HandTempo() const; double HandF() const { return Tempo() / FMath::Min(1.6,Tempo()); }
	double Tempo() const { return 1 + .07 * Up[Kz::VTempo]; } // Handgriffe und Beine
	int32 Pruefe();                  // Bits: 1 = Abschnitt fertig, 2 = Turm fertig
	void Mischen();
	int32 NimmKarte(int32 J);
	FString GoldNehmen();
	double GoldAbstand() const { return 80 * FMath::Pow(.95, SkillRanks[Kz::SKGold]) * FMath::Pow(.94, Up[Kz::VGold]) * (Stimmung() == 2 ? .5 : 1); }
	double BaumPreis(int32 I) const;
	bool KaufeBaum(int32 I);
	double MedGewinn() const;
	bool Ausstellung();
	void Polier();
	int32 Tick(double Dt);
	bool Abwesend(double Sek, double& T, FKzZahl& X);
	double AbwesendMax() const { return (8 + 4 * Baum[Kz::BSchlaf]) * 3600.0; }
	FString Packen(const FKzZahl* PersoenlicherKorb=nullptr,bool bNetz=false) const;
	bool Laden(const FString& Text,bool bNetz=false);
};
