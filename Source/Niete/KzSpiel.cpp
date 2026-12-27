#include "KzSpiel.h"
#include "KzSprache.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "KzWelt.h"
#include "KzParis.h"
#include "KzTurm.h"
#include "KzKlang.h"
#include "KzHoer.h"
#include "KzUI.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/SpectatorPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SDPIScaler.h"

AKzModus::AKzModus() { PlayerControllerClass = AKzSteuerung::StaticClass(); DefaultPawnClass = nullptr; HUDClass = nullptr; }
AKzSteuerung::AKzSteuerung() { bShowMouseCursor = true; bAutoManageActiveCameraTarget = false; PrimaryActorTick.bCanEverTick = true; }
FString AKzSteuerung::Ordner() { return FPaths::ProjectSavedDir() / (FCString::Stristr(FCommandLine::Get(), TEXT("-Kz")) ? TEXT("Pruefung") : TEXT("Spielstaende")); }

// ---------------------------------------------------------------- Dateien
static FString PlatzDatei(int32 P) { return AKzSteuerung::Ordner() / FString::Printf(TEXT("Turm%d.txt"), P + 1); }
bool AKzSteuerung::SchreibStand(int32 P, const FKzStand& X) const
{
	const FString D = PlatzDatei(P), N = D + TEXT(".neu"); if (!FFileHelper::SaveStringToFile(X.Packen(), *N, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
	IFileManager& F = IFileManager::Get(); if (F.FileExists(*D)) F.Copy(*(D + TEXT(".alt")), *D); return F.Move(*D, *N, true);
}
bool AKzSteuerung::Sichern()
{
	if (Platz < 0 || Platz > 2 || Gast()) return false; S.Zeit = FDateTime::UtcNow().ToUnixTimestamp(); const bool b = SchreibStand(Platz, S); SichernText = b ? TEXT("Gespeichert") : TEXT("Speichern fehlgeschlagen"); SichernT = b ? 2 : 8; SichernUhr = 0; return b;
}
void AKzSteuerung::PlaetzeLesen()
{
	for (int32 I = 0; I < 3; ++I)
	{
		FKzPlatz& P = Plaetze[I]; P = FKzPlatz(); FString T; const FString D = PlatzDatei(I); const bool bEins = FFileHelper::LoadFileToString(T, *D);
		if (bEins && P.S.Laden(T)) { P.bDa = true; continue; }
		if (FFileHelper::LoadFileToString(T, *(D + TEXT(".alt"))) && P.S.Laden(T)) { P.bDa = true; continue; } // Sicherheitskopie
		P.bKaputt = bEins;
	}
}
void AKzSteuerung::OptionenLesen()
{
	TArray<FString> Z; if (!FFileHelper::LoadFileToStringArray(Z, *(Ordner() / TEXT("Optionen.txt")))) return;
	for (const FString& L : Z) { FString N, W; if (!L.Split(TEXT(" "), &N, &W)) continue; const float F = FCString::Atof(*W); if (N == TEXT("Gesamt")) O.Gesamt = FMath::Clamp(F, 0.f, 1.f); else if (N == TEXT("Effekte")) O.Effekte = FMath::Clamp(F, 0.f, 1.f); else if (N == TEXT("Musik")) O.Musik = FMath::Clamp(F, 0.f, 1.f); else if (N == TEXT("Skala")) O.Skala = FMath::Clamp(F, .7f, 1.4f); else if (N == TEXT("Name")) O.Name = W.Left(16); else if (N == TEXT("Adresse")) O.Adresse = W; else if (N == TEXT("Maus")) O.Maus = FMath::Clamp(F, .2f, 3.f); else if (N == TEXT("Sicht")) O.Sicht = FMath::Clamp(F, 60.f, 110.f); else if (N == TEXT("Drehen")) O.bDrehen = F > 0; else if (N == TEXT("Wackeln")) O.bWackeln = F > 0; else if (N == TEXT("Stumm")) O.bStumm = F > 0; else if (N == TEXT("Wiss")) O.bWiss = F > 0; else if (N == TEXT("Sichern")) O.Sichern = FMath::Clamp((int32)F, 10, 300); else if (N == TEXT("Englisch")) O.Englisch = FMath::Clamp((int32)F, -1, 1); else if (N.Len() > 2 && N.StartsWith(TEXT("K_"))) { const int32 I = FCString::Atoi(*N + 2); const FKey K(*W); if (I >= 0 && I < O.KZahl && K.IsValid()) O.Tasten[I] = K; } else if (N == TEXT("Platz")) O.LetzterPlatz = FMath::Clamp((int32)F, -1, 2); }
}
void AKzSteuerung::OptionenSichern() const
{
	FString Kt = FString::Printf(TEXT("Englisch %d\n"), O.Englisch); for (int32 I = 0; I < O.KZahl; ++I) Kt += FString::Printf(TEXT("K_%d %s\n"), I, *O.Tasten[I].ToString()); FFileHelper::SaveStringToFile(Kt + FString::Printf(TEXT("Name %s\nAdresse %s\nMaus %.2f\nSicht %.0f\nGesamt %.3f\nEffekte %.3f\nMusik %.3f\nSkala %.2f\nDrehen %d\nWackeln %d\nStumm %d\nWiss %d\nSichern %d\nPlatz %d\n"), *O.Name, *O.Adresse, O.Maus, O.Sicht, O.Gesamt, O.Effekte, O.Musik, O.Skala, O.bDrehen, O.bWackeln, O.bStumm, O.bWiss, O.Sichern, O.LetzterPlatz), *(Ordner() / TEXT("Optionen.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
void AKzSteuerung::OptionenAnwenden() { Kz::bWissenschaftlich = O.bWiss; if (Welt) { Welt->bDrehen = O.bDrehen; Welt->bWackeln = O.bWackeln; Welt->Weite = O.Sicht; } }

// ---------------------------------------------------------------- Start und Ende
void AKzSteuerung::BeginPlay()
{
	Super::BeginPlay(); if (GetNetMode() != NM_Client && !IsLocalController()) return; NetzStart(); bGastTest = FParse::Param(FCommandLine::Get(), TEXT("KzGast")); bHostTest = FParse::Param(FCommandLine::Get(), TEXT("KzHost")); bFilm = FParse::Param(FCommandLine::Get(), TEXT("KzFilm")); bTest = bFilm || FParse::Param(FCommandLine::Get(), TEXT("KzBilder")); bLauf = FParse::Param(FCommandLine::Get(), TEXT("KzLauf")); bTasten = FParse::Param(FCommandLine::Get(), TEXT("KzTasten")); const bool bErst = !FPaths::FileExists(Ordner() / TEXT("Optionen.txt")); OptionenLesen(); if (bTest || bTasten) for (int32 I = 0; I < O.KZahl; ++I) O.Tasten[I] = O.Standard()[I]; TastenBinden(); Kz::TasteName = [W = TWeakObjectPtr<AKzSteuerung>(this)](const FString& M) { return W.IsValid() ? W->TasteText(M) : M; }; Kz::bFehltMelden = bTest || bTasten; Sprache(FParse::Param(FCommandLine::Get(), TEXT("KzEnglisch")) ? 1 : bTest || bTasten ? 0 : O.Englisch); if (O.Name.IsEmpty()) { static const TCHAR* N[] = { TEXT("Gustave"), TEXT("Marcel"), TEXT("Émile"), TEXT("Henri"), TEXT("Lucien"), TEXT("Armand"), TEXT("Jules"), TEXT("Fernand") }; O.Name = N[FMath::RandRange(0, 7)]; } PlaetzeLesen();
	Welt = GetWorld()->SpawnActor<AKzWelt>(); SetViewTarget(Welt); Klang = NewObject<UKzKlang>(this); Klang->RegisterComponent(); Klang->Start(); Hoer = NewObject<UKzHoer>(this); Hoer->Los(Welt); OptionenAnwenden();
	Welt->BeimAufprall = [this](float L) { if (TonT <= 0 && Schirm == EKzSchirm::Spiel) { LautBei(EKzLaut::Hammer, AKzWelt::AktOrt(4) + FVector(0, 0, 2), L * .55f, FMath::FRandRange(1.15f, 1.35f)); TonT = .06f; } };
	Welt->BeimFest = [this](int32 Art, const FVector& M) { if (Schirm == EKzSchirm::Spiel) LautBei(Art ? EKzLaut::Knall : EKzLaut::Rakete, M, Art ? 1.3f : .7f); };
	Welt->BeiNeuemTurm = [this]() { if (Schirm == EKzSchirm::Spiel) Ton((int32)EKzTon::Stufe); };
	for (int32 I = 0; I < Kz::ZeugZahl; ++I) BilderZ.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_Z%d.B_Z%d"), I, I)));
	for (int32 I = 0; I < Kz::GeraetZahl; ++I) BilderG.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_G%d.B_G%d"), I, I)));
	for (int32 I = 0; I < 5; ++I) { BilderW.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_W%d.B_W%d"), I, I))); BilderI.Add(I < 4 ? LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_I%d.B_I%d"), I, I)) : BilderW[4].Get()); } for (int32 I = 4; I < 6; ++I) BilderI.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_I%d.B_I%d"), I, I))); for (int32 I = 0; I < 5; ++I) BilderW.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_B%d.B_B%d"), I, I))); for (int32 I = 0; I < Kz::DingeFest + Kz::DingeJenseits; ++I) Bilder.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_D%d.B_D%d"), I, I)));
	{ const int32 Q[7] = { 60, 63, 66, 69, 72, 60, 60 }; Demo.MusterAus(Q); } Demo.Teile = FKzZahl(Kz::TurmTeile * .55); Demo.Rekord = 4.3; Welt->Neu(Demo);
	SAssignNew(UI, SKzUI).C(this); UIHuelle = SNew(SDPIScaler).DPIScale_Lambda([this] { return O.Skala; })[UI.ToSharedRef()]; if (GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->AddViewportWidgetContent(UIHuelle.ToSharedRef(), 5);
	PadStart(true); FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); M.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); SetInputMode(M); LetzteZeit = FPlatformTime::Seconds(); if (Gast()) { Platz = 9; AnStart(); Geh(EKzSchirm::Spiel); Melde(TEXT("Verbunden"), TEXT("Die Baustelle wird geladen ..."), 6); } else if (!NetzFehler.IsEmpty()) Geh(EKzSchirm::Mehr);
	if (bErst && !bTest && !bLauf && !GIsEditor) { if (UGameUserSettings* G = GEngine->GetGameUserSettings()) { G->SetFullscreenMode(EWindowMode::WindowedFullscreen); G->SetScreenResolution(G->GetDesktopResolution()); G->SetOverallScalabilityLevel(3); G->SetFrameRateLimit(120); G->SetVSyncEnabled(false); G->ApplySettings(false); } OptionenSichern(); }
}
void AKzSteuerung::EndPlay(const EEndPlayReason::Type R)
{
	PadStart(false); if (!UI) { Super::EndPlay(R); return; } Ruf.Aus(); if (Platz >= 0) Sichern(); OptionenSichern(); if (UIHuelle && GetWorld() && GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(UIHuelle.ToSharedRef()); UI.Reset(); UIHuelle.Reset(); Super::EndPlay(R);
}
void AKzSteuerung::SetupInputComponent()
{
	Super::SetupInputComponent(); TastenBinden();
}
const FKey* FKzOptionen::Standard() { static const FKey F[KZahl] = { EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::LeftShift, EKeys::SpaceBar, EKeys::E, EKeys::F, EKeys::B, EKeys::P, EKeys::R, EKeys::V, EKeys::X, EKeys::Tab, EKeys::Enter }; return F; }
void AKzSteuerung::TasteSetzen(FKey K) // belegte Tasten tauschen ihren Platz
{
	const int32 N = NeueTaste; if (N < 0) return; if (K == EKeys::Escape) { NeueTaste = -1; return; } static const TArray<FKey> Fest = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::LeftCommand, EKeys::RightCommand }; if (!K.IsValid() || K.IsGamepadKey() || K.IsMouseButton() || Fest.Contains(K)) { Ton((int32)EKzTon::Nein); return; }
	for (FKey& Q : O.Tasten) if (Q == K) Q = O.Tasten[N]; O.Tasten[N] = K; NeueTaste = -1; Ton((int32)EKzTon::Klick); TastenBinden(); Kz::SpracheNeu(); OptionenSichern();
}
FString AKzSteuerung::KeyName(const FKey& K)
{
	static const TMap<FKey, FString> N = { { EKeys::SpaceBar, TEXT("Leertaste") }, { EKeys::LeftShift, TEXT("Umschalt") }, { EKeys::RightShift, TEXT("Umschalt rechts") }, { EKeys::LeftControl, TEXT("Strg links") }, { EKeys::RightControl, TEXT("Strg rechts") }, { EKeys::LeftAlt, TEXT("Alt links") }, { EKeys::Enter, TEXT("Eingabe") }, { EKeys::BackSpace, TEXT("Rücktaste") }, { EKeys::Tab, TEXT("Tab") } };
	if (const FString* F = N.Find(K)) return Kz::Sprich(*F); const FString T = K.ToString(); return T.Len() <= 3 ? T : K.GetDisplayName().ToString();
}
FString AKzSteuerung::TasteText(const FString& M) const
{
	struct FT { const TCHAR* M; int32 K; const TCHAR* Pad; }; static const FT L[] = { { TEXT("W"), FKzOptionen::KVor, TEXT("W") }, { TEXT("A"), FKzOptionen::KLinks, TEXT("A") }, { TEXT("S"), FKzOptionen::KZurueck, TEXT("S") }, { TEXT("D"), FKzOptionen::KRechts, TEXT("D") }, { TEXT("UM"), FKzOptionen::KRenn, TEXT("LT") }, { TEXT("LEER"), FKzOptionen::KHoch, TEXT("A") }, { TEXT("E"), FKzOptionen::KArbeit, TEXT("RT") }, { TEXT("F"), FKzOptionen::KAusbau, TEXT("X") }, { TEXT("B"), FKzOptionen::KBau, TEXT("B") }, { TEXT("P"), FKzOptionen::KPlan, TEXT("Steuerkreuz rechts") }, { TEXT("R"), FKzOptionen::KTausch, TEXT("Steuerkreuz links") }, { TEXT("V"), FKzOptionen::KAnsicht, TEXT("Ansicht") }, { TEXT("X"), FKzOptionen::KAbbau, TEXT("X") }, { TEXT("TAB"), FKzOptionen::KTafel, TEXT("Y") }, { TEXT("ENTER"), FKzOptionen::KWeiter, TEXT("Steuerkreuz-unten") } };
	if (M == TEXT("WASD")) { if (bPad) return Kz::Sprich(TEXT("dem linken Stick")); FString T; bool bKurz = true; for (int32 I = 0; I < 4; ++I) { const FString Q = KeyName(O.Tasten[I]); bKurz &= Q.Len() == 1; T += (I ? TEXT(" ") : TEXT("")) + Q; } return bKurz ? T.Replace(TEXT(" "), TEXT("")) : T; }
	for (const FT& Q : L) if (M == Q.M) return bPad ? Kz::Sprich(Q.Pad) : KeyName(O.Tasten[Q.K]); return M;
}
void AKzSteuerung::Sprache(int32 E) { O.Englisch = E; Kz::bEnglisch = E < 0 ? Kz::SystemEnglisch() : E > 0; Kz::SpracheNeu(); ++UIStand; }
void AKzSteuerung::TastenBinden()
{
	if (!InputComponent) return; InputComponent->KeyBindings.Reset(); auto An = [this](FKey K, auto F) { InputComponent->BindKey(K, IE_Pressed, this, F); }; auto Los = [this](FKey K) { InputComponent->BindKey(K, IE_Released, this, &AKzSteuerung::MausLos); };
	An(EKeys::LeftMouseButton, &AKzSteuerung::Maus); Los(EKeys::LeftMouseButton); An(O.Tasten[O.KArbeit], &AKzSteuerung::Arbeit); Los(O.Tasten[O.KArbeit]); An(O.Tasten[O.KAusbau], &AKzSteuerung::Bauen); An(O.Tasten[O.KAnsicht], &AKzSteuerung::Ansicht); An(O.Tasten[O.KBau], &AKzSteuerung::BauTaste); An(O.Tasten[O.KTausch], &AKzSteuerung::Tausche); An(O.Tasten[O.KPlan], &AKzSteuerung::KaufPlan); An(EKeys::RightMouseButton, &AKzSteuerung::Rechts); An(O.Tasten[O.KWeiter], &AKzSteuerung::Weiter); An(O.Tasten[O.KHoch], &AKzSteuerung::Sprung); An(O.Tasten[O.KTafel], &AKzSteuerung::Tafel); An(EKeys::Escape, &AKzSteuerung::Taste);
	An(EKeys::One, &AKzSteuerung::Wahl<0>); An(EKeys::Two, &AKzSteuerung::Wahl<1>); An(EKeys::Three, &AKzSteuerung::Wahl<2>); An(EKeys::Four, &AKzSteuerung::Wahl<3>); An(EKeys::Five, &AKzSteuerung::Wahl<4>); An(EKeys::Six, &AKzSteuerung::Wahl<5>); An(EKeys::Seven, &AKzSteuerung::Wahl<6>); An(EKeys::Eight, &AKzSteuerung::Wahl<7>); An(EKeys::Nine, &AKzSteuerung::Wahl<8>); An(EKeys::Zero, &AKzSteuerung::Wahl<9>); An(EKeys::MouseScrollUp, &AKzSteuerung::RadHoch); An(EKeys::MouseScrollDown, &AKzSteuerung::RadRunter);
}
void AKzSteuerung::NimmZeug(int32 I) { if (I < 0 || I >= Kz::ZeugZahl) return; if (!(S.Zeug & (1 << I))) { Ton((int32)EKzTon::Nein); return; } if (ZeugHand != I) { ZeugHand = I; Ton((int32)EKzTon::Klick, .8f); if (Welt) Welt->SchlagT = .08f; } }
void AKzSteuerung::Rad(int32 D) { if (!Laeuft() || bKran) return; if (BauN >= 0) { BauAn((BauN + D + Kz::BauZahl) % Kz::BauZahl); return; } int32 I = ZeugHand; do I = (I + D + Kz::ZeugZahl) % Kz::ZeugZahl; while (!(S.Zeug & (1 << I))); NimmZeug(I); }
void AKzSteuerung::KaufZ(int32 I)
{
	if (S.Zeug & (1 << I)) { NimmZeug(I); return; } if (!S.KaufeZeug(I)) { Ton((int32)EKzTon::Nein); return; } Ton((int32)EKzTon::Karte); if (Gast()) Senden(TuZeug, I); else if (Netz) Netz->AlleMelde(FString(TEXT("Neues Werkzeug: ")) + Kz::Zeug[I].N, Kz::Zeug[I].T, 5); else Melde(FString(TEXT("Neues Werkzeug: ")) + Kz::Zeug[I].N, Kz::Zeug[I].T); NimmZeug(I);
}
void AKzSteuerung::KaufG(int32 I)
{
	if (!S.KaufeGeraet(I)) { Ton((int32)EKzTon::Nein); return; } Ton((int32)EKzTon::Kauf, .7f); if (Gast()) Senden(TuGeraet, I); else if (S.Ger[I] == 1) { const FString T = FString(TEXT("Neues Gerät: ")) + Kz::Geraet[I].N; if (Netz) Netz->AlleMelde(T, Kz::GeraetKurz[I], 5); else Melde(T, Kz::GeraetKurz[I]); }
}
void AKzSteuerung::SetzPolier(bool b) { S.bPolier = b; if (Gast()) Senden(TuPolier, b); }
void AKzSteuerung::Ton(int32 Art, float H, float L) { if (Klang) Klang->Spiele((EKzTon)Art, H, L); }
void AKzSteuerung::Laut(EKzLaut Art, float L, float H) { if (Hoer) Hoer->Laut(Art, L, H); }
void AKzSteuerung::LautBei(EKzLaut Art, const FVector& M, float L, float H) { const FVector Q = M * 100; if (Hoer) Hoer->Laut(Art, L, H, &Q); }
void AKzSteuerung::SchrittTon(float L) // woraus der Boden gerade ist
{
	const bool bMet = bSteg || Pos.Z > 30; FVector2D Z; const bool bBand = !bMet && !InMine() && Welt->BandBei(FVector2D(Pos), Z), bPlatz = Pos.X > 60 && Pos.X < 135 && FMath::Abs(Pos.Y) < 48; const FVector2D G(Pos - AKzWelt::MineO());
	Laut(bMet || bBand ? EKzLaut::Metall : InMine() ? (G.X < 8 && Pos.Z > -.1 ? EKzLaut::Gras : EKzLaut::Sand) : bPlatz || Welt->StadtStufe() != 0 ? EKzLaut::Sand : FMath::Abs(Pos.Y) < 60 ? EKzLaut::Sand : EKzLaut::Gras, L);
}
void AKzSteuerung::Geraeusche(float Dt, float Eff, float Mus) // Dauertoene: was laeuft und wie nah es ist
{
	if (!Hoer) return; const bool bDa = Platz >= 0 && Schirm == EKzSchirm::Spiel; if (bDa)
	{
		const bool bM = InMine(); const float Tief = bM ? FMath::Clamp((float)Pos.Z / -12, 0.f, 1.f) : 0, Ho = FMath::Clamp((float)(Pos.Z - 8) / 90, 0.f, 1.f);
		if (bFahrt) { const float V = FMath::Abs(FahrV); const FVector P = Pos * 100; Hoer->Dauer(EKzDauer::Motor, .45f + .35f * FMath::Min(1.f, V / 12), .75f + V * .06f + .04f * FMath::Clamp(FahrV, -1.f, 1.f), &P); }
		if (Welt->FeierT >= 0 && !bM) { const FVector P = AKzWelt::FeierOrt() * 100; Hoer->Dauer(EKzDauer::Menge, S.bSchnitt ? 1.f : .6f, 1, &P); }
		if (!bM) // naechster laufender Ofen, naechstes Werk, naechstes Band
		{
			static FVector Ort[3]; static bool bAn[3]; static float Uhr = 0; if ((Uhr -= Dt) <= 0)
			{
				Uhr = .3f; float Be[3] = { 6e3f, 6e3f, 6e3f }; bAn[0] = bAn[1] = bAn[2] = false; auto Pr = [&](int32 A, const FVector& O_) { const float D = FVector::DistSquared(O_, Pos); if (D < Be[A]) { Be[A] = D; Ort[A] = O_ * 100; bAn[A] = true; } };
				for (const FKzMaschine& M : S.Masch) if (M.T != Kz::WMontage && M.Ist.M > 0 && M.L > 0 && M.Stau != 1) Pr(M.T == Kz::WOfen ? 0 : 1, FVector(Kz::ZellOrt(M.Y * Kz::BX + M.X), 2)); for (int32 C : S.Dampf) Pr(1, FVector(Kz::ZellOrt(C), 1)); if (Hand == 0) Pr(0, AKzWelt::AktOrt(0));
				for (const FKzLinie& L : S.Linien) if (L.An > .2f) for (int32 I = 0; I < L.Zellen.Num(); I += 2) Pr(2, FVector(Kz::ZellOrt(L.Zellen[I].C), .5));
			}
			if (bAn[0]) Hoer->Dauer(EKzDauer::Ofen, .7f, 1, &Ort[0]); if (bAn[1]) Hoer->Dauer(EKzDauer::Werk, .5f, 1, &Ort[1]); if (bAn[2]) Hoer->Dauer(EKzDauer::Band, .35f, 1, &Ort[2]);
			if (bKran || LiftT >= 0) { const auto& K = Welt->KH; const float V = LiftT >= 0 ? .7f : FMath::Clamp(FMath::Abs(K.vG) / 12 + FMath::Abs(K.vR) / 10 + FMath::Abs(K.vZ) / 10, 0.f, 1.f); const FVector P = Pos * 100; Hoer->Dauer(EKzDauer::Kran, .12f + .55f * V, .8f + .3f * V, &P); }
		}
		Hoer->Dauer(EKzDauer::Wind, .06f + .7f * Ho, .9f + .25f * Ho); Hoer->Dauer(EKzDauer::Voegel, (bM ? .4f : .16f) * (1 - Tief) * (1 - Ho)); if (!bM && Welt->StadtStufe() == 0) Hoer->Dauer(EKzDauer::Stadt, .22f * (1 - .6f * Ho)); if (Tief > 0) Hoer->Dauer(EKzDauer::Schacht, .6f * Tief);
	}
	else Hoer->Dauer(EKzDauer::Voegel, .12f); Hoer->Tick(Dt, Eff, Mus * (Schirm == EKzSchirm::Spiel ? 1 : .85f));
}
void AKzSteuerung::Melde(const FString& T, const FString& K, float Dauer) { Meldung = T; MeldungKlein = K; MeldungT = Dauer; }

// ---------------------------------------------------------------- Bildschirme
void AKzSteuerung::Geh(EKzSchirm Z)
{
	if (Z == EKzSchirm::Einstellungen) Herkunft = Schirm; if (Z == EKzSchirm::Pause && Schirm == EKzSchirm::Spiel) Sichern(); if (Z == EKzSchirm::Staende) PlaetzeLesen(); if (Z == EKzSchirm::Haupt) bHosten = false; if (Schirm == EKzSchirm::Mehr && Z != Schirm) { if (!Offen()) Ruf.Aus(); NetzInfo.Empty(); NetzFehler.Empty(); OptionenSichern(); } Schirm = Z; Hand = -1; ++UIStand; LetzteZeit = FPlatformTime::Seconds();
}
void AKzSteuerung::Zurueck()
{
	if (!Frage.IsEmpty()) { Antwort(false); return; }
	switch (Schirm) { case EKzSchirm::Tasten: { const EKzSchirm H = Herkunft; NeueTaste = -1; Geh(EKzSchirm::Einstellungen); Herkunft = H; break; } case EKzSchirm::Einstellungen: OptionenSichern(); Geh(Herkunft); break; case EKzSchirm::Staende: case EKzSchirm::Ueber: case EKzSchirm::Mehr: Geh(EKzSchirm::Haupt); break; case EKzSchirm::Spiel: if (bTafel) bTafel = false; else if (bKran) KranAn(false); else if (BauN >= 0) BauAn(-1); else Geh(EKzSchirm::Pause); break; case EKzSchirm::Pause: Geh(EKzSchirm::Spiel); break; default: Fragen(TEXT("Build the Eiffel beenden?"), TEXT("Beenden"), [this] { Beenden(); }); }
}
void AKzSteuerung::Taste() { Ton((int32)EKzTon::Klick); Zurueck(); }
void AKzSteuerung::Starte(int32 P)
{
	PlaetzeLesen(); const bool bAlt = Plaetze[P].bDa; S = bAlt ? Plaetze[P].S : FKzStand(); S.Netz(); S.bKranSelbst = false; Korb[0] = Korb[1] = FKzZahl(); Platz = P; O.LetzterPlatz = P; OptionenSichern(); Floats.Reset(); MeldungT = 0; GoldT = 60; double T = 0; FKzZahl X;
	const double Weg = bAlt && S.Zeit > 0 ? (double)(FDateTime::UtcNow().ToUnixTimestamp() - S.Zeit) : 0; const bool bWeg = S.Abwesend(Weg, T, X);
	AnStart(); DingStand = Kz::DingeUnter(S.Rekord); Welt->Neu(S); ZeugHand = 0; Geh(EKzSchirm::Spiel); Sichern(); if (bHosten) { bHosten = false; Oeffnen(); } if (bWeg) Melde(TEXT("Willkommen zurück!"), FString::Printf(TEXT("In %s wurden %s Bauteile montiert."), *Kz::Zeit(T), *Kz::Fmt(X)), 8);
	if ((!bAlt || S.Spielzeit < 5) && !bTest && !bLauf && !bHostTest) TutFrage();
}
void AKzSteuerung::ZumHaupt() { Sichern(); if (Laeuftweiter()) { Platz = -1; Ruf.Aus(); UGameplayStatics::OpenLevel(this, TEXT("/Game/KZ/Start")); return; } Platz = -1; Welt->Neu(Demo); PlaetzeLesen(); Floats.Reset(); MeldungT = 0; Geh(EKzSchirm::Haupt); }
void AKzSteuerung::Beenden() { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); }
void AKzSteuerung::Loesche(int32 P) { for (const TCHAR* E : { TEXT(""), TEXT(".alt"), TEXT(".neu") }) IFileManager::Get().Delete(*(PlatzDatei(P) + E)); if (O.LetzterPlatz == P) O.LetzterPlatz = -1; PlaetzeLesen(); ++UIStand; }
void AKzSteuerung::Fragen(const FString& T, const FString& Ja, TFunction<void()> Tat, const FString& Nein, TFunction<void()> NTat) { Frage = T; FrageJa = Ja; FrageTat = Tat; FrageNein = Nein; FrageNTat = NTat; Hand = -1; ++UIStand; }
void AKzSteuerung::Antwort(bool bJa) { TFunction<void()> T = bJa ? MoveTemp(FrageTat) : MoveTemp(FrageNTat); FrageTat = FrageNTat = nullptr; Frage.Empty(); ++UIStand; if (T) T(); }
// ---------------------------------------------------------------- Tutorial: einmal der ganze Kreis, nur dann gibt es Wegpunkte
void AKzSteuerung::TutFrage()
{
	Fragen(TEXT("Möchtest du ein Tutorial?\n\nEs führt dich einmal durch den ganzen Kreis: von der Mine über Schmiede und Werkbank bis zum Kran. Danach verschwinden die Wegpunkte. Ohne Tutorial gibt es keine."), TEXT("Mit Tutorial"), [this] { S.Tut = 1; Sichern(); }, TEXT("Ohne Tutorial"), [this] { S.Tut = 0; Sichern(); });
}
void AKzSteuerung::TutEnde() { S.Tut = 2; Melde(TEXT("Das war der ganze Kreis!"), TEXT("Mine, Schmiede, Werkbank, Montage und Kran. Ab jetzt baust du ohne Wegpunkte."), 10); Ton((int32)EKzTon::Karte); Sichern(); }
bool AKzSteuerung::TutWeg(FVector& Wo, FString& T) const // Meter; immer genau ein Ziel
{
	if (S.Tut != 1 || BauN >= 0 || AutoT >= 0 || LiftT >= 0) return false; if (bKran) { float W, H; Welt->KranNah(S, W, H); if (W < 4) return false; Wo = Welt->KranZiel(S); T = Welt->KH.bHaengt ? TEXT("Hierhin") : TEXT("Großteil"); return true; }
	if (bSteg) { if (StegNah() == 1) return false; Wo = Welt->StegOrt(0, -4.f) + FVector(0, 0, 1.9); T = TEXT("Krankabine"); return true; } if (Pos.Z > 30) return false; if (InMine() || bFahrt || S.Fuhre[0][0].M > 0 || S.Fuhre[0][1].M > 0) return MinePfeil(Wo, T);
	if (!S.KranAuto() && S.KranWartet() > 0) { Wo = AKzWelt::PultOrt() + FVector(0, 0, 3); T = TEXT("Kranaufzug"); return true; } int32 V = S.Vorschlag(); if (V > 4) return MinePfeil(Wo, T); if (V < 0) return false; if (V == 2 || V == 3) V = 1; Wo = AKzWelt::AktOrt(V) + FVector(0, 0, V == 4 ? 5.2 : V ? 2.7 : 5); T = V == 4 ? TEXT("Montageplatz") : V ? TEXT("Werkbank") : TEXT("Feldschmiede"); return true;
}
FString AKzSteuerung::TutText() const
{
	auto Sch = [](int32 N, const TCHAR* T) { return FString::Printf(TEXT("Tutorial %d von 9:  %s"), N, T); }; if (AutoT >= 0) return FString(); const bool bLa = S.Fuhre[0][0].M > 0 || S.Fuhre[0][1].M > 0;
	if (InMine()) { const FKzZahl La = S.Fuhre[1][0] + S.Fuhre[1][1]; if (La >= S.AutoMax() * (bFahrt ? .5 : .93)) return Sch(4, bFahrt ? TEXT("Fahr die Straße entlang zurück zur Baustelle.") : TEXT("Die Ente ist voll. Steig mit {E} ein und fahr zurück.")); if (bFahrt) return Sch(1, TEXT("Park neben dem Garten und steig mit {E} aus.")); return Korb[0] + Korb[1] >= S.KorbMax() * .93 ? Sch(3, TEXT("Dein Korb ist voll. Lad ihn hinten in die Ente.")) : Sch(2, TEXT("Halte {E}: Schaufel die Erde weg und hack Erz und Kohle heraus.")); }
	if (bKran) return Sch(9, Welt->KH.bHaengt ? TEXT("Heb das Großteil an, schwenk es zum leuchtenden Platz und setz es mit {E} ab.") : TEXT("Fahr den Haken über das Großteil und häng es mit {E} an.")); if (bSteg) return Sch(9, TEXT("Lauf an der Reling entlang zur Kabine und setz dich mit {E} ans Pult.")); if (LiftT >= 0) return FString();
	if (bLa) return Sch(5, bFahrt ? TEXT("Park die Ente auf der Baustelle und steig mit {E} aus.") : TEXT("Halte {E} hinten an der Ente und lad sie aus.")); if (!S.KranAuto() && S.KranWartet() > 0) return Sch(9, TEXT("Ein Großteil ist fertig. Fahr mit dem Aufzug am Kran hoch.")); const int32 V = S.Vorschlag();
	if (bFahrt || V > 4 || V < 0) return Sch(1, bFahrt ? TEXT("Fahr mit {WASD} auf die Straße, sie führt zur Mine.") : TEXT("Du brauchst Erz und Kohle. Steig mit {E} in die Ente."));
	return V == 0 ? Sch(6, TEXT("Schmilz in der Feldschmiede Eisen, halte dazu {E}.")) : V == 4 ? Sch(8, TEXT("Alles da! Setz das Bauteil am Montageplatz ein.")) : Sch(7, V == 1 ? TEXT("Schmiede an der Werkbank Nieten.") : V == 2 ? TEXT("Hämmere an der Werkbank Platten.") : TEXT("Bau an der Werkbank einen Träger."));
}

// ---------------------------------------------------------------- Kaufen
int32 AKzSteuerung::KaufZahl(int32 I) const { return S.Menge > 0 ? S.Menge : FMath::Max(1, S.MaxKauf(I)); }
void AKzSteuerung::KaufW(int32 I)
{
	if (I != Kz::WMontage && !S.Zahl(I)) { for (int32 N = 0; N < Kz::BauZahl; ++N) if (Kz::BauArt[N].B == I) { if (!S.Frei(I) || !(S.Geld >= S.PreisNeu(I))) { Ton((int32)EKzTon::Nein); return; } bTafel = false; BauAn(N); } return; }
	const int32 Alt = S.L[I], K = KaufZahl(I); if (!S.Kaufe(I, K)) { Ton((int32)EKzTon::Nein); return; } if (Gast()) Senden(TuWerk, I, K); Ton((int32)EKzTon::Kauf, .85f + .09f * I);
	if (Alt / 25 != S.L[I] / 25) Melde(TEXT("Neue Technik: ") + Kz::WerkName(I, S.L[I]), TEXT("Mehr als doppelte Leistung")); else if (Alt / 10 != S.L[I] / 10) Melde(FString::Printf(TEXT("%s, Stufe %d"), *Kz::WerkName(I, S.L[I]), S.L[I]), TEXT("Meilenstein: mehr als doppelte Leistung")); else if (!Alt) Melde(Kz::Werk[I].N + FString(TEXT(" läuft von allein")), Kz::Werk[I].T);
}
void AKzSteuerung::KaufV(int32 V) { const bool b = S.KaufeVerb(V); if (b && Gast()) Senden(TuVerb, V); Ton((int32)(b ? EKzTon::Kauf : EKzTon::Nein), 1.2f); }
void AKzSteuerung::KaufB(int32 I) { const bool b = S.KaufeBaum(I); if (b && Gast()) Senden(TuBaum, I); Ton((int32)(b ? EKzTon::Karte : EKzTon::Nein)); }
void AKzSteuerung::Karte(int32 J) { if (!S.Wahl.IsValidIndex(J)) return; const FKzWahl W = S.Wahl[J]; Ton((int32)EKzTon::Karte); if (Gast()) { Senden(TuKarte, J, W.K); S.Wahl.Reset(); return; } S.NimmKarte(J); if (Netz) Netz->AlleMelde(Kz::KartenName[W.K], O.Name + TEXT(": ") + Kz::KartenText(W.K, W.A), 4); else Melde(Kz::KartenName[W.K], Kz::KartenText(W.K, W.A)); }
void AKzSteuerung::Ausstellung()
{
	const double F = S.MedGewinn(); if (F <= 0) return; if (Gast()) { Melde(TEXT("Das entscheidet der Gastgeber"), TEXT("Nur er kann die Weltausstellung eröffnen.")); return; } Fragen(FString::Printf(TEXT("Weltausstellung eröffnen?\n\nDu fängst wieder beim ersten Eiffelturm an und bekommst %s Medaillen. Medaillen, dauerhafte Verbesserungen, Album und Rekord bleiben."), *Kz::De(F, 0)), TEXT("Eröffnen"), [this, F] {
		if (!S.Ausstellung()) return; AnStart(); Welt->Neu(S); Welt->Blitz(); if (Netz) Netz->AlleFeiern(true); Ton((int32)EKzTon::Knall); Melde(TEXT("Die Weltausstellung ist eröffnet!"), Kz::De(F, 0) + TEXT(" Medaillen für dauerhafte Verbesserungen"), 6); Sichern(); });
}
FString AKzSteuerung::Hinweis() const
{
	if (Schirm == EKzSchirm::Spiel && InMine() && AutoT < 0 && Pos.Z < -1.8) { const FString M = FString::Printf(TEXT("%d m tief    "), FMath::RoundToInt32(-Pos.Z)); if (bSeil) return M + TEXT("Die Seilwinde zieht dich hoch"); return M + ((Korb[0].M > 0 || Korb[1].M > 0) && S.AutoMax() - (S.Fuhre[1][0] + S.Fuhre[1][1]) >= FKzZahl(1e-6) ? TEXT("[{F}]  Korb in die Ente ziehen") : TEXT("[{F}]  mit der Seilwinde nach oben")); }
	if (Schirm == EKzSchirm::Spiel && S.Steht()) { const int32 Se = FMath::Max(0, FMath::CeilToInt32(HaltT)); if (Pos.Z > 40) return FString(TEXT("Der Turm ist fertig! {ENTER}-Taste: den nächsten beginnen, zehnmal so groß.")); return S.bSchnitt ? FString::Printf(TEXT("Der Turm ist eröffnet! Der nächste beginnt in %d s oder mit der {ENTER}-Taste."), Se) : FString::Printf(TEXT("Eröffnungsfeier! Lauf zum Turm und schneide das rote Band durch, noch %d s."), Se); }
	if (Schirm != EKzSchirm::Spiel || S.Ausstellungen || S.Turm || BauN >= 0) return FString(); if (S.Tut == 1) return TutText(); if (Welt->GoldDa() && S.GoldGes < 2) return TEXT("Eine goldene Niete! Lauf hin und schnapp sie dir.");
	if (S.Tut != 2 || bKran || bSteg || bFahrt || LiftT >= 0 || InMine() || AutoT >= 0) return FString(); // nach dem Tutorial noch kurze Tipps zu den Maschinen, ohne Tutorial nichts
	int32 M = S.Masch.Num() - 1, Ba = 0; for (uint8 Q : S.Band) Ba += Q > 0; if (!M) return S.Geld >= S.PreisNeu(Kz::WNiete) ? TEXT("Genug Francs für deine erste Maschine: Drück {B} und stell eine Nietenpresse auf.") : TEXT("Jedes Bauteil bringt Francs. Spar auf deine erste Maschine, die Nietenpresse.");
	if (!Ba && !S.Frei(Kz::BaBand)) return TEXT("Trag Ware mit {E} zur Maschine und wieder heraus. Neue Maschinen und Bänder kommen mit jedem Bauteil dazu."); if (!Ba) return TEXT("Neu: Förderbänder! Drück {B}, wähl das Band, klick erst die Maschine und dann das Ziel an.");
	if (!S.Zahl(Kz::WErz) && S.Frei(Kz::WKohle)) return TEXT("Jetzt kannst du Lieferungen bestellen. Stell sie auf die Rampen am Eingang, dann kommen Erz und Kohle von allein."); if (S.Abschnitt < 5 && EtageDa(0) && Pos.Z < 5) return TEXT("Die erste Etage steht. Der gelbe Aufzug am rechten Turmbein bringt dich hinauf."); return FString();
}

// ---------------------------------------------------------------- Handarbeit
void AKzSteuerung::HandAn(int32 I) { if (Schirm != EKzSchirm::Spiel || !Frage.IsEmpty()) return; Hand = I; if (!bErstG) { bErstG = true; GriffT = FMath::Max(GriffT, .3f / (float)S.HandTempo()); } bAusNach = false; } // erst ausholen, dann treffen; schnelles Tippen spart keine Zeit
void AKzSteuerung::HandAus() { if (bErstG && Hand >= 0 && GriffT < .45f && Laeuft() && !bFahrt && AutoT < 0) { bAusNach = true; return; } Hand = -1; bErstG = bAusNach = false; }
void AKzSteuerung::Griff(bool bErst)
{
	if (Hand >= Graben) { MineGriff(bErst); return; } if (Hand == Maschine) { // Ware von Hand tragen: Fertiges mitnehmen, Zutaten einfuellen
		if (!S.Masch.IsValidIndex(NahM)) return; const int32 C = S.Masch[NahM].Y * Kz::BX + S.Masch[NahM].X; const bool b = S.Fuell(NahM); if (b && Gast()) Senden(TuFuell, C); if (b) { Welt->SchlagT = 0; Welt->MaschPuls(NahM); Laut(EKzLaut::Laden, .8f); } else if (bErst) Ton((int32)EKzTon::Nein); return;
	}
	const int32 I = Hand == 1 ? BankWare() : Hand; if (I < 0 || I > 6) return; const FKzZahl W = S.Handgriff(I, ZeugHand); if (Gast()) Senden(TuGriff, I, ZeugHand); else if (Netz) Netz->AlleGriff(MeineId(), I); Welt->SchlagT = 0; if (bPad && O.bWackeln) PlayDynamicForceFeedback(.22f, .06f, true, true, false, false); int32 Gx = 0, Gy = 0; GetViewportSize(Gx, Gy); const float X = Gx * .5f, Y = Gy * .43f; const bool bMaus = true; FKzFloat F; F.Ort = FVector2D(X + FMath::FRandRange(-40.f, 40.f), Y - 30 + FMath::FRandRange(-12.f, 12.f));
	if (W.M <= 0 || W.E < -5) { if (bErst) Ton((int32)EKzTon::Nein); if (bErst && bMaus) { F.Text = S.Stau[I] == 2 ? TEXT("Vorrat ist voll") : I == 0 ? TEXT("Erz und Kohle fehlen") : I < 4 ? TEXT("Kein Eisen da") : TEXT("Es fehlen Teile"); F.Art = 2; Floats.Add(F); } return; }
	Welt->Griff(I); Laut(I > 4 ? EKzLaut::Schaufel : EKzLaut::Hammer, .8f, I > 4 ? 1 : .82f + .1f * I); F.Text = TEXT("+") + Kz::WareText(I, W) + TEXT(" ") + (I == 4 ? (W >= FKzZahl(1.5) ? TEXT("Bauteile") : TEXT("Bauteil")) : Kz::Werk[I].Ware); F.Art = S.HandRausch > 0; if (Floats.Num() > 20) Floats.RemoveAt(0); if (bMaus) Floats.Add(F);
}
void AKzSteuerung::Spielen(double Dt)
{
	if (Dt > 60 && Gast()) Dt = 0; if (Dt > 60) { double T; FKzZahl X; if (S.Abwesend(Dt, T, X)) Melde(TEXT("Willkommen zurück!"), FString::Printf(TEXT("In %s wurden %s Bauteile montiert."), *Kz::Zeit(T), *Kz::Fmt(X)), 8); Dt = 0; }
	int32 E = 0; const int32 Ab = S.Abschnitt, Tu = S.Turm; const bool bVor = S.Steht(); if (!bVor) HaltT = Tu == 0 ? 120 : 45; else if ((HaltT -= (float)Dt) <= 0 && Pos.Z < 40 && !Gast() && !bLauf && !bTest) S.Schneide(.5);
	S.bHalt = bFestTest || !bLauf && !bTest && (HaltT > 0 || Pos.Z > 40 || (Netz && Netz->Leute.ContainsByPredicate([](const FKzMit& M) { return M.Ort.Z > 40; }))); // der fertige Turm bleibt stehen, solange man oben ist oder ihn noch anschaut
	for (double R = Dt; R > 1e-9; R -= .25) E |= S.Tick(FMath::Min(R, .25));
	const float D = (float)Dt; GriffT = FMath::Max(-.01f, GriffT - D); if (Hand >= 0 && GriffT <= 0) { Griff(bErstG); bErstG = false; GriffT = HandTakt(); if (bAusNach) { bAusNach = false; Hand = -1; } } if (Welt) { Welt->SchlagVor = Hand >= 0 ? FMath::Max(0.f, GriffT) : -1; Welt->SchlagD = HandTakt(); Welt->bGraebt = Hand == Graben || (Hand < 0 && Nah == Graben); } E |= S.Pruefe(); if (Gast()) return; if (E && Netz) StandT = 0;
	if (!bVor && S.Steht()) { Laut(EKzLaut::Jubel, .7f); Melde(Kz::TurmName(Tu) + TEXT(" steht!"), TEXT("Die Gäste kommen. Lauf zum Turm und schneide das rote Band durch."), 8); Welt->Feier(); if (Netz) Netz->AlleFeiern(false); Ton((int32)EKzTon::Stufe); Sichern(); }
	else if (E & 2) { Melde(Tu == 0 ? FString(TEXT("Der Eiffelturm steht!")) : Kz::TurmName(Tu) + TEXT(" steht!"), TEXT("330 Meter waren erst der Anfang. Der nächste wird zehnmal so groß."), 7); if (Tu) MeldungKlein = TEXT("Der nächste wird zehnmal so groß."); FString Nn, Nt; Kz::NeuText(S.Turm, Nn, Nt); if (Netz) Netz->AlleMelde(Nn, Nt, 12); else Melde(Nn, Nt, 12); Sichern(); } else if (E & 1) { Melde(FString(TEXT("Fertig: ")) + Kz::AbschnittName[FMath::Clamp(Ab, 0, 9)], TEXT("Such dir eine Karte aus")); Ton((int32)EKzTon::Karte); }
	if (!Welt->GoldDa()) { GoldT -= D; if (GoldT <= 0 && S.L[0] + S.L[1] + S.L[2] + S.L[3] + S.L[4] > 1) { Welt->GoldStart(); GoldT = (float)S.GoldAbstand() * FMath::FRandRange(.8f, 1.2f); Ton((int32)EKzTon::Gold, 1, .35f); } }
	else if (S.Baum[Kz::BMagnet] && FMath::FRand() < D * .4f) { Welt->GoldEnde(true); Ton((int32)EKzTon::Gold); Melde(S.GoldNehmen(), TEXT("vom Magneten eingesammelt"), 4); }
	if (S.Baum[Kz::BAuto] && S.bPolier && (PolierT -= D) <= 0) { S.Polier(); PolierT = 2; }
	const int32 N = Kz::DingeUnter(S.Rekord); if (N > DingStand) { if (!(E & 3)) Melde(TEXT("Höher als: ") + Kz::Ding(N - 1).N, TEXT("Neu im Album, alle Werke 1 % schneller")); DingStand = N; }
	SichernUhr += D; if (SichernUhr > O.Sichern) Sichern();
}
void AKzSteuerung::PlayerTick(float Dt)
{
	if (Welt) Welt->bDrehen = true;
	KZMESS(11, "Tick"); Super::PlayerTick(Dt); if (!Welt) return; const double Jetzt = FPlatformTime::Seconds(); double Echt = Jetzt - LetzteZeit; LetzteZeit = Jetzt; TonT -= Dt; const bool bVorn = FPlatformApplicationMisc::IsThisApplicationForeground() || bTest || bLauf || bTasten || bGastTest || bHostTest;
	int32 Vx = 16, Vy = 9; GetViewportSize(Vx, Vy); const float Seite = FMath::Max(.2f, (float)Vx / FMath::Max(1, Vy)), Tan = FMath::Tan(FMath::DegreesToRadians(21.f)) * Seite / 1.7778f; const bool bImSpiel = Schirm == EKzSchirm::Spiel || Platz >= 0;
	const float Breite = UI ? UI->PanelAnteil() : 0; Welt->Versatz = FMath::FInterpTo(Welt->Versatz, bImSpiel ? Breite * Tan : -.36f * Tan, Dt, 4);
	const bool bWeiter = (Schirm == EKzSchirm::Spiel && Frage.IsEmpty()) || (Laeuftweiter() && Platz >= 0 && (!Gast() || bVerbunden)); if (Schirm == EKzSchirm::Mehr) { Ruf.Hoere(); if (!NetzFehler.IsEmpty()) NetzInfo.Empty(); }
	if (bWeiter)
	{
		if (bLauf) { Echt = Dt; } Spielen(Echt); }
	Zeiger(); if (Platz >= 0) Laufen(Laeuft() ? FMath::Min(Dt, .1f) : 0); if (Platz >= 0 && S.Tut == 1 && S.Gesetzt > 0 && !Gast()) TutEnde(); Welt->bLauf = Platz >= 0; if (Platz >= 0) Abgleich(Dt); else Welt->Figuren.Reset(); if (Schirm != EKzSchirm::Spiel) Hand = -1;
	if (Platz >= 0) Welt->Zeige(S, bWeiter ? Dt : 0); else { Demo.Teile = Demo.Teile + FKzZahl(Dt * 25); if (Demo.Anteil() > .97) Demo.Teile = FKzZahl(Kz::TurmTeile * .3); for (uint8& St : Demo.Stau) St = 0; for (FKzLinie& Q : Demo.Linien) { Q.An = 1; Q.Lauf += Dt; } for (FKzMaschine& M : Demo.Masch) M.Ist = Demo.RateM(M); Welt->Zeige(Demo, Dt); }
	for (int32 I = Floats.Num() - 1; I >= 0; --I) if ((Floats[I].T += Dt) > 1) Floats.RemoveAt(I); MeldungT -= Dt; SichernT -= Dt;
	const float G = O.Gesamt * (bVorn || !O.bStumm ? 1 : 0); Klang->Effekte = G * O.Effekte * .9f; Klang->Musik = 0; Geraeusche(Dt, G * O.Effekte * 1.2f, G * O.Musik * .9f);
	if (UGameUserSettings* U = GEngine->GetGameUserSettings(); U && !bTest && !bLauf) { const float Ziel = bVorn ? U->GetFrameRateLimit() : 20; if (FMath::Abs(GEngine->GetMaxFPS() - Ziel) > .5f) GEngine->SetMaxFPS(Ziel); }
	if (bTest || bLauf) Testen(Dt); if (bTasten) Tasten(Dt); if (bGastTest || bHostTest) NetzTest(Dt);
}

// ---------------------------------------------------------------- Unsichtbare Pruefung: -KzBilder macht Bilder, -KzLauf spielt von allein
void AKzSteuerung::Testen(float Dt)
{
	if (bWarten) { bWarten = false; return; } TestT += Dt; TestMs += Dt; ++TestF;
	if (bLauf)
	{
		if (TestN == 0) { for (int32 I = 0; I < 3; ++I) Loesche(I); Starte(0); TestN = 1; S.Baum[Kz::BAuto] = 1; } if (Schirm != EKzSchirm::Spiel) return; if (S.Wahl.Num()) Karte(0); { // laeuft wirklich zum naechsten noetigen Werk
			if (!S.KranAuto() && S.KranWartet() > 0) for (int32 E : AKzWelt::ModulGrenzen()) if (E > S.Gesetzt) { S.Setze(E, false); break; } if (InMine() || AutoT >= 0 || S.Vorschlag() > 4) BotMine(Dt); else {
			const int32 V = FMath::Max(0, S.Vorschlag()), St = V == 2 || V == 3 ? 1 : V; static FVector Alt; static float Fest = 0; const FVector2D Z(AKzWelt::AktOrt(St)); const FVector2D D = Z - FVector2D(Pos.X, Pos.Y); Geh2 = Nah == St ? FVector::ZeroVector : FVector(D.GetSafeNormal(), 0); BankW = V > 0 && V < 4 ? V : 0;
			if (Nah != St && FVector::Dist2D(Alt, Pos) < .5f) { if ((Fest += Dt) > 2) { Pos = FVector(Z + FVector2D(St > 4 ? -2.8 : 0, St == 0 ? 3 : St == 1 ? -3 : 0), .1); Fest = 0; } } else { Fest = 0; Alt = Pos; } if (Nah == St) { if (Hand != St) HandAn(St); } else if (Hand >= 0) HandAus(); }
			if (FMath::FRand() < Dt * .3f) { S.NachPlan(); FKzZahl P; if (S.PlanNaechstes(P) == -1) for (int32 I = 0; I < 8 && S.Kaufe(S.Engpass(), 1); ++I) {} for (int32 I = 0; I < Kz::GLack; ++I) if (S.Geld * .3 >= S.GerPreis(I)) S.KaufeGeraet(I); for (int32 I = 0; I < Kz::VerbZahl; ++I) if (S.Geld * .3 >= S.VerbPreis(I)) S.KaufeVerb(I); } if (Welt->GoldDa() && !InMine() && AutoT < 0 && FMath::FRand() < Dt * .2f) Pos = Welt->GoldOrt() / 100 - FVector(0, 0, 1.5f);
		}
		if (TestT > 60 * TestN) { UE_LOG(LogTemp, Display, TEXT("KZLAUF min %d Turm %d Abschnitt %d Hoehe %s Francs %s Werke %d %d %d %d %d Bohrer %d %d Maschinen %d Montage %s/s Ort %s"), TestN, S.Turm, S.Abschnitt, *Kz::Laenge(S.Rekord), *Kz::Fmt(S.Geld), S.L[0], S.L[1], S.L[2], S.L[3], S.L[4], S.L[5], S.L[6], S.Masch.Num(), *Kz::Fmt(S.Fluss(), true), *Pos.ToCompactString()); ++TestN; }
		if (TestN > 30) { Sichern(); PlaetzeLesen(); UE_LOG(LogTemp, Display, TEXT("KZLAUF FERTIG Spielstand %s"), Plaetze[0].bDa && Plaetze[0].S.Packen() == S.Packen() ? TEXT("gleich") : TEXT("UNGLEICH")); FPlatformMisc::RequestExit(false); bLauf = false; } return;
	}
	auto Stand = [this](int32 Tu, double An, int32 St, bool bKarte = false, int32 Reiter = 0) { Platz = 2; S = FKzStand(); S.Turm = Tu; S.Teile = S.Soll() * An; while (S.Abschnitt < 9 && An >= FKzTurm::Get().Grenze[S.Abschnitt]) ++S.Abschnitt; if (St) { const int32 Q[7] = { St, St + 2, St + 4, St + 1, St + 3, St, St }; S.MusterAus(Q); } else S.Netz(); for (int32 I = 0; I < 6; ++I) S.Lager[I] = FKzZahl(St ? 25 + I : 0); S.Geld = FKzZahl(4.27, 2 + St * .061 + (St ? 1 : 0)); S.Up[Kz::VPatent] = St / 12; for (int32 I = 0; I < Kz::GeraetZahl; ++I) S.Ger[I] = St >= 14 ? FMath::Max(St >= 24 ? 1 : I < 4 ? 1 : 0, St / 30) : 0; if (St) { const FKzZahl Te = S.Teile, Ge = S.Geld; for (int32 I = 0; I < 240; ++I) { S.Fliess(.25); S.Teile = Te; } S.Geld = Ge; } S.Gesetzt = S.KranFertig(); S.Pruefe(); S.Schwung = .6; if (bKran) KranAn(false); AutoT = -1; BauAn(-1); DingStand = Kz::DingeUnter(S.Rekord); if (bKarte) { S.Offen = 1; S.Mischen(); } Welt->Neu(S); ZeugHand = 0; AnStart(); bTafel = Reiter > 0; Schirm = EKzSchirm::Spiel; UI->Reiter = Reiter; ++UIStand; MeldungT = 0; };
	if (bFilm) // -KzFilm: kurzer Rundgang, jedes Bild wird gespeichert (mit -benchmark -fps=30)
	{
		struct FSz { float D; TFunction<void()> An; TFunction<void(float)> Lauf; }; static int32 Bild = 0; static float Sz = 0; auto Weg = [this](FVector A, FVector B, FRotator R0, FRotator R1, float T) { const FVector Q = FMath::Lerp(A, B, T); Pos.X = Q.X; Pos.Y = Q.Y; if (A.Z > 20) Pos.Z = Q.Z; Blick = FMath::Lerp(R0, R1, FMath::SmoothStep(0.f, 1.f, T)); };
		auto Strasse = [this](int32 J, float A, float L, float T) { const auto& W0 = FKzParis::Get().Autos[J]; float D = 0; const FVector2f Q = W0.Bei(W0.Laenge() * A + L * T, D); const float R = FMath::DegreesToRadians(D); Pos.X = Q.X - FMath::Sin(R) * 5; Pos.Y = Q.Y + FMath::Cos(R) * 5; Blick = FRotator(9, D + 14 * FMath::Sin(T * 5), 0); };
		static const TArray<FSz> Fi = {
			{ 3, [this] {}, [](float) {} },
			{ 3.5f, [this, Stand] { Stand(0, 0, 0); S.Geld = FKzZahl(); }, [this, Weg](float T) { Weg(FVector(117, -6, 0), FVector(124.5f, -1.9f, 0), FRotator(-4, 40, 0), FRotator(-4, 88, 0), T); } },
			{ 13, [this] { Einsteigen(); AKzWelt::WagenO[0] = FVector(126, 0, .1); }, [this](float T) { const FVector C = AKzWelt::WagenO[InMine()]; if (InMine()) { const float X = C.X - 6000, Y = C.Y; const float Zi = Y < -22 ? 90 : 90 + 24; const float Q = Y < -9 ? FMath::Clamp(FMath::FindDeltaAngleDegrees(AKzWelt::WagenG[1], X > 12.6f ? Zi : 90.f) / 14, -1.f, 1.f) : FMath::Clamp(FMath::FindDeltaAngleDegrees(AKzWelt::WagenG[1], 90.f) / 14, -1.f, 1.f); FahrIn = FVector2D(Y > -11 ? (FahrV > .3f ? -1 : 0) : FahrV < 9 ? 1 : 0, Q); } else { const FVector Z = C.X < 146 ? FVector(152, -15, 0) : FVector(FMath::Max(C.X + 12, 165.), -24.6, 0); FahrIn = FVector2D(1, FMath::Clamp(FMath::FindDeltaAngleDegrees(AKzWelt::WagenG[0], (float)(Z - C).Rotation().Yaw) / 16, -1.f, 1.f)); } } },
			{ 3, [this] { Aussteigen(true); AKzWelt::WagenZurueck(); }, [this, Weg](float T) { const FVector M = AKzWelt::MineO(); Weg(M + FVector(15, -9, 0), M + FVector(9, -6, 0), FRotator(2, 150, 0), FRotator(-4, 172, 0), T); Pos.Z = 0; } },
			{ 14, [this] { Pos = AKzWelt::MineO() + FVector(3, -3, 0); }, [this](float) { BotMine(1 / 30.f); } },
			{ 3, [this] { HandAus(); Geh2 = FVector::ZeroVector; Korb[0] = S.KorbMax() * .7; Korb[1] = S.KorbMax() * .3; S.Fuhre[1][0] = S.AutoMax() * .4; S.Fuhre[1][1] = S.AutoMax() * .2; Pos = AKzWelt::AutoOrt(true, 1) + FVector(0, -1, 0); Blick = FRotator(-12, 90, 0); }, [this](float T) { if (T > .3f && Korb[0].M > 0 && Nah == AutoHeck) HandAn(AutoHeck); } },
			{ 3, [this] { Pos = FVector(114, -12.6f, 0); Blick = FRotator(-6, 270, 0); S.Lager[4] = S.Lager[5] = FKzZahl(20); }, [this](float) { if (Hand < 0 && Nah == 0) HandAn(0); } },
			{ 3, [this] { Pos = FVector(114, 12.6f, 0); Blick = FRotator(-8, 90, 0); S.Lager[0] = FKzZahl(20); }, [this](float) { if (Hand < 0 && Nah == 1) HandAn(1); } },
			{ 9, [this, Stand] { Stand(0, .002, 0); S.Geld = FKzZahl(5000); Pos = FVector(112, 0, 0); BauAn(0); }, [this](float T) { static int32 K = 0; if (T < .05f) K = 0; const int32 X = Kz::BX; auto Schau = [this](int32 C) { const FVector2D O = Kz::ZellOrt(C); const FRotator R = (FVector(O, .1) - Pos - FVector(0, 0, 1.12)).Rotation(); Blick = FMath::RInterpTo(Blick, R, 1 / 30.f, 7); }; const int32 A = 21 * X + 18, B = 15 * X + 12; Schau(T < .22f ? B : T < .5f ? A : T < .68f ? A : B); if (K == 0 && T > .2f) { BauKlick(); K = 1; BauAn(3); } if (K == 1 && T > .46f) { BauKlick(); K = 2; BauAn(4); } if (K == 2 && T > .64f) { BauKlick(); K = 3; } if (K == 3 && T > .9f) { BauKlick(); K = 4; BauAn(-1); } } },
			{ 7, [this, Stand] { Stand(0, .26, 40); }, [this, Weg](float T) { Weg(FVector(112, 6, 0), FVector(97, 5, 0), FRotator(-6, 200, 0), FRotator(-12, 190, 0), T); } },
			{ 5, [this, Stand] { Stand(0, .26, 40); }, [this, Weg](float T) { Weg(FVector(116, -20, 0), FVector(114, -26, 0), FRotator(6, 295, 0), FRotator(10, 310, 0), T); } },
			{ 5, [this, Stand] { Stand(0, .20, 14); }, [this, Weg](float T) { Weg(FVector(84, 4, 0), FVector(80, 4, 0), FRotator(4, 200, 0), FRotator(16, 184, 0), T); if (Hand < 0 && Nah == 4) HandAn(4); } },
			{ 17, [this, Stand] { Stand(0, .3, 0); S.Gesetzt = 0; S.Wahl.Reset(); S.Offen = 0; for (int32 E : AKzWelt::ModulGrenzen()) if (E < S.KranFertig()) S.Gesetzt = E; Welt->Neu(S); KranTurm = S.Turm; KranAn(true); const FVector Q = AKzWelt::SlotOrt(S.Gesetzt); Welt->KH.G = FMath::RadiansToDegrees(FMath::Atan2(Q.Y, Q.X)) - 14; Welt->KH.R = Q.Size2D() - 6; Welt->KH.Z = 34; bKranLast = true; Blick = FRotator(-24, Welt->KH.G + 150, 0); }, [this](float T) { // faehrt den Kran wie von Hand
				auto& K = Welt->KH; const bool b = K.bHaengt; const FVector Q = b ? K.M.Pv * AKzWelt::W / 100 : AKzWelt::SlotOrt(S.Gesetzt); static int32 Ge = 0; if (T < .02f) Ge = S.Gesetzt; if (S.Gesetzt > Ge) { Welt->KranSteuer(0, 0, .4f, 1 / 30.f); return; } const float Dg = FMath::FindDeltaAngleDegrees(K.G, (float)FMath::RadiansToDegrees(FMath::Atan2(Q.Y, Q.X))), Dr = Q.Size2D() - K.R; const bool bDa = FMath::Abs(Dg) < 2 && FMath::Abs(Dr) < 2; float We, Ho; const bool bN = Welt->KranNah(S, We, Ho); const float Hoch = bDa ? Ho : b ? Q.Z + K.M.Hoch + 14 - K.Z : 0; const float V = K.G; for (int32 I = 0; I < 2; ++I) Welt->KranSteuer(FMath::Clamp(Dg / 9, -1.f, 1.f), FMath::Clamp(Dr / 9, -1.f, 1.f), FMath::Clamp(Hoch / 7, -1.f, 1.f), 1 / 30.f); Blick.Yaw += K.G - V; if (bN && bDa && (!b || We < 1.2f) && FMath::Abs(Ho) < 2) KranTat(); } },
			{ 4, [this, Stand] { KranAn(false); Stand(0, .3, 40); }, [this, Weg](float T) { Weg(FVector(118, 1, 0), FVector(119.5f, 5, 0), FRotator(-6, 20, 0), FRotator(-10, 40, 0), T); } },
			{ 3.5f, [this, Stand] { Stand(0, .3, 40, false, 5); }, [](float) {} },
			{ 3.5f, [this, Stand] { Stand(0, .3, 24, false, 4); S.Zeug = 7; }, [this](float T) { ZeugHand = T < .3f ? 0 : T < .65f ? 1 : 2; } },
			{ 5, [this, Stand] { Stand(0, .45, 24); bAussen = true; }, [this, Weg](float T) { Weg(FVector(135, 14, 0), FVector(104, 4, 0), FRotator(6, 184, 0), FRotator(10, 180, 0), T); } },
			{ 5, [this, Stand] { bAussen = false; Stand(0, .97, 36); Pos = FVector(-36, -14, 58); }, [this, Weg](float T) { Weg(FVector(-36, -14, 58), FVector(-36, 10, 58), FRotator(-10, 205, 0), FRotator(-8, 165, 0), T); } },
			{ 5, [this, Stand] { Stand(0, .97, 36); }, [this, Strasse](float T) { int32 J = 0; const auto& Q = FKzParis::Get().Autos; for (int32 I = 0; I < Q.Num(); ++I) if (Q[I].Laenge() > Q[J].Laenge()) J = I; Strasse(J, .27f, 38, T); } },
			{ 5.5f, [this, Stand] { Stand(0, .97, 36); }, [this, Weg](float T) { Weg(FVector(318, 84, 0), FVector(284, 74, 0), FRotator(2, 200, 0), FRotator(5, 180, 0), T); } },
			{ 5, [this, Stand] { Stand(0, .97, 36); }, [this, Weg](float T) { Weg(FVector(-548, 30, 0), FVector(-520, 30, 0), FRotator(3, 10, 0), FRotator(8, -6, 0), T); } },
			{ 7, [this, Stand] { Stand(0, .9999, 90); S.Teile = S.Soll(); }, [this](float T) { Blick = FRotator(FMath::Lerp(22.f, 4.f, T), 180, 0); } },
			{ 3, [this, Stand] { Stand(6, .7, 380); }, [this, Weg](float T) { Weg(FVector(125, 0, 0), FVector(112, 0, 0), FRotator(16, 176, 0), FRotator(12, 184, 0), T); } } };
		if (TestN == 0 && Sz == 0 && Bild == 0 && TestT < 4) return; if (TestN >= Fi.Num()) { if (TestT > 0) { Platz = -1; UE_LOG(LogTemp, Display, TEXT("KZFILM FERTIG %d Bilder"), Bild); FPlatformMisc::RequestExit(false); TestT = -99; } return; }
		if (!bGestellt) { Fi[TestN].An(); bGestellt = true; Sz = 0; } MeldungT = 0; Fi[TestN].Lauf(FMath::Clamp(Sz / Fi[TestN].D, 0.f, 1.f)); Sz += Dt; if (Sz > .1f || TestN == 0) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Film/f%05d.png"), Bild++), true, false); if (Sz >= Fi[TestN].D) { HandAus(); ++TestN; bGestellt = false; TestT = 0; } return;
	}
	struct FB { const TCHAR* N; TFunction<void()> F; float Warte; };
	static const TArray<FB> Bi = {
		{ TEXT("01_haupt"), [this] {}, 5 }, { TEXT("02_staende"), [this] { Geh(EKzSchirm::Staende); }, 1 }, { TEXT("03_einstellungen"), [this] { Geh(EKzSchirm::Haupt); Geh(EKzSchirm::Einstellungen); }, 1 }, { TEXT("04_start"), [this, Stand] { Stand(0, 0, 0); S.Geld = FKzZahl(); }, 3 }, { TEXT("05_fuss"), [this, Stand] { Stand(0, .13, 14); Pos = FVector(100, -8, 0); Blick = FRotator(4, 172, 0); }, 5 },
		{ TEXT("20_montage"), [this, Stand] { Stand(0, .22, 14); Pos = FVector(82, 3, 0); Blick = FRotator(12, 190, 0); HandAn(4); }, 3 }, { TEXT("21_aussen"), [this, Stand] { Stand(0, .45, 24); Pos = FVector(108, 8, 0); Blick = FRotator(6, 184, 0); bAussen = true; }, 3 }, { TEXT("22_marsfeld"), [this, Stand] { Stand(0, .97, 36); bAussen = false; Pos = FVector(430, 10, 0); Blick = FRotator(10, 181, 0); }, 3 }, { TEXT("23_strasse"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(330, 124, 0); Blick = FRotator(6, 196, 0); }, 3 },
		{ TEXT("24_seine"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(-300, 6, 0); Blick = FRotator(12, -8, 0); }, 3 }, { TEXT("25_trocadero"), [this, Stand] { Stand(0, .8, 36); Pos = FVector(-110, 0, 0); Blick = FRotator(2, 180, 0); }, 3 }, { TEXT("26_etage1"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(35, 4, 58); Blick = FRotator(-6, 0, 0); }, 3 }, { TEXT("27_etage3"), [this, Stand] { Stand(0, .99, 0); Pos = FVector(-7, 0, 277); Blick = FRotator(-14, 185, 0); }, 3 }, { TEXT("28_etage3b"), [this, Stand] { Stand(0, .99, 0); Pos = FVector(6, 6, 277); Blick = FRotator(-12, 30, 0); }, 3 }, { TEXT("35_park"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(290, 78, 0); Blick = FRotator(2, 190, 0); }, 3 }, { TEXT("36_huegel"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(-535, 20, 25); Blick = FRotator(4, -3, 0); }, 3 }, { TEXT("37_viertel"), [this, Stand] { Stand(0, .97, 36); const auto& Q = FKzParis::Get().Autos; int32 J = 0; for (int32 I = 0; I < Q.Num(); ++I) if (Q[I].Laenge() > Q[J].Laenge()) J = I; float D = 0; const FVector2f A = Q[J].Bei(Q[J].Laenge() * .3f, D); Pos = FVector(A.X, A.Y, FKzParis::Get().Boden(FVector2D(A))); Blick = FRotator(6, D, 0); }, 3 }, { TEXT("38_viertel2"), [this] { const auto& Q = FKzParis::Get().Autos; const auto& Weg = Q[Q.Num() - 1]; float D = 0; const FVector2f A = Weg.Bei(Weg.Laenge() * .6f, D); Pos = FVector(A.X, A.Y, FKzParis::Get().Boden(FVector2D(A))); Blick = FRotator(8, D + 25, 0); }, 1 }, { TEXT("30_dach"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(-36, -10, 58); Blick = FRotator(-10, 195, 0); }, 3 }, { TEXT("31_strasse2"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(420, -165, 0); Blick = FRotator(8, 200, 0); }, 3 }, { TEXT("32_mehrspieler"), [this] { Platz = -1; Geh(EKzSchirm::Mehr); }, 1 },
		{ TEXT("33_freunde"), [this, Stand] { Stand(0, .3, 24); S.Zeug = 127; ZeugHand = 4; Pos = FVector(104, 0, 0); Blick = FRotator(-2, 180, 0); for (int32 I = 0; I < 3; ++I) { FKzFigur F; F.Id = I; F.Name = I == 0 ? TEXT("Marcel") : I == 1 ? TEXT("Lucien") : TEXT("Henri"); F.Soll = F.Ist = FVector(100.5f - I * .3f, -2 + I * 2, .1f); F.SollDreh = F.Dreh = I * 35 - 30; F.Zeug = I * 2 + 1; F.Hand = I == 1 ? 0 : -1; Welt->Figuren.Add(F); } bGestelltFig = true; }, .05f }, { TEXT("34_werkzeug"), [this, Stand] { bGestelltFig = false; Stand(0, .3, 24, false, 4); S.Zeug = 7; }, 2 },
		{ TEXT("40_band"), [this, Stand] { Stand(0, .30, 40); Pos = FVector(116, 5, 0); Blick = FRotator(-6, 195, 0); }, 4 }, { TEXT("41_band2"), [this, Stand] { Stand(0, .30, 40); Pos = FVector(100, 5, 0); Blick = FRotator(-12, 190, 0); }, 4 }, { TEXT("42_zulage"), [this, Stand] { Stand(0, .3055, 40); Pos = FVector(78, 12, 0); Blick = FRotator(6, 205, 0); }, 3 }, { TEXT("43_kran"), [this, Stand] { Stand(0, .55, 40); Pos = FVector(128, 40, 0); Blick = FRotator(17, 198, 0); }, 14 }, { TEXT("44_training"), [this, Stand] { Stand(0, .3, 40); Pos = FVector(118, 3, 0); Blick = FRotator(-10, 30, 0); }, 2 }, { TEXT("45_geraete"), [this, Stand] { Stand(0, .3, 40, false, 5); }, 3 }, { TEXT("46_nest"), [this, Stand] { Stand(0, .45, 40); Pos = FVector(94, -34, 0); Blick = FRotator(2, 185, 0); }, 4 }, { TEXT("47_schleuder"), [this, Stand] { Stand(0, .45, 40); Pos = FVector(92, 36, 0); Blick = FRotator(4, 200, 0); }, 4 },
		{ TEXT("60_ente"), [this, Stand] { Stand(0, 0, 0); S.Geld = FKzZahl(); Pos = FVector(119.5, -5, 0); Blick = FRotator(-8, 40, 0); }, 2 },
		{ TEXT("61_vorort"), [this, Stand] { Stand(0, 0, 0); Pos = AKzWelt::MineO() + FVector(18.5, -9, 0); Blick = FRotator(0, 158, 0); }, 3 },
		{ TEXT("62_garten"), [this, Stand] { Stand(0, 0, 0); S.Fuhre[1][0] = S.AutoMax() * .5; S.Fuhre[1][1] = S.AutoMax() * .25; for (int32 K = 0; K < 5; ++K) for (int32 N = 0; N < 60 && !S.Frei(S.Knollen[K]); ++N) S.Grabe(S.Knollen[K].X, S.Knollen[K].Y); Pos = AKzWelt::MineO() + FVector(7.2, -3, 0); Blick = FRotator(-14, 172, 0); }, 3 },
		{ TEXT("63_erz"), [this, Stand] { Stand(0, 0, 0); int32 K = 0; for (int32 N = 0; N < 60 && !S.Frei(S.Knollen[K]); ++N) S.Grabe(S.Knollen[K].X, S.Knollen[K].Y); const FVector Q = AKzWelt::MineO() + FVector(S.Knollen[K].X, S.Knollen[K].Y, S.Knollen[K].Z); Pos = Q + FVector(1.8, .3, 0); Pos.Z = S.GartenZ(S.Knollen[K].X + 1.8f, S.Knollen[K].Y + .3f); Blick = (Q - Pos - FVector(0, 0, 1.12)).Rotation(); }, 1.5f },
		{ TEXT("72_schacht"), [this, Stand] { Stand(0, 0, 0); for (int32 N = 0; N < 1100; ++N) S.Grabe(0, 0); Pos = AKzWelt::MineO() + FVector(2.7, .4, 0); Pos.Z = S.GartenZ(2.7f, .4f); Blick = FRotator(-62, 188, 0); }, 1.5f }, { TEXT("73_tief"), [this] { Pos = AKzWelt::MineO() + FVector(.5, 0, S.GartenZ(.5f, 0)); Blick = FRotator(-12, 160, 0); }, 1.5f }, { TEXT("74_hoch"), [this] { Blick = FRotator(72, 160, 0); }, 1.f },
		{ TEXT("75_kurve"), [this, Stand] { Stand(0, .30, 40); const FVector2D C = Kz::ZellOrt(4 * Kz::BX + 21); Pos = FVector(C.X + 1.5, C.Y + 4.2, 0); Blick = (FVector(C, .3) - Pos - FVector(0, 0, 1.12)).Rotation(); }, 5 }, { TEXT("76_kurve2"), [this] { const FVector2D C = Kz::ZellOrt(29 * Kz::BX + 15); Pos = FVector(C.X + 4, C.Y - 1.5, 0); Blick = (FVector(C, .3) - Pos - FVector(0, 0, 1.12)).Rotation(); }, 2 },
		{ TEXT("64_laden"), [this, Stand] { Stand(0, 0, 0); S.Fuhre[1][0] = S.AutoMax() * .6; S.Fuhre[1][1] = S.AutoMax() * .3; Korb[0] = S.KorbMax(); Pos = AKzWelt::AutoOrt(true, 1) + FVector(0, -1, 0); Blick = FRotator(-12, 90, 0); }, 2 },
		{ TEXT("68_fahren"), [this, Stand] { Stand(0, 0, 0); Einsteigen(); AKzWelt::WagenO[0] = FVector(156, -24.6, .1); FahrIn = FVector2D(1, 0); }, 2.2f }, { TEXT("69_haube"), [this] { bHaube = true; }, .4f }, { TEXT("70_vorort"), [this] { bHaube = false; AKzWelt::WagenO[0].X = 205; }, 3.6f },
		{ TEXT("65_pult"), [this, Stand] { bHaube = false; FahrIn = FVector2D::ZeroVector; Stand(0, .02, 0); S.Gesetzt = 0; Welt->Neu(S); Korb[0] = FKzZahl(); Pos = AKzWelt::PultOrt() + FVector(3.4, 2, 0); Blick = FRotator(8, 208, 0); }, 3 }, { TEXT("71_lift"), [this] { LiftAn(true); }, 1.4f },
		{ TEXT("66_kabine"), [this, Stand] { Stand(0, .30, 0); S.Gesetzt = 0; S.Wahl.Reset(); S.Offen = 0; for (int32 E : AKzWelt::ModulGrenzen()) if (E < S.KranFertig()) S.Gesetzt = E; Welt->Neu(S); KranTurm = S.Turm; KranAn(true); Blick = FRotator(-10, 0, 0); }, 4 },
		{ TEXT("77_galerie"), [this, Stand] { Stand(0, .30, 0); S.Gesetzt = 0; S.Wahl.Reset(); S.Offen = 0; for (int32 E : AKzWelt::ModulGrenzen()) if (E < S.KranFertig()) S.Gesetzt = E; Welt->Neu(S); Welt->KH.G = 0; KranTurm = S.Turm; KranAn(true); KranAn(false); Pos = Welt->StegOrt(3.4f, .2f); Blick = FRotator(-6, -118, 0); }, 3 }, { TEXT("78_innen"), [this] { Pos = Welt->StegOrt(-.25f, -4.6f); Blick = FRotator(-14, -14, 0); }, 1.5f }, { TEXT("79_glas"), [this] { KranAn(true); Welt->KH.R = 24; Blick = FRotator(-48, 12, 0); }, 2 }, { TEXT("80_aussen"), [this] { Pos = Welt->StegOrt(3.4f, .2f); KranAn(false); bAussen = true; Pos = Welt->StegOrt(0, -3); Blick = FRotator(-20, 60, 0); }, 1.5f },
		{ TEXT("81_sockel"), [this, Stand] { bAussen = false; Stand(0, .2, 0); Pos = FVector(92, -92, 0); Blick = FRotator(4, 135, 0); }, 3 }, { TEXT("82_etage"), [this, Stand] { Stand(0, .75, 0); Pos = FVector(110, -110, 40); VZ = 14; Blick = FRotator(8, 135, 0); }, .9f }, { TEXT("83_abbau"), [this, Stand] { Stand(0, .01, 0); S.BaueM(Kz::WOfen, 21 * Kz::BX + 18); Pos = FVector(108, 0, .1); Blick = FRotator(-5, 125, 0); BauAn(0); bPadX = true; }, .6f }, { TEXT("84_leer"), [this] { bPadX = false; BauAn(-1); }, .2f },
		{ TEXT("85_frage"), [this, Stand] { Stand(0, 0, 0); TutFrage(); }, 1.5f }, { TEXT("86_tutorial"), [this] { Antwort(true); Pos = FVector(112, 3, 0); Blick = FRotator(-4, 20, 0); }, 1.5f }, { TEXT("87_schmiede"), [this] { S.Lager[4] = S.Lager[5] = FKzZahl(9); Pos = FVector(112, 0, 0); Blick = FRotator(2, 215, 0); }, 1.5f }, { TEXT("88_ohne"), [this, Stand] { Stand(0, .2, 30); Pos = FVector(118, 0, 0); Blick = FRotator(2, 180, 0); }, 2 },
		{ TEXT("97_tasten"), [this] { Geh(EKzSchirm::Haupt); Geh(EKzSchirm::Einstellungen); Geh(EKzSchirm::Tasten); }, 1 },
		{ TEXT("89_feier"), [this, Stand] { bFestTest = true; Stand(0, 1, 30); S.Abschnitt = 10; S.Offen = 0; S.Wahl.Reset(); S.Turm = 0; S.bHalt = true; S.Teile = S.Soll(); S.Gesetzt = FKzTurm::Get().Teile.Num(); Welt->Neu(S); Pos = FVector(61, 1.5, 0); Blick = FRotator(6, 184, 0); }, 9 }, { TEXT("90_feuerwerk"), [this] { S.bSchnitt = true; Pos = FVector(128, 2, 0); Blick = FRotator(22, 180, 0); }, 6 },
		{ TEXT("91_dampf"), [this, Stand] { bFestTest = false; Stand(1, .4, 20); S.Ger[Kz::GHaenger] = 1; S.Lack = 1; for (int32 C : { 17 * Kz::BX + 12, 25 * Kz::BX + 12 }) S.Dampf.Add(C); S.Netz(); Pos = FVector(Kz::ZellOrt(17 * Kz::BX + 12), 0) + FVector(4.4, 0, 0); Blick = FRotator(-6, 180, 0); }, 3 }, { TEXT("92_ente"), [this] { Pos = AKzWelt::WagenO[0] + FVector(3.2, 5.6, 0); Blick = FRotator(-8, 232, 0); }, 2 },
		{ TEXT("93_schiff"), [this, Stand] { Stand(3, .3, 20); S.Offen = 0; S.Wahl.Reset(); Welt->GoldSetze(FVector(96, 6, 1.5) * 100); Pos = FVector(124, 4, 0); Blick = FRotator(24, 178, 0); }, 8.5f }, { TEXT("94_nacht"), [this, Stand] { Stand(6, .5, 30); S.Offen = 0; S.Wahl.Reset(); Pos = FVector(126, 0, 0); Blick = FRotator(8, 180, 0); }, 6 }, { TEXT("95_nebel"), [this, Stand] { Stand(5, .5, 30); S.Offen = 0; S.Wahl.Reset(); Pos = FVector(126, 0, 0); Blick = FRotator(8, 180, 0); }, 7 },
		{ TEXT("96_edel"), [this, Stand] { Stand(2, 0, 0); S.Offen = 0; S.Wahl.Reset(); const FKzKnolle& K = S.Knollen[2]; for (int32 N = 0; N < 80 && !S.Frei(K); ++N) S.Grabe(K.X, K.Y); for (int32 N = 0; N < 3; ++N) S.Grabe(K.X, K.Y); Pos = AKzWelt::MineO() + FVector(K.X + 2.6, K.Y, S.GartenZ(K.X + 2.6f, K.Y)); Blick = (AKzWelt::MineO() + FVector(K.X, K.Y, K.Z) - Pos - FVector(0, 0, 1.12)).Rotation(); }, 3 },
		{ TEXT("13_lager"), [this, Stand] { bFestTest = false; Stand(0, .3, 6); Pos = FVector(96, 43.5, .1); Blick = FRotator(-5, 60, 0); }, 3 }, { TEXT("14_nord"), [this] { Pos = FVector(98, -43, .1); Blick = FRotator(-5, -118, 0); }, 1.5f }, { TEXT("15_mitte"), [this] { Pos = FVector(30, 3, .1); Blick = FRotator(2, 160, 0); }, 1.5f },
		{ TEXT("16_gehweg"), [this] { FVector Z(0); double Be = 1e9; for (const FKzParis::FDing& Q : FKzParis::Get().Dinge) if (FKzParis::Netze()[Q.Netz] == TEXT("SM_G_SCafe")) { const double L = FVector::Dist2D(Q.Ort, FVector(230, 120, 0)); if (L < Be) { Be = L; Z = Q.Ort; Blick = FRotator(-4, Q.Dreh + 125, 0); Pos = Q.Ort + FRotator(0, Q.Dreh, 0).RotateVector(FVector(5.5, -7, .1)); } } }, 2.5f },
		{ TEXT("29_gehweg2"), [this] { double Be = 1e9; for (const FKzParis::FDing& Q : FKzParis::Get().Dinge) if (FKzParis::Netze()[Q.Netz] == TEXT("SM_G_SKiosk")) { const double L = FVector::Dist2D(Q.Ort, FVector(230, -120, 0)); if (L < Be) { Be = L; Blick = FRotator(-3, Q.Dreh + 150, 0); Pos = Q.Ort + FRotator(0, Q.Dreh, 0).RotateVector(FVector(6.5, -3.5, .1)); } } }, 2.5f },
		{ TEXT("30_garten"), [this] { AnStart(); Pos = AKzWelt::MineO() + FVector(9.4, 24, 0); Blick = FRotator(-4, -150, 0); }, 2.5f }, { TEXT("32_strasse"), [this] { Pos = AKzWelt::MineO() + FVector(20, -26, 0); Blick = FRotator(-3, 78, 0); }, 1.5f },
		{ TEXT("67_last"), [this] { bool b; const FVector Zo = AKzWelt::SlotOrt(S.Gesetzt); auto& K = Welt->KH; K.G = FMath::RadiansToDegrees(FMath::Atan2(Zo.Y, Zo.X)); K.R = Zo.Size2D(); S.Wahl.Reset(); S.Offen = 0; K.Z = 3; for (int32 I = 0; I < 40 && !Welt->KH.bHaengt; ++I, K.Z += 1) Welt->KranGreif(S, b); K.Z = 55; K.Sk = 1; const FVector T = K.M.Pv * AKzWelt::W / 100; K.G = FMath::RadiansToDegrees(FMath::Atan2(T.Y, T.X)) + 9; K.R = T.Size2D() + 8; bKranLast = true; Blick = FRotator(-24, K.G + 150, 0); }, 1.5f },
		{ TEXT("51_schmiede"), [this, Stand] { if (bKran) KranAn(false); Stand(0, 0, 0); S.Geld = FKzZahl(); S.Lager[4] = S.Lager[5] = FKzZahl(9); Pos = FVector(114, -12.4f, 0); Blick = FRotator(-5, 270, 0); }, 1.2f }, { TEXT("52_bank"), [this, Stand] { Stand(0, 0, 0); S.Lager[0] = FKzZahl(5); Pos = FVector(114, 12.6f, 0); Blick = FRotator(-8, 90, 0); }, 1.2f },
		{ TEXT("53_bauen"), [this, Stand] { Stand(0, .01, 0); S.Geld = FKzZahl(5000); Pos = FVector(112, 0, 0); Blick = FRotator(-7, 180, 0); BauAn(0); }, 1.2f }, { TEXT("54_bandbau"), [this, Stand] { Stand(0, .01, 0); S.Geld = FKzZahl(90000); S.BaueM(Kz::WOfen, 21 * Kz::BX + 18); S.BaueM(Kz::WNiete, 15 * Kz::BX + 12); Pos = FVector(112, 6, 0); Blick = (FVector(Kz::ZellOrt(15 * Kz::BX + 12), .1) - Pos - FVector(0, 0, 1.12)).Rotation(); BauAn(4); BauA = 21 * Kz::BX + 18; }, 1.2f }, { TEXT("55_bohrer"), [this, Stand] { Stand(0, .2, 30); Pos = FVector(113, -24, 0); Blick = FRotator(8, 305, 0); }, 2 }, { TEXT("56_werke"), [this, Stand] { Stand(0, .2, 30, false, 0); bTafel = true; ++UIStand; }, 2 }, { TEXT("57_oben"), [this, Stand] { Stand(0, .2, 30); Pos = FVector(128, 0, 45); Blick = FRotator(-50, 180, 0); VZ = 30; }, .4f },
		{ TEXT("29_aufzug"), [this, Stand] { Stand(0, .6, 36); Pos = FVector(73, -45, 0); Blick = FRotator(10, 225, 0); }, 3 },
		{ TEXT("06_etage1_karte"), [this, Stand] { Stand(0, .50, 32, true); Welt->GoldStart(); }, 6 }, { TEXT("07_etage2"), [this, Stand] { Stand(0, .76, 55, false, 1); }, 5 }, { TEXT("08_fast"), [this, Stand] { Stand(0, .97, 36); }, 5 }, { TEXT("09_uebergang"), [this, Stand] { Stand(0, .99999, 90); S.Teile = S.Soll(); }, 1.9f }, { TEXT("10_turm2"), [this, Stand] { Stand(1, .35, 120, false, 3); }, 5 }, { TEXT("11_turm3"), [this, Stand] { Stand(2, .62, 170); }, 5 },
		{ TEXT("12_turm4"), [this, Stand] { Stand(3, .8, 220); }, 5 }, { TEXT("13_turm5_ausstellung"), [this, Stand] { Stand(4, .3, 260, false, 2); S.Med = 14; }, 5 }, { TEXT("14_turm7"), [this, Stand] { Stand(6, .7, 380); }, 5 }, { TEXT("15_turm13"), [this, Stand] { Stand(12, .9, 700); }, 5 }, { TEXT("16_turm25"), [this, Stand] { Stand(24, .45, 1400); }, 5 }, { TEXT("17_turm40"), [this, Stand] { Stand(39, .8, 2400); }, 5 },
		{ TEXT("18_pause"), [this] { Geh(EKzSchirm::Pause); }, 1 }, { TEXT("19_frage"), [this] { Geh(EKzSchirm::Spiel); Ausstellung(); }, 1 } };
	if (TestN < Bi.Num() && !bGestellt) { static FString Nur; static bool bLies = FParse::Value(FCommandLine::Get(), TEXT("KzNur="), Nur, false); if (bLies) { TArray<FString> L; Nur.ParseIntoArray(L, TEXT(",")); while (TestN < Bi.Num() && !L.Contains(FString(Bi[TestN].N).Left(2))) ++TestN; } }
	if (TestN >= Bi.Num()) { if (TestT > 2) { Platz = -1; UE_LOG(LogTemp, Display, TEXT("KZBILDER FERTIG")); FPlatformMisc::RequestExit(false); TestT = -99; } return; }
	if (!bGestellt) { Bi[TestN].F(); bGestellt = true; FKzMess::Aus(1); TestT = 0; TestMs = 0; TestF = 0; return; }
	if (TestT > Bi[TestN].Warte) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Bilder") / FString(Bi[TestN].N) + TEXT(".png"), true, false); UE_LOG(LogTemp, Display, TEXT("KZBILD %s ms=%.1f Spiel %.1f Zeichnen %.1f Grafik %.1f |%s"), Bi[TestN].N, TestMs / FMath::Max(1, TestF) * 1000, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), *FKzMess::Aus(TestF)); ++TestN; bGestellt = false; TestT = 0; bWarten = true; }
}

// -KzHost und -KzGast: zwei echte Spiele verbinden sich ueber das Netzwerk und bauen zusammen
void AKzSteuerung::NetzTest(float Dt)
{
	static int32 N = 0; static float T = 0; static double G0 = 0; T += Dt; auto Aus = [this](const TCHAR* W) { UE_LOG(LogTemp, Display, TEXT("KZNETZ %s %s: Leute %d Figuren %d Francs %s Werke %d %d Griffe %.0f Zeug %d Maschinen %d Baender %d Teile %s Fuhre %s %s Gesetzt %d Garten %08x Knolle %d"), bHostTest ? TEXT("Gastgeber") : TEXT("Gast"), W, Netz ? Netz->Leute.Num() : 0, Welt->Figuren.Num(), *Kz::Fmt(S.Geld), S.L[0], S.L[1], S.Griffe, S.Zeug, S.Masch.Num(), S.Linien.Num(), *Kz::Fmt(S.Teile), *Kz::Fmt(S.Fuhre[1][0] + S.Fuhre[1][1], true), *Kz::Fmt(S.Fuhre[0][0] + S.Fuhre[0][1], true), S.Gesetzt, FCrc::MemCrc32(S.Tief, sizeof(S.Tief)), S.Knollen.Num() ? S.Knollen[0].N : -1); };
	if (bHostTest)
	{
		if (N == 0 && T > 1) { Loesche(0); bHosten = true; Starte(0); S.Geld = FKzZahl(5000); S.Teile = FKzZahl(50); for (FKzZahl& Q : S.Lager) Q = FKzZahl(12); N = 1; T = 0; } else if (N >= 1 && T > 8) { Aus(TEXT("Stand")); T = 0; if (++N > 12) { FPlatformMisc::RequestExit(false); } }
		if (N == 3 && T < .1f) { S.Offen = 1; S.Mischen(); }
	}
	else
	{
		if (N == 0 && T > 1) { if (!bVerbunden && !Gast()) { Geh(EKzSchirm::Mehr); N = 1; T = 0; } } else if (N == 1 && (Ruf.Funde.Num() || T > 6)) { UE_LOG(LogTemp, Display, TEXT("KZNETZ Gast findet %d Baustellen"), Ruf.Funde.Num()); O.Name = TEXT("Gast"); Beitrete(TEXT("127.0.0.1")); N = 2; T = 0; } else if (N == 2 && bVerbunden && T > 1) { Aus(TEXT("angekommen")); Pos = AKzWelt::AktOrt(0) + FVector(0, 3, .1); G0 = S.Griffe; N = 3; T = 0; }
		else if (N == 3) { if (Hand < 0 && Nah == 0) HandAn(0); if (T > 5) { HandAus(); auto Setz = [this](int32 Nr, int32 A, int32 Z) { BauAn(Nr); BauA = A; BauZiel = Z; bBauOk = true; BauKlick(); BauAn(-1); }; Setz(3, -1, 21 * Kz::BX + 18); Setz(0, -1, 13 * Kz::BX + 12); Setz(4, 21 * Kz::BX + 18, 13 * Kz::BX + 12); KaufW(4); KaufZ(1); N = 4; T = 0; } } else if (N == 4 && T > 1.5f) { Aus(TEXT("hat gearbeitet")); Pos = FVector(79, 0, .1f); N = 5; T = 0; } else if (N == 5) { if (Hand < 0 && Nah == 4) HandAn(4); if (T > 4) { HandAus(); N = 6; T = 0; } } else if (N == 6 && (S.Wahl.Num() || T > 12)) { UE_LOG(LogTemp, Display, TEXT("KZNETZ Gast Karten %d"), S.Wahl.Num()); if (S.Wahl.Num()) Karte(0); for (int32 E : AKzWelt::ModulGrenzen()) if (E > S.Gesetzt) { if (S.Setze(E, false)) Senden(TuKran, E, 0); break; } N = 7; T = 0; Losfahren(); } else if (N == 7 && T < 24) { if (InMine()) BotMine(Dt); if (T > 23) { HandAus(); Geh2 = FVector::ZeroVector; } } else if (N == 7 && T > 26) { Aus(TEXT("Ende")); N = 8; T = 0; ZumHaupt(); } else if (N == 8 && T > 5) { UE_LOG(LogTemp, Display, TEXT("KZNETZ Gast zurueck im Menue %d Modus %d"), Schirm == EKzSchirm::Haupt, (int32)GetNetMode()); N = 9; FPlatformMisc::RequestExit(false); }
	}
}
