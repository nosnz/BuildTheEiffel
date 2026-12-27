// Ablauf: Bildschirme, Eingabe, Spielstaende, Einstellungen
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "KzLogik.h"
#include "KzNetz.h"
#include "Engine/NetSerialization.h"
#include "KzSpiel.generated.h"
class AKzWelt; class UKzKlang; class UKzHoer; enum class EKzLaut : uint8; class SKzUI; class UTexture2D;
enum class EKzSchirm : uint8 { Haupt, Staende, Einstellungen, Ueber, Spiel, Pause, Mehr, Tasten };
struct FKzOptionen
{
	float Gesamt = .8f, Effekte = .7f, Musik = .5f, Skala = 1; float Maus = 1, Sicht = 80; bool bDrehen = false, bWackeln = true, bStumm = true, bWiss = false; int32 Sichern = 30, LetzterPlatz = -1; FString Name, Adresse; int32 Englisch = -1; /* -1 = wie Windows */
	enum { KVor, KLinks, KZurueck, KRechts, KRenn, KHoch, KArbeit, KAusbau, KBau, KPlan, KTausch, KAnsicht, KAbbau, KTafel, KWeiter, KZahl }; FKey Tasten[KZahl]; static const FKey* Standard(); FKzOptionen() { for (int32 I = 0; I < KZahl; ++I) Tasten[I] = Standard()[I]; }
};
struct FKzFloat { FString Text; FVector2D Ort; float T = 0; int32 Art = 0; };
struct FKzPlatz { bool bDa = false, bKaputt = false; FKzStand S; };
UCLASS()
class AKzSteuerung : public APlayerController
{
	GENERATED_BODY()
public:
	AKzSteuerung();
	virtual void BeginPlay() override; virtual void EndPlay(const EEndPlayReason::Type R) override; virtual void PlayerTick(float Dt) override; virtual void SetupInputComponent() override;
	FKzStand S; FKzOptionen O; EKzSchirm Schirm = EKzSchirm::Haupt, Herkunft = EKzSchirm::Haupt; int32 Platz = -1; FKzPlatz Plaetze[3];
	TArray<FKzFloat> Floats; FString Meldung, MeldungKlein; float MeldungT = 0; FString SichernText; float SichernT = 0;
	FString Frage, FrageJa, FrageNein; TFunction<void()> FrageTat, FrageNTat; void TutFrage(); bool TutWeg(FVector& Wo, FString& T) const; FString TutText() const; void TutEnde(); int32 UIStand = 0; // zaehlt hoch, wenn die Menues neu gebaut werden muessen
	UPROPERTY() TObjectPtr<AKzWelt> Welt; UPROPERTY() TObjectPtr<UKzKlang> Klang; UPROPERTY() TObjectPtr<UKzHoer> Hoer; void Laut(EKzLaut Art, float L = 1, float H = 1); void LautBei(EKzLaut Art, const FVector& Meter, float L = 1, float H = 1); void Geraeusche(float Dt, float Eff, float Mus); void SchrittTon(float L); UPROPERTY() TArray<TObjectPtr<UTexture2D>> Bilder; UPROPERTY() TArray<TObjectPtr<UTexture2D>> BilderW; UPROPERTY() TArray<TObjectPtr<UTexture2D>> BilderI; UPROPERTY() TArray<TObjectPtr<UTexture2D>> BilderZ;
	void Geh(EKzSchirm Z); void Zurueck(); void Starte(int32 P); void ZumHaupt(); void Beenden(); void Loesche(int32 P); void Fragen(const FString& T, const FString& Ja, TFunction<void()> Tat, const FString& Nein = TEXT("Abbrechen"), TFunction<void()> NTat = nullptr); void Antwort(bool bJa);
	void KaufW(int32 I); int32 KaufZahl(int32 I) const; void HandAn(int32 I); void HandAus(); int32 Hand = -1; bool bErstG = false, bAusNach = false; void KaufV(int32 V); void KaufB(int32 I); void Karte(int32 J); void Ausstellung(); void Melde(const FString& T, const FString& K = FString(), float Dauer = 3.5f);
	void Ton(int32 Art, float H = 1, float L = 1); void OptionenAnwenden(); void OptionenSichern() const; bool Sichern(); void PlaetzeLesen(); static FString Ordner(); bool bTest = false;
	FString Hinweis() const;
	// Herumlaufen, alles in Metern
	FVector Pos = FVector(104, 0, 0); FRotator Blick; float VZ = 0; bool bTafel = false, bAussen = false, bBoden = true; int32 Nah = -1; static constexpr int32 Aufzug = 9, Hantel = 7, Laufband = 8, Maschine = 10, Graben = 11, Hacken = 12, AutoHeck = 13, AutoTuer = 14, Pult = 15, Schere = 17; /* Nah: 0 Feldschmiede, 1 Werkbank, 4 Montageplatz, 5 Erz, 6 Kohle, 7/8 Training, 9 Aufzug, 10 Maschine NahM */ int32 NahM = -1, BankW = 0, BauN = -1, BauA = -1, BauZiel = -1; bool bBauOk = false; FString BauGrund;
	void BauAn(int32 N); void BauTaste(); void BauKlick(); void BauBild(); void Rechts(); void Tausche(); void KaufM(int32 I); void KaufPlan(); int32 BankWare() const; int32 KaufZahlM(int32 I) const { return S.Menge > 0 ? S.Menge : FMath::Max(1, S.MaxKaufM(I)); }
	// Mine und Ente (KzGarten.cpp), Kran (KzKran.cpp)
	FKzZahl Korb[2]; float AutoT = -1; bool bAutoHin = false; int32 GrabK = -1; FVector GrabP = FVector::ZeroVector; bool InMine() const { return Pos.X > 4000; } float HandTakt() const; void MineSchritt(FVector2D& P, float& B); void MineNah(); void MineGriff(bool bErst); void Losfahren(); void AutoFahrt(float Dt); FString MineText(bool bZwei) const; bool MinePfeil(FVector& Wo, FString& T) const; void BotMine(float Dt); float Schwarz() const { return AutoT < 0 ? 0 : AutoT < .7f ? AutoT / .7f : AutoT < 1.4f ? 1 : FMath::Max(0.f, 1 - (AutoT - 1.4f) / .7f); }
	bool bFahrt = false, bHaube = false; float FahrV = 0, FahrL = 0, FahrTon = 0, MausRuhe = 9; FVector2D FahrIn = FVector2D::ZeroVector; void Einsteigen(); void Aussteigen(bool bSofort); void FahrLauf(float Dt); FVector FahrKamera() const; FString FahrText(bool bZwei) const; static FVector StrasseB() { return FVector(212, 25, 0); }
	bool bSeil = false; float SeilV = 0; bool Winde(); void SeilLauf(const FVector& Alt, float Dt); float LiftT = -1; bool bLiftHoch = false; void LiftAn(bool bHoch); void LiftLauf(float Dt); bool bSteg = false; float EHalt = 0; /* E am Pult: kurz greift, lang steht auf */ float StegG = 0; bool StegFrei(const FVector2D& P) const; void StegLauf(float Dt); int32 StegNah() const; void StegTat(bool bF); FString StegText(bool bZwei) const; void KranSelbst(bool b); float XT = 0; int32 XId = -1; bool bPadX = false; void XHalten(float Dt);
	bool bKran = false, bKranLast = false; float PadHeb = 0; FRotator KranBl; int32 KranTurm = 0; void KranAn(bool b); void KranTat(); void KranLauf(float Dt); FString KranText(bool bZwei) const; int32 ZeugBild() const { return InMine() ? Kz::ZeugZahl + (Nah == Hacken) : ZeugHand; }
	int32 ZeugHand = 0; bool bPad = false, bPadRennt = false; FVector2D PadL = FVector2D::ZeroVector, PadR = FVector2D::ZeroVector; float PadLT = 0; TSharedPtr<class FKzPad> Pad; friend class FKzPad; void PadStart(bool b); void PadAn(bool b); void PadTaste(FKey K, bool b); FString PadText(const FString& T) const; void NimmZeug(int32 I); void KaufZ(int32 I); void KaufG(int32 I); UPROPERTY() TArray<TObjectPtr<UTexture2D>> BilderG; void SetzPolier(bool b);
	// Mehrspieler: der Gastgeber rechnet, Gaeste schicken ihm ihre Taten
	enum ETu : uint8 { TuGriff, TuWerk, TuVerb, TuBaum, TuKarte, TuZeug, TuGold, TuWeiter, TuPolier, TuGeraet, TuBau, TuMasch, TuFuell, TuPlan, TuGrab, TuHack, TuLade, TuAus, TuFahr, TuKran, TuKranArt, TuSchnitt, TuLack }; int32 NeueTaste = -1; /* wartet auf einen Tastendruck */ void TastenBinden(); void TasteSetzen(FKey K); FString TasteText(const FString& Marke) const; static FString KeyName(const FKey& K); void Sprache(int32 E); bool bFestTest = false; void BandSchnitt(); void Lackiere();
	UFUNCTION(Server, Unreliable) void ServerOrt(FVector_NetQuantize10 P, float D, uint8 Z, int8 H); UFUNCTION(Server, Reliable) void ServerName(const FString& N); UFUNCTION(Server, Reliable) void ServerTu(uint8 Art, int32 A, int32 B);
	bool Gast() const; bool Offen() const; bool Laeuftweiter() const { return Gast() || Offen(); } int32 MeineId() const; AKzSteuerung* Chef() const; bool Oeffnen(); void Beitrete(const FString& Adresse); void Senden(ETu Art, int32 A = 0, int32 B = 0); void Tue(ETu Art, int32 A, int32 B, AKzSteuerung* Wer);
	UPROPERTY() TObjectPtr<AKzNetz> Netz; FKzMit Fern; FKzRuf Ruf; static FString NetzFehler; FString NetzInfo; bool bHosten = false, bVerbunden = false;
	void AnStart(); bool Laeuft() const { return Schirm == EKzSchirm::Spiel && Frage.IsEmpty() && !bTafel; } void Tafel(); FString Einladung() const; FString Ausbau() const; bool AusbauGeht() const; bool EtageDa(int32 E) const; int32 Etage() const; bool Faehrt() const { return FahrtT >= 0 || LiftT >= 0 || bFahrt || bSteg; }
private:
	TSharedPtr<SKzUI> UI; TSharedPtr<class SWidget> UIHuelle; FKzStand Demo; double LetzteZeit = 0; float GriffT = 0, GoldT = 40, PolierT = 0, SichernUhr = 0, TonT = 0; int32 DingStand = 0;
	int32 TestN = 0; float TestT = 0; double TestMs = 0; int32 TestF = 0; bool bFilm = false, bLauf = false, bGestellt = false, bWarten = false;
	double LetzterGriff = 0; float NetzT = 0, StandT = 0, Sperre = 0; int32 NetzNr = -1, GoldNr = -1; void NetzStart(); void Abgleich(float Dt); void Rad(int32 D); void RadHoch() { Rad(-1); } void RadRunter() { Rad(1); } bool bGestelltFig = false, bGastTest = false, bHostTest = false; void NetzTest(float Dt);
	FVector FahrtA, FahrtB; float FahrtT = -1, FahrtD = 1, Schritt = 0; bool bZeiger = true, bTasten = false; float HaltT = 0; FVector Geh2 = FVector::ZeroVector; void Laufen(float Dt); void Zeiger(); void Arbeit(); void Bauen(); void Ansicht(); void Weiter(); void Tasten(float Dt); void Sprung(); void Fahr(int32 Nach); bool GoldGriff(bool bZielen); template<int32 N> void Wahl() { if (Schirm != EKzSchirm::Spiel || !Frage.IsEmpty()) return; if (BauN >= 0) { if (N < Kz::BauZahl) BauAn(N); } else if (S.Wahl.Num()) Karte(N); else NimmZeug(N); }
	void Maus(); void MausLos(); void Taste(); void Griff(bool bErst); void OptionenLesen(); void Spielen(double Dt); void Testen(float Dt); bool SchreibStand(int32 P, const FKzStand& X) const;
};
UCLASS()
class AKzModus : public AGameModeBase
{
	GENERATED_BODY()
public:
	AKzModus();
};
