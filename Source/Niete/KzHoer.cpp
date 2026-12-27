#include "KzHoer.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
void UKzHoer::Los(AActor* A)
{
	Wirt = A; Fehlt = 0; auto Hol = [this](const FString& N, bool bStill) { USoundWave* W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/KZ/Ton/%s.%s"), *N, *N), nullptr, LOAD_Quiet | LOAD_NoWarn); if (!W && !bStill) { ++Fehlt; UE_LOG(LogTemp, Warning, TEXT("KZTON FEHLT %s"), *N); } return W; };
	static const struct { const TCHAR* N; int32 Z; } L[NL] = { { TEXT("hammer"), 4 }, { TEXT("schaufel"), 4 }, { TEXT("hacke"), 4 }, { TEXT("schritt_sand"), 4 }, { TEXT("schritt_gras"), 4 }, { TEXT("schritt_metall"), 4 }, { TEXT("laden"), 3 }, { TEXT("tuer"), 1 }, { TEXT("hupe"), 1 }, { TEXT("bauen"), 1 }, { TEXT("abriss"), 1 }, { TEXT("grossteil"), 1 }, { TEXT("haken"), 1 }, { TEXT("knall"), 3 }, { TEXT("rakete"), 1 }, { TEXT("jubel"), 1 }, { TEXT("schnitt"), 1 } };
	Wellen.Reset(); for (int32 I = 0; I < NL; ++I) { Ab[I] = Wellen.Num(); An[I] = L[I].Z; for (int32 J = 0; J < L[I].Z; ++J) Wellen.Add(Hol(L[I].Z > 1 ? FString::Printf(TEXT("%s%d"), L[I].N, J) : FString(L[I].N), false)); }
	Ferne = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& F = Ferne->Attenuation; F.bAttenuate = true; F.bSpatialize = true; F.AttenuationShape = EAttenuationShape::Sphere; F.AttenuationShapeExtents = FVector(350, 0, 0); F.FalloffDistance = 9000; F.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; F.dBAttenuationAtMax = -50;
	static const TCHAR* D[ND] = { TEXT("motor"), TEXT("ofen"), TEXT("werk"), TEXT("band"), TEXT("kran"), TEXT("wind"), TEXT("voegel"), TEXT("stadt"), TEXT("schacht"), TEXT("menge") };
	auto Stimme = [&](USoundWave* W, bool bOrt) { UAudioComponent* C = NewObject<UAudioComponent>(A); C->bAutoActivate = false; C->bAutoDestroy = false; C->bAllowSpatialization = bOrt; if (bOrt) C->AttenuationSettings = Ferne; C->SetSound(W); C->SetupAttachment(A->GetRootComponent()); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteScale(true); C->RegisterComponent(); return C; };
	Lauf.Reset(); for (int32 I = 0; I < ND; ++I) { USoundWave* W = Hol(FString(TEXT("schleife_")) + D[I], false); if (W) W->bLooping = true; Lauf.Add(Stimme(W, I <= (int32)EKzDauer::Kran)); Hoch[I] = 1; }
	Lieder.Reset(); for (const TCHAR* N : { TEXT("musik_marsfeld"), TEXT("musik_seine"), TEXT("musik_montmartre") }) if (USoundWave* W = Hol(N, false)) { W->bLooping = false; W->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; Lieder.Add(W); } Lied = Stimme(nullptr, false);
}
void UKzHoer::Laut(EKzLaut Art, float L, float H, const FVector* Wo)
{
	const int32 I = (int32)Art; if (!Wellen.Num() || I >= NL) return; ++Gespielt[I]; const double J = FPlatformTime::Seconds(); if (J - Zuletzt[I] < .035) return; Zuletzt[I] = J; int32 N = FMath::RandRange(0, An[I] - 1); if (An[I] > 1 && N == Letzter[I]) N = (N + 1) % An[I]; Letzter[I] = N; // nie zweimal dasselbe hintereinander
	USoundWave* W = Wellen[Ab[I] + N]; const float V = L * Eff; if (!W || V < .004f || !Wirt) return; if (An[I] > 1) H *= FMath::FRandRange(.94f, 1.06f); if (Wo) UGameplayStatics::PlaySoundAtLocation(Wirt, W, *Wo, V, H, 0, Ferne); else UGameplayStatics::PlaySound2D(Wirt, W, V, H);
}
void UKzHoer::Dauer(EKzDauer Art, float L, float H, const FVector* Wo) { const int32 I = (int32)Art; Soll[I] = FMath::Clamp(L, 0.f, 1.5f); Hoch[I] = FMath::Clamp(H, .3f, 3.f); if (Wo && Lauf.IsValidIndex(I)) Lauf[I]->SetWorldLocation(*Wo); }
void UKzHoer::Tick(float Dt, float Effekte, float Musik)
{
	Eff = Effekte; for (int32 I = 0; I < Lauf.Num(); ++I)
	{
		Ist[I] = FMath::FInterpTo(Ist[I], Soll[I], Dt, 5); Soll[I] = 0; UAudioComponent* C = Lauf[I]; const float V = Ist[I] * Eff; if (V < .004f) { if (C->IsPlaying()) C->Stop(); continue; } C->SetVolumeMultiplier(V); C->SetPitchMultiplier(Hoch[I]); if (!C->IsPlaying() && C->Sound) C->Play(FMath::FRandRange(0.f, 2.f));
	}
	if (!Lied || !Lieder.Num()) return; Lied->SetVolumeMultiplier(FMath::Max(Musik, .0001f)); LiedLauf -= Dt; if (LiedLauf > 0) { LiedT = 5; return; } // die Laenge entscheidet, das klappt auch ohne Tonausgabe
	if ((LiedT -= Dt) > 0) return; Stueck = Stueck < 0 ? 0 : (Stueck + 1) % Lieder.Num(); Lied->SetSound(Lieder[Stueck]); Lied->Play(); LiedLauf = Lieder[Stueck]->Duration;
}
