// Alle Geraeusche aus Dateien: einzelne Schlaege, Dauertoene mit Ort und die Akkordeonmusik
#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "KzHoer.generated.h"
class USoundWave; class UAudioComponent; class USoundAttenuation;
enum class EKzLaut : uint8 { Hammer, Schaufel, Hacke, Sand, Gras, Metall, Laden, Tuer, Hupe, Bauen, Abriss, Grossteil, Haken, Knall, Rakete, Jubel, Schnitt, KranAn, KranAus, AufzugAn, AufzugAus, FrachtAn, FrachtAus, KatzeAn, KatzeAus, SeilAn, SeilAus, DrehAn, DrehAus, AutoAusErz, AutoAusKohle, AutoStoss, Zahl };
enum class EKzDauer : uint8 { Motor, Ofen, Werk, Band, Kran, Wind, Voegel, Stadt, Schacht, Menge, Aufzug, Fracht, KranKatze, KranSeil, KranDreh, Zahl };
UCLASS()
class UKzHoer : public UObject
{
	GENERATED_BODY()
public:
	void Los(AActor* A);                                                   // laedt alles, Fehlendes steht in Fehlt
	void Laut(EKzLaut Art, float L = 1, float H = 1, const FVector* Wo = nullptr); // Wo in Zentimetern, ohne Ort spielt es direkt am Ohr
	void Dauer(EKzDauer Art, float L, float H = 1, const FVector* Wo = nullptr);   // jedes Bild neu setzen, sonst klingt es aus
	void Tick(float Dt, float Effekte, float Musik);
	int32 Fehlt = 0, Gespielt[(int32)EKzLaut::Zahl] = {}; float Pegel(EKzDauer A) const { return Ist[(int32)A]; } int32 Stueck = -1;
private:
	static constexpr int32 NL = (int32)EKzLaut::Zahl, ND = (int32)EKzDauer::Zahl;
	UPROPERTY() TArray<TObjectPtr<USoundWave>> Wellen; int32 Ab[NL] = {}, An[NL] = {}, Letzter[NL] = {}; double Zuletzt[NL] = {};
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Lauf; UPROPERTY() TArray<TObjectPtr<USoundWave>> Lieder; UPROPERTY() TObjectPtr<UAudioComponent> Lied; UPROPERTY() TObjectPtr<USoundAttenuation> Ferne; UPROPERTY() TObjectPtr<AActor> Wirt;
	bool bMechanikLauf[ND] = {}; float IstHoch[ND] = {};
    float Soll[ND] = {}, Ist[ND] = {}, Hoch[ND] = {}, Eff = 0, LiedT = 1.5f, LiedLauf = 0;
};
