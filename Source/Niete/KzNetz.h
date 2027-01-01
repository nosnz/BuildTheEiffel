// Mehrspieler: gemeinsamer Baustand, Mitspieler und Suche im eigenen Netzwerk
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KzBusSeats.h"
#include "KzNetz.generated.h"
// Transient visual pose only, sent with the same authoritative player snapshot.
// 0-3: lowering/ascent/transfer/landing; 4: parked, 255: absent.
USTRUCT()
struct FKzWinchNet { GENERATED_BODY() UPROPERTY() uint8 Phase=255; UPROPERTY() int32 Saat=0; UPROPERTY() FVector Basis=FVector::ZeroVector; UPROPERTY() FVector Kopf=FVector::ZeroVector; UPROPERTY() FVector Haken=FVector::ZeroVector; UPROPERTY() float Winkel=0; bool Sichtbar() const { return Phase<=4; } bool Fahrt() const { return Phase<4; } };
USTRUCT()
struct FKzMit { GENERATED_BODY() UPROPERTY() int32 Id = 0; UPROPERTY() FString Name; UPROPERTY() FVector Ort = FVector::ZeroVector; UPROPERTY() float Dreh = 0; UPROPERTY() uint8 Zeug = 0; UPROPERTY() int8 Hand = -1; UPROPERTY() FKzWinchNet Winde; };
// Single session-owned vehicle. Seat zero is the driver; seven further seats
// follow exactly the same world pose. All fields are authored by the host.
USTRUCT()
struct FKzBusNet {
 GENERATED_BODY()
 UPROPERTY() bool bAktiv=false;
 UPROPERTY() uint8 Zone=0;
 UPROPERTY() FVector Ort=FVector::ZeroVector;
 UPROPERTY() float Dreh=0;
 UPROPERTY() FVector Haenger=FVector::ZeroVector;
 UPROPERTY() float HaengerDreh=0;
 UPROPERTY() float Tempo=0;
 UPROPERTY() float Lenk=0;
 UPROPERTY() float LenkInput=0;
 UPROPERTY() float Nick=0;
 UPROPERTY() float Roll=0;
 UPROPERTY() float Reise=-1;
 UPROPERTY() int32 Revision=0;
 UPROPERTY() TArray<int32> Sitze;
 FKzBusNet(){Sitze.Init(INDEX_NONE,KzBusSeats::Max);}
};
USTRUCT()
struct FKzCraneNet
{
 GENERATED_BODY()
 UPROPERTY() int32 Turm=-1;
 UPROPERTY() int32 Placed=0;
 UPROPERTY() int32 Module=-1;
 UPROPERTY() int32 AutoNext=0;
 UPROPERTY() bool bManual=false;
 UPROPERTY() bool bHidden=false;
 UPROPERTY() float G=0;
 UPROPERTY() float R=52;
 UPROPERTY() float Z=16;
 UPROPERTY() float Height=50;
 UPROPERTY() float Scale=1;
 UPROPERTY() float Phase=-1;
 UPROPERTY() FVector Load=FVector::ZeroVector;
 UPROPERTY() FVector Velocity=FVector::ZeroVector;
 UPROPERTY() FVector Placement=FVector::ZeroVector;
};
UCLASS()
class AKzNetz : public AActor
{
	GENERATED_BODY()
public:
	AKzNetz(); virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	UPROPERTY(Replicated) FKzBusNet Bus;
 UPROPERTY(Replicated) FKzCraneNet KranPose;
 UPROPERTY(Replicated) int32 KranBediener=-1;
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
