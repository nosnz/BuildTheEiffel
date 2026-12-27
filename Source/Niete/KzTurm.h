// Der Eiffelturm als geordnete Liste von Einzelteilen (Traeger und Platten), unten zuerst. Hoehe in der Szene: 3600 Einheiten
#pragma once
#include "CoreMinimal.h"
struct FKzTeil { FVector A, B; float Br = 10, Ho = 10; bool bPlatte = false; int32 Abschnitt = 0; }; // Platte: A = Mitte, B = Groesse
struct FKzTurm
{
	static constexpr float SockelM = 47.07f, SockelH = 17; static FLinearColor Farbe(int32 I, const FLinearColor& F) { return I < 48 ? FLinearColor(.56f, .5f, .41f) : F; } /* die ersten 48 Teile sind Steinsockel */ static constexpr float H = 3600; static constexpr int32 Abschnitte = 10;
	TArray<FKzTeil> Teile; double Grenze[Abschnitte] = {}; TArray<float> Gipfel; // Grenze = Anteil am Ende des Abschnitts, Gipfel = Hoehe nach Teil i
	static const FKzTurm& Get(); FTransform Lage(int32 I, float Laenge = 1) const; float HoeheBei(double Anteil) const; // 0..1
private: FKzTurm();
};
