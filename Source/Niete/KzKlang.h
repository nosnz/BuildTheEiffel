// Alle Klaenge und die Musik werden berechnet, keine Aufnahmen
#pragma once
#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "Containers/SpscQueue.h"
#include <atomic>
#include "KzKlang.generated.h"
enum class EKzTon : uint8 { Block, Kauf, Karte, Stufe, Gold, Knall, Klick, Nein, TrainGut, TrainPerfekt };
struct FKzTon { EKzTon Art = EKzTon::Klick; float Hoehe = 1, Laut = 1; };
UCLASS()
class UKzKlang : public USynthComponent
{
	GENERATED_BODY()
public:
	UKzKlang(const FObjectInitializer& O) : Super(O) { NumChannels = 2; }
	void Spiele(EKzTon Welcher, float Hoehe = 1, float Laut = 1) { FKzTon T; T.Art = Welcher; T.Hoehe = Hoehe; T.Laut = Laut; Schlange.Enqueue(T); }
	std::atomic<float> Effekte{ .7f }, Musik{ .5f }; std::atomic<int32> Tonart{ 0 };
	void Rechne(float* Out, int32 Frames, float Rate); // auch fuer den Test
protected:
	virtual bool Init(int32& SampleRate) override { NumChannels = 2; R = SampleRate; return true; }
	virtual int32 OnGenerateAudio(float* Out, int32 Num) override { Rechne(Out, Num / 2, R); return Num; }
private:
	struct FStimme { FKzTon T; double Z = -1; double Ph = 0; float Lp = 0, Pan = 0; };
	struct FZupf { double Z = 9, F = 0, Ph = 0; float Pan = 0, V = 0; };
	TSpscQueue<FKzTon> Schlange; FStimme St[24]; int32 Naechste = 0; FZupf Zu[10]; int32 NaechsterZupf = 0;
	float R = 48000, GE = 0, GM = 0, PadLp[2] = {}, Rausch = 0; double Uhr = 0, Pad[8] = {}; int64 Schritt = -1; int32 Lage = 4, Art = 0; uint32 Saat = 77; TArray<float> Echo; int32 Ei = 0;
	float Zufall() { Saat = Saat * 1664525u + 1013904223u; return (float)(int32)Saat / 2147483648.f; }
};
