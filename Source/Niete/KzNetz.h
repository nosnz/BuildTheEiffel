// Mehrspieler: gemeinsamer Baustand, Mitspieler und Suche im eigenen Netzwerk
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KzNetz.generated.h"
USTRUCT()
struct FKzMit { GENERATED_BODY() UPROPERTY() int32 Id = 0; UPROPERTY() FString Name; UPROPERTY() FVector Ort = FVector::ZeroVector; UPROPERTY() float Dreh = 0; UPROPERTY() uint8 Zeug = 0; UPROPERTY() int8 Hand = -1; };
UCLASS()
class AKzNetz : public AActor
{
	GENERATED_BODY()
public:
	AKzNetz(); virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) FString Stand; UPROPERTY(Replicated) int32 Nr = 0; UPROPERTY(Replicated) TArray<FKzMit> Leute; UPROPERTY(Replicated) float Rausch = 0; UPROPERTY(Replicated) float HandRausch = 0; UPROPERTY(Replicated) float HaltT = 0;
	UPROPERTY(Replicated) int32 GoldNr = 0; UPROPERTY(Replicated) bool bGold = false; UPROPERTY(Replicated) FVector GoldOrt = FVector::ZeroVector;
	UFUNCTION(NetMulticast, Unreliable) void AlleGriff(int32 Wer, int32 I); UFUNCTION(NetMulticast, Reliable) void AlleMelde(const FString& T, const FString& K, float Dauer); UFUNCTION(NetMulticast, Reliable) void AlleFeiern(bool bBlitz);
};
/** Gastgeber rufen einmal je Sekunde ins eigene Netzwerk, Gaeste hoeren zu */
struct FKzFund { FString Name, Adresse; int32 Leute = 1, Turm = 0; double Zeit = 0; };
class FKzRuf
{
public:
	~FKzRuf() { Aus(); } void Rufe(const FString& Name, int32 Leute, int32 Turm); void Hoere(); void Aus(); TArray<FKzFund> Funde; static FString EigeneAdresse(); static constexpr int32 Port = 7777, RufPort = 7791;
private:
	class FSocket* S = nullptr; bool bHoert = false; double Letzt = 0;
};
