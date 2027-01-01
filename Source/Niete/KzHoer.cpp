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
	static const struct { const TCHAR* N; int32 Z; } L[NL] = { { TEXT("hammer"), 4 }, { TEXT("schaufel"), 4 }, { TEXT("hacke"), 4 }, { TEXT("schritt_sand"), 4 }, { TEXT("schritt_gras"), 4 }, { TEXT("schritt_metall"), 4 }, { TEXT("laden"), 3 }, { TEXT("tuer"), 1 }, { TEXT("hupe"), 1 }, { TEXT("bauen"), 1 }, { TEXT("abriss"), 1 }, { TEXT("grossteil"), 1 }, { TEXT("haken"), 1 }, { TEXT("knall"), 3 }, { TEXT("rakete"), 1 }, { TEXT("jubel"), 1 }, { TEXT("schnitt"), 1 }, { TEXT("kran_an"), 1 }, { TEXT("kran_aus"), 1 }, { TEXT("aufzug_an"), 1 }, { TEXT("aufzug_aus"), 1 }, { TEXT("fracht_an"), 1 }, { TEXT("fracht_aus"), 1 }, { TEXT("kran_katze_an"), 1 }, { TEXT("kran_katze_aus"), 1 }, { TEXT("kran_seil_an"), 1 }, { TEXT("kran_seil_aus"), 1 }, { TEXT("kran_dreh_an"), 1 }, { TEXT("kran_dreh_aus"), 1 }, { TEXT("auto_aus_erz"), 3 }, { TEXT("auto_aus_kohle"), 3 }, { TEXT("auto_stoss"), 3 } };
	Wellen.Reset(); for (int32 I = 0; I < NL; ++I) { Ab[I] = Wellen.Num(); An[I] = L[I].Z; for (int32 J = 0; J < L[I].Z; ++J) Wellen.Add(Hol(L[I].Z > 1 ? FString::Printf(TEXT("%s%d"), L[I].N, J) : FString(L[I].N), false)); }
	Ferne = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& F = Ferne->Attenuation; F.bAttenuate = true; F.bSpatialize = true; F.AttenuationShape = EAttenuationShape::Sphere; F.AttenuationShapeExtents = FVector(350, 0, 0); F.FalloffDistance = 9000; F.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; F.dBAttenuationAtMax = -50;
	static const TCHAR* D[ND] = { TEXT("motor"), TEXT("ofen"), TEXT("werk"), TEXT("band"), TEXT("kran"), TEXT("wind"), TEXT("voegel"), TEXT("stadt"), TEXT("schacht"), TEXT("menge"), TEXT("aufzug"), TEXT("fracht"), TEXT("kran_katze"), TEXT("kran_seil"), TEXT("kran_dreh") };
	auto Stimme = [&](USoundWave* W, bool bOrt) { UAudioComponent* C = NewObject<UAudioComponent>(A); C->bAutoActivate = false; C->bAutoDestroy = false; C->bAllowSpatialization = bOrt; if (bOrt) C->AttenuationSettings = Ferne; C->SetSound(W); C->SetupAttachment(A->GetRootComponent()); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteScale(true); C->RegisterComponent(); return C; };
	Lauf.Reset(); for (int32 I = 0; I < ND; ++I) { USoundWave* W = Hol(FString(TEXT("schleife_")) + D[I], false); if (W) W->bLooping = true; Lauf.Add(Stimme(W, I <= (int32)EKzDauer::Kran || I >= (int32)EKzDauer::Aufzug)); Hoch[I] = IstHoch[I] = 1; bMechanikLauf[I]=false; }
	Lieder.Reset(); for (const TCHAR* N : { TEXT("musik_marsfeld"), TEXT("musik_seine"), TEXT("musik_montmartre") }) if (USoundWave* W = Hol(N, false)) { W->bLooping = false; W->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; Lieder.Add(W); } Lied = Stimme(nullptr, false);
}
void UKzHoer::Laut(EKzLaut Art, float L, float H, const FVector* Wo)
{
	const int32 I = (int32)Art; if (!Wellen.Num() || I >= NL) return; ++Gespielt[I]; const double J = FPlatformTime::Seconds(); const bool bAus=Art==EKzLaut::AutoAusErz||Art==EKzLaut::AutoAusKohle; const double Sperre=Art==EKzLaut::AutoStoss?.45:bAus?.20:.035; const double LetzteZeit=bAus?FMath::Max(Zuletzt[(int32)EKzLaut::AutoAusErz],Zuletzt[(int32)EKzLaut::AutoAusKohle]):Zuletzt[I]; if(J-LetzteZeit<Sperre)return; Zuletzt[I] = J; int32 N = FMath::RandRange(0, An[I] - 1); if (An[I] > 1 && N == Letzter[I]) N = (N + 1) % An[I]; Letzter[I] = N; // nie zweimal dasselbe hintereinander
	USoundWave* W = Wellen[Ab[I] + N]; const float V = L * Eff; if (!W || V < .004f || !Wirt) return; if (An[I] > 1) H *= FMath::FRandRange(.94f, 1.06f); if (Wo) UGameplayStatics::PlaySoundAtLocation(Wirt, W, *Wo, V, H, 0, Ferne); else UGameplayStatics::PlaySound2D(Wirt, W, V, H);
}
void UKzHoer::Dauer(EKzDauer Art, float L, float H, const FVector* Wo) { const int32 I = (int32)Art; Soll[I] = FMath::Clamp(L, 0.f, 1.5f); Hoch[I] = FMath::Clamp(H, .3f, 3.f); if (Wo && Lauf.IsValidIndex(I)) Lauf[I]->SetWorldLocation(*Wo); }
void UKzHoer::Tick(float Dt, float Effekte, float Musik)
{
	Eff = Effekte; for (int32 I = 0; I < Lauf.Num(); ++I)
	{
		UAudioComponent* C = Lauf[I]; const bool bAchse=I>=(int32)EKzDauer::KranKatze; const bool bMechanik=I==(int32)EKzDauer::Kran||I>=(int32)EKzDauer::Aufzug;
		if(bMechanik)
		{
			// Hysteresis prevents repetitive brake/contact clicks at very small movement speeds.
			const bool bMoving=Soll[I]>(bMechanikLauf[I]?.018f:.04f);
			if(bMoving!=bMechanikLauf[I]){
				EKzLaut Start=EKzLaut::KranAn;
				switch(static_cast<EKzDauer>(I)){
				case EKzDauer::Aufzug:Start=EKzLaut::AufzugAn;break;case EKzDauer::Fracht:Start=EKzLaut::FrachtAn;break;
				case EKzDauer::KranKatze:Start=EKzLaut::KatzeAn;break;case EKzDauer::KranSeil:Start=EKzLaut::SeilAn;break;case EKzDauer::KranDreh:Start=EKzLaut::DrehAn;break;default:break;}
				const FVector Wo=C->GetComponentLocation(); Laut(bMoving?Start:static_cast<EKzLaut>(static_cast<int32>(Start)+1),bAchse?.52f:.43f,bAchse?Hoch[I]:1.f,&Wo); bMechanikLauf[I]=bMoving;
			}
		}
		Ist[I]=FMath::FInterpTo(Ist[I],Soll[I],Dt,bAchse?(Soll[I]>Ist[I]?7.f:10.f):bMechanik?(Soll[I]>Ist[I]?3.8f:6.f):5.f);
		if(bMechanik) IstHoch[I]=FMath::FInterpTo(IstHoch[I],Hoch[I],Dt,4.2f); else IstHoch[I]=Hoch[I];
		Soll[I]=0; const float V=Ist[I]*Eff; if(V<.004f){if(C->IsPlaying())C->Stop();continue;} C->SetVolumeMultiplier(V); C->SetPitchMultiplier(IstHoch[I]); if(!C->IsPlaying()&&C->Sound) C->Play(FMath::FRandRange(0.f,2.f));
	}
	if (!Lied || !Lieder.Num()) return; Lied->SetVolumeMultiplier(FMath::Max(Musik, .0001f)); LiedLauf -= Dt; if (LiedLauf > 0) { LiedT = 5; return; } // die Laenge entscheidet, das klappt auch ohne Tonausgabe
	if ((LiedT -= Dt) > 0) return; Stueck = Stueck < 0 ? 0 : (Stueck + 1) % Lieder.Num(); Lied->SetSound(Lieder[Stueck]); Lied->Play(); LiedLauf = Lieder[Stueck]->Duration;
}
