// Stadtkarte von Paris um den Eiffelturm in echten Metern. X = Suedost (Marsfeld), Y = Suedwest, Turm im Ursprung
#pragma once
#include "CoreMinimal.h"
struct FKzParis
{
	struct FDing { int32 Netz; FVector Ort; float Dreh = 0; FVector Gr = FVector(1); FLinearColor F = FLinearColor::White; };
	struct FKante { FVector2f A, B; }; struct FWeg { TArray<FVector2f> P; TArray<float> L; float Breite = 0; float Laenge() const { return L.Num() ? L.Last() : 0; } FVector2f Bei(float S, float& Dreh) const; };
	TArray<FDing> Dinge; TArray<FKante> Kanten; TMap<FIntPoint, TArray<int32>> Gitter; TArray<FWeg> Autos, Fuss, Boot, Bruecken; static const TArray<FString>& Netze(); static const FKzParis& Get();
	static constexpr float WerkX = 90, PlatzX = 73, AufzugX = 70, AufzugY = -47; static float WerkY(int32 I) { return (I - 1.5f) * 15; }
	void Schieb(FVector2D& P, float Z, float R) const; float Boden(const FVector2D& P) const; float Hoehe(float X, float Y) const; TArray<int16> Rel; int32 RelN = 0, RelS = 10, Rel0 = 0; static constexpr int32 BodenNr = 21; // haelt den Spieler aus Haeusern und Fluss heraus
private: FKzParis();
};
