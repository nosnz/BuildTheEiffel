// Alles Sichtbare: Turm, Werke, Helfer, fliegende Teile, Vergleichsobjekte, Himmel, Kamera
#pragma once
#if !UE_BUILD_SHIPPING
struct FKzMess { static inline double Z[16] = {}; static inline const TCHAR* N[16] = {}; int32 I; double T; FKzMess(int32 J, const TCHAR* Na) : I(J), T(FPlatformTime::Seconds()) { N[J] = Na; } ~FKzMess() { Z[I] += FPlatformTime::Seconds() - T; } static FString Aus(int32 F) { FString X; for (int32 J = 0; J < 16; ++J) if (N[J]) { X += FString::Printf(TEXT(" %s %.2f"), N[J], Z[J] * 1000 / FMath::Max(1, F)); Z[J] = 0; } return X; } };
#define KZMESS(I, N) FKzMess Mess##I(I, TEXT(N))
#else
struct FKzMess { static FString Aus(int32) { return FString(); } };
#define KZMESS(I, N)
#endif
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KzLogik.h"
#include "Components/StaticMeshComponent.h"
#include "KzWelt.generated.h"
class UProceduralMeshComponent; class UInstancedStaticMeshComponent; class UStaticMeshComponent; class UStaticMesh; class UCameraComponent; class UDirectionalLightComponent; class USkyLightComponent; class UMaterialInstanceDynamic; class UExponentialHeightFogComponent;
struct FKzFigur { int32 Id = 0; FString Name; FVector Soll = FVector::ZeroVector, Ist = FVector::ZeroVector; float SollDreh = 0, Dreh = 0, Gang = 0, Tempo = 0, Schlag = 0, Arbeit = 0; int32 Zeug = 0, Hand = -1; bool bIch = false; }; // Meter
struct FKzSchild { FString Text; FVector Ort; float Staerke = 0; };
UCLASS()
class AKzWelt : public AActor
{
	GENERATED_BODY()
public:
	AKzWelt();
	virtual void BeginPlay() override;
	void Neu(const FKzStand& S);                  // ohne Uebergang auf diesen Stand springen
	void Zeige(const FKzStand& S, float Dt);      // ein Bild
	void Griff(int32 I);                          // ein Handgriff an Werk I (4 = Montage)
	static const TArray<int32>& ModulGrenzen(); bool TurmRuht() const { return Ueb < 0; } int32 StadtStufe() const { return StadtK; }
	static constexpr float W = 33000.f / 3600; // Szene mal W = echte Zentimeter
	static FVector AktOrt(int32 I); /* Meter: 0 Feldschmiede, 1-3 Werkbank, 4 Montageplatz, 5 Erz, 6 Kohle */ int32 GeistB = -1, GeistA = -1, GeistC = -1; bool bGeistOk = false; TArray<int32> GeistWeg; void Bauknall(const FVector2D& O); void MaschPuls(int32 I) { if (MAkt.IsValidIndex(I)) MAkt[I] = 1.5f; } FVector WerkOrt(int32 I) const; FVector HakenOrt() const { return KTeil.Num() > 2 ? KTeil[2]->GetRelativeLocation() * W / 100 : FVector::ZeroVector; } static FVector TrainOrt(int32 I) { return FVector(124, I ? 7 : -7, 0); } bool BandBei(const FVector2D& P, FVector2D& Zug) const; /* Meter */ FVector WerkOrtW(int32 I) const { return AktOrt(I) * 100; } static FVector PlatzOrt(); static FVector PultOrt(); UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Rampen;
	bool bLauf = false, bVonAussen = false; FVector Augen, Fuesse; FRotator Blick; float Gang = 0, Weite = 80; FVector KabineOrt = FVector(70, -47, .1f) * 100; // gesetzt vom Spieler, in Zentimetern
	TArray<FKzFigur> Figuren; int32 MeinZeug = 0; float SchlagT = 9, SchlagVor = -1, SchlagD = .8f, SchwW = 0, SchwA = 0, WechselT = 9; bool bGraebt = false, bSchlagLos = false; int32 ZeugAlt = -1; FRotator BlickAlt = FRotator::ZeroRotator; FVector2D Traeg = FVector2D::ZeroVector; UPROPERTY() TObjectPtr<UStaticMeshComponent> Klumpen; static FLinearColor Tuch(int32 Id); void GoldSetze(const FVector& P) { GoldP = P; GoldT = 0; }
	static FVector MineO() { return FVector(6000, 0, 0); } static FVector AutoOrt(bool bM, int32 Was); static FVector WagenO[2]; static float WagenG[2]; static void WagenZurueck(); static FVector HaengO[2]; static float HaengG[2]; static bool bHaenger; static void HaengLauf(bool bGerade); float WagenNick = 0, WagenRoll = 0, WagenHub = 0, WagenLenk = 0, NickZ = 0, RollZ = 0, NickV = 0, RollV = 0, HubV = 0, TuerA = 0, StossS = 0; FVector StossO = FVector::ZeroVector; struct FRoll { FVector O = FVector::ZeroVector; float W = 0; }; TMap<int32, FRoll> Rollen; FTransform WagenT(int32 I) const; void WagenTeile(const TArray<FTransform>& Andere, const TArray<FLinearColor>& F, const TArray<float>& Auf, int32 Lack, float Dt); UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> WagenK; bool bImAuto = false; TArray<FTransform> FahrE; float LiftZ = .1f; static FVector LiftOrt() { return FVector(2.15, 0, .1); } UPROPERTY() TObjectPtr<UStaticMeshComponent> LiftK; UPROPERTY() TObjectPtr<UStaticMeshComponent> LiftF; void MineStaub(const FVector& P, int32 Art); int32 MineZielK = -1;
	// Was herumsteht (KzLager.cpp)
	struct FHind { FVector2D O, Mi = FVector2D::ZeroVector, H; float G = 0; int32 K = -1, I = -1; bool bWeg = false, bMine = false; TArray<int32> Zellen; }; static TArray<FHind> Hinder; static bool LagerSchieb(FVector2D& P, float R); void LagerBau(); void Lager(const FKzStand& S, float Dt); UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> LagerK; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Tauben; TArray<int32> LagerZ; uint32 LagerNr = 0; float TaubT[5] = { 99, 99, 99, 99, 99 };
	// Eroeffnungsfeier, Luftschiff und Dampfmaschinen (KzFeier.cpp)
	static FVector FeierOrt() { return FVector(50, 0, .05); } TFunction<void(int32, const FVector&)> BeimFest; /* 0 Rakete, 1 Knall */ float FeierT = -1, SchiffT = -1; bool bSchiff = false; bool GoldFest() const { return SchiffT < 0 || SchiffT > 11.5f; }
	// Kran zum Selberfahren (KzKran.cpp)
	struct FModul { int32 A = 0, B = 0; FVector Pv = FVector::ZeroVector; float Gr = 1, Hoch = 0; };
	static FVector SlotOrt(int32 Teil); struct FKranH { bool bHaengt = false; float G = 0, R = 52, Z = 16, vG = 0, vR = 0, vZ = 0, Sk = 1, Von = 0; FVector2D Pend = FVector2D::ZeroVector, PV = FVector2D::ZeroVector, HV = FVector2D::ZeroVector; FModul M; } KH; bool bKranAn = false; void KranSteuer(float Dreh, float Lauf, float Heb, float Dt); int32 KranGreif(const FKzStand& S, bool& bPunkt); bool KranNah(const FKzStand& S, float& Weit, float& Hoch) const; FVector KranZiel(const FKzStand& S) const; FVector HakenP3() const; FVector LastP() const; FVector KranKamera(bool bLast, const FRotator& B) const; static constexpr float StegT = 2; float LiftOben() const { return FMath::Max(6.f, KranH - StegT - .11f); } FVector StegOrt(float X, float Y) const { return FVector(0, 0, KranH - StegT) + FRotator(0, KH.G, 0).RotateVector(FVector(X, Y, 0)); } void KabineBau(); void KabineZeig(bool bWeg, float G); FVector ZielH = FVector::ZeroVector; bool bZielH = false; UPROPERTY() TObjectPtr<UStaticMeshComponent> Gal; UPROPERTY() TObjectPtr<UStaticMeshComponent> Kab; UPROPERTY() TObjectPtr<UStaticMeshComponent> Schirm3; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MonT; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hebel; UPROPERTY() TObjectPtr<class UTextRenderComponent> MonText;
	void Feier();                                 // Konfetti
	void Blitz();                                 // Urknall
	void GoldStart(); void GoldEnde(bool bGenommen); bool GoldDa() const { return GoldT >= 0; } FVector GoldOrt() const { return GoldP; } FVector GoldP; // in Zentimetern
	void Dreh(float Dx, float Dy) { Gier += Dx; Neig = FMath::Clamp(Neig + Dy, -80.f, -3.f); HandZeit = 6; }
	void Zoom(float D) { Abst = FMath::Clamp(Abst * FMath::Pow(.9f, D), .55f, 1.9f); }
	TArray<FKzSchild> Schilder; TFunction<void(float)> BeimAufprall; TFunction<void()> BeiNeuemTurm;
	float Versatz = 0; bool bDrehen = true, bWackeln = true; int32 AnzTurm = 0;
	static FLinearColor Farbe(int32 I); static FLinearColor TurmFarbe(int32 K);
	UPROPERTY() TObjectPtr<UCameraComponent> Kamera; UPROPERTY() TObjectPtr<class UPointLightComponent> Lampe; float Dunkel = 0; /* im Schacht */
private:
	struct FFlug { FVector A, B; float T = 0, Dauer = 1, H = 300, Gr = .3f; FLinearColor F; FVector Dr; bool bHand = false; bool bZiel = true; int32 Art = 5; };
	struct FArbeiter { FVector P; float Dreh = 0, Ph = 0, An = 1, Tempo = 0, Gang = 0; int32 Zeug = 0; FLinearColor F = FLinearColor::White; }; TArray<FArbeiter> Arbeiter;
	struct FTeil { FVector P, V; float T = 0, Dauer = 1, Gr = .1f; FLinearColor F; FVector Dr; float Sk = 1, Boden = -1; };
	struct FBandWeg { TArray<FVector> P; float Lang = 0; FVector Bei(float D, float* Dreh = nullptr, float* Neig = nullptr) const; void Fertig() { Lang = 0; for (int32 I = 1; I < P.Num(); ++I) Lang += FVector::Dist(P[I - 1], P[I]); } }; // Meter
	uint32 FabNr = 1; TArray<uint8> BandK; TArray<int32> BandLi, LinieMax; TArray<float> LinieAn, MPh, MAkt; float BandV = 2; int32 GerStufe[Kz::GeraetZahl] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; void Fabrik(const FKzStand& S, float Dt); void Geist(const FKzStand& S);
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> MaK; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> MaV; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> GeK; FTransform MaschLage(int32 T, const FVector2D& O, int32 St) const;
	void Geraete(const FKzStand& S, float Dt);
	// Vorort mit der Mine (KzGarten.cpp)
	UPROPERTY() TObjectPtr<USceneComponent> MineW; UPROPERTY() TObjectPtr<UProceduralMeshComponent> Garten; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> MineK; UPROPERTY() TObjectPtr<UStaticMeshComponent> Wagen; UPROPERTY() TObjectPtr<UStaticMeshComponent> WagenD; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Enten; uint32 GartenK = 0; bool bMine = false, bMineDa = false; void MineBau(); void Mine(const FKzStand& S, float Dt); void GartenNetz(const FKzStand& S); static float Glatt3(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3 - 2 * X); }
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Blech; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Haenger; int32 LackIst = -1;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FestK; /* Pfosten, Band, Luftschiff, Kiste, Schirm */ UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Gaeste; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> DampfK; float GastT = -1, RakT = 0, LichtS = 1, SonneS = 4.6f, StimmG = 0; int32 StimmI = -1; TArray<FVector4> Raketen; FVector SchiffP = FVector::ZeroVector; float SchiffG = 0; const FKzStand* StandZ = nullptr; void FestBau(); void Fest(const FKzStand& S, float Dt); void Stimme(const FKzStand& S, float Dt, FLinearColor& Ho, FLinearColor& Ob, float& Nebel, float& Sterne);
	void KranHand(const FKzStand& S, float Dt); void KranZeig(const FVector2D& P, float Z, bool bHaengt, const FVector& Mo, float Hoch, float Sk, bool bWeg);
	// Grossteile: am Boden zusammengebaut, dann hebt sie der Kran. Modul = Teile [ModA, ModB)
	static FModul ModulVon(int32 Teil); void Kran(const FKzStand& S, float Dt); void ZeigModul(const FModul& M, int32 Bis, float Rest, const FVector& Ort, float Sk, const FLinearColor* Geist = nullptr);
	FModul KranM; float KranT = -1, KranD = 8, KranH = 48, KranGier = 0; FVector2D HakenP = FVector2D(53, 0); float HakenZ = 12; FVector Setzort = FVector::ZeroVector; float ModSk = 1;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> GK; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> KMast; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> KTeil;
	struct FHeiss { int32 I; bool bPlatte; float T; };
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Traeger; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Platten; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> AltT; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> AltP; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Leute;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Frei; 
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> MK; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> MT;
	UPROPERTY() TMap<int32, TObjectPtr<UStaticMeshComponent>> Dinge; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Deko;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Boden; UPROPERTY() TObjectPtr<UStaticMeshComponent> Scheibe; UPROPERTY() TObjectPtr<UStaticMeshComponent> Himmel;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sonne; UPROPERTY() TObjectPtr<USkyLightComponent> Licht; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MB; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MH;
	TArray<FFlug> Fluege; TArray<FTeil> Teile; TArray<FHeiss> Heiss; TArray<FTransform> FreiT[8]; int32 FreiN[8] = {}; TArray<FLinearColor> FreiF[8]; int32 MZahl[12] = {}; 
	int32 TeileN = 0, LeuteN = -1; float Ueb = -1, UebDauer = 3, Uhr = 0, Gier = 35, Neig = -16, Abst = 1, HandZeit = 0, AbstIst = 4200, HoeheIst = 300, Ruettel = 0, GoldT = -1, GoldSeite = 1, BlitzT = -1; FVector Ziel = FVector::ZeroVector;
	UInstancedStaticMeshComponent* Schar(const FString& Netz, bool bSchatten = true); UStaticMesh* Netz(const FString& N) const;
	void Maschinen(const FKzStand& S, float Dt); void Umgebung(float Z, float Dt); void Zeig(int32 Art, const FTransform& T, const FLinearColor& F);
	void Bau(const FKzStand& S, float Dt); void Alt(int32 K); void Werke(const FKzStand& S, float Dt); void Setz(UInstancedStaticMeshComponent* C, int32 I, const FLinearColor& F, float Glut = 0) const; void Los(int32 Art, const FVector& A, const FVector& B, float Dauer, float H, float Gr, bool bZiel, bool bHand = false); void Staub(const FVector& P, const FLinearColor& F, int32 N, float V, float Sk = 1);
	void Stadt(int32 K); void StadtLeben(float Dt); int32 StadtK = -1;
	UPROPERTY() TObjectPtr<USceneComponent> Paris; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> PK; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Passanten; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Autos; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Boote; UPROPERTY() TObjectPtr<UStaticMeshComponent> Kabine; UPROPERTY() TObjectPtr<UStaticMeshComponent> PlatzNetz; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> FT; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> FZ; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Kacheln; UPROPERTY() TObjectPtr<UStaticMeshComponent> HandR; UPROPERTY() TObjectPtr<UStaticMeshComponent> HandL; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> HandZ; void Menschen(float Dt); void Haende(float Dt); UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Dunst;
};
