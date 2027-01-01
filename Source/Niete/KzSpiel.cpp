#include "KzSpiel.h"
#include "KzOnline.h"
#include "Misc/FileHelper.h"
#include "KzSprache.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "KzWelt.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "KzParis.h"
#include "KzTurm.h"
#include "KzKlang.h"
#include "KzHoer.h"
#include "KzUI.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Framework/Application/SlateApplication.h"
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
bool AKzSteuerung::SchreibStand(int32 P, const FKzStand& X, const FKzZahl* PersoenlicherKorb) const
{
	const FString D = PlatzDatei(P), N = D + TEXT(".neu"); if (!FFileHelper::SaveStringToFile(X.Packen(PersoenlicherKorb), *N, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) return false;
	IFileManager& F = IFileManager::Get();
	// Never rotate a broken primary over the last recoverable backup.
	FString AltText; FKzStand Alt;
	if (F.FileExists(*D) && FFileHelper::LoadFileToString(AltText, *D) && Alt.Laden(AltText))
		if (F.Copy(*(D + TEXT(".alt")), *D) != COPY_OK) return false;
	return F.Move(*D, *N, true);
}
bool AKzSteuerung::Sichern()
{
	if (Platz < 0 || Platz > 2 || Gast()) return false; S.Zeit = FDateTime::UtcNow().ToUnixTimestamp(); // The replicated/shared stand does not own player-specific cargo. Include the local host basket only when writing to disk.
	const bool b = SchreibStand(Platz, S, Korb); SichernText = b ? TEXT("Gespeichert") : TEXT("Speichern fehlgeschlagen"); SichernT = b ? 2 : 8; SichernUhr = 0; return b;
}
void AKzSteuerung::PlaetzeLesen()
{
	for (int32 I = 0; I < 3; ++I)
	{
		FKzPlatz& P = Plaetze[I]; P = FKzPlatz(); FString T; const FString D = PlatzDatei(I); const bool bEins = FFileHelper::LoadFileToString(T, *D);
		if (bEins && P.S.Laden(T)) { P.bDa = true; continue; }
		if (FFileHelper::LoadFileToString(T, *(D + TEXT(".alt"))) && P.S.Laden(T)) { P.bDa = true; continue; } // Sicherheitskopie
		P.bKaputt = IFileManager::Get().FileExists(*D) || IFileManager::Get().FileExists(*(D + TEXT(".alt")));
	}
}
static bool KzFreieTaste(const FKey& K)
{
	static const TArray<FKey> Fest = { EKeys::Escape, EKeys::K, EKeys::L, EKeys::J, EKeys::H, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::LeftCommand, EKeys::RightCommand };
	return K.IsValid() && !K.IsGamepadKey() && !K.IsMouseButton() && !Fest.Contains(K);
}
void AKzSteuerung::OptionenLesen()
{
	TArray<FString> Z; if (!FFileHelper::LoadFileToStringArray(Z, *(Ordner() / TEXT("Optionen.txt")))) return;
	for (const FString& L : Z) { FString N, W; if (!L.Split(TEXT(" "), &N, &W)) continue; const float F = FCString::Atof(*W); if (N == TEXT("Gesamt")) O.Gesamt = FMath::Clamp(F, 0.f, 1.f); else if (N == TEXT("Effekte")) O.Effekte = FMath::Clamp(F, 0.f, 1.f); else if (N == TEXT("Musik")) O.Musik = FMath::Clamp(F, 0.f, 1.f); else if (N == TEXT("Skala")) O.Skala = FMath::Clamp(F, .7f, 1.4f); else if (N == TEXT("Name")) O.Name = W.Left(16); else if (N == TEXT("Adresse")) O.Adresse = W; else if (N == TEXT("Maus")) O.Maus = FMath::Clamp(F, .2f, 3.f); else if (N == TEXT("Sicht")) O.Sicht = FMath::Clamp(F, 60.f, 110.f); else if (N == TEXT("Drehen")) O.bDrehen = F > 0; else if (N == TEXT("Wackeln")) O.bWackeln = F > 0; else if (N == TEXT("Stumm")) O.bStumm = F > 0; else if (N == TEXT("Wiss")) O.bWiss = F > 0; else if (N == TEXT("Sichern")) O.Sichern = FMath::Clamp((int32)F, 10, 300); else if (N == TEXT("Englisch")) O.Englisch = FMath::Clamp((int32)F, -1, 1); else if (N.Len() > 2 && N.StartsWith(TEXT("K_"))) { const int32 I = FCString::Atoi(*N + 2); const FKey K(*W); if (I >= 0 && I < O.KZahl && K.IsValid()) O.Tasten[I] = K; } else if (N == TEXT("Platz")) O.LetzterPlatz = FMath::Clamp((int32)F, -1, 2); }
	// Repair legacy reserved or duplicate bindings in memory only; preserve all other choices.
	TSet<FKey> Belegt;
	for (FKey& K : O.Tasten) { if (!KzFreieTaste(K) || Belegt.Contains(K)) K = FKey(); else Belegt.Add(K); }
	for (int32 I=0; I<O.KZahl; ++I) if (!O.Tasten[I].IsValid()) {
		const FKey Wunsch=O.Standard()[I]; if (!Belegt.Contains(Wunsch)) O.Tasten[I]=Wunsch;
		else for(int32 J=0;J<O.KZahl;++J) if(!Belegt.Contains(O.Standard()[J])) { O.Tasten[I]=O.Standard()[J]; break; }
		Belegt.Add(O.Tasten[I]);
	}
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
	Welt->BeimAufprall = [this](float L) { if (TonT <= 0 && Schirm == EKzSchirm::Spiel) { LautBei(EKzLaut::Hammer, S.AktOrt(4) + FVector(0, 0, 2), L * .55f, FMath::FRandRange(1.15f, 1.35f)); TonT = .06f; } };
	Welt->BeimFest = [this](int32 Art, const FVector& M) { if (Schirm == EKzSchirm::Spiel) LautBei(Art ? EKzLaut::Knall : EKzLaut::Rakete, M, Art ? 1.3f : .7f); };
	Welt->BeiNeuemTurm = [this]() { if (Schirm == EKzSchirm::Spiel) Ton((int32)EKzTon::Stufe); };
	for (int32 I = 0; I < Kz::ZeugZahl; ++I) BilderZ.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_Z%d.B_Z%d"), I, I)));
	for (int32 I = 0; I < Kz::GeraetZahl; ++I) BilderG.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_G%d.B_G%d"), I, I)));
	for (int32 I = 0; I < 5; ++I) { BilderW.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_W%d.B_W%d"), I, I))); BilderI.Add(I < 4 ? LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_I%d.B_I%d"), I, I)) : BilderW[4].Get()); } for (int32 I = 4; I < 6; ++I) BilderI.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_I%d.B_I%d"), I, I))); for (int32 I = 0; I < 5; ++I) BilderW.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_B%d.B_B%d"), I, I))); for (int32 I = 0; I < Kz::DingeFest + Kz::DingeJenseits; ++I) Bilder.Add(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KZ/Bilder/B_D%d.B_D%d"), I, I)));
	{ const int32 Q[7] = { 60, 63, 66, 69, 72, 60, 60 }; Demo.MusterAus(Q); } Demo.Teile = FKzZahl(Kz::TurmTeile * .55); Demo.Rekord = 4.3; Welt->Neu(Demo);
	SAssignNew(UI, SKzUI).C(this); UIHuelle = SNew(SDPIScaler).DPIScale_Lambda([this] {
		// Respect the selected scale unless the full logical HUD could not fit.
		// Slate applies the same layout transform to rendering, input and hit tests.
		const UGameViewportClient* VP=GetWorld()?GetWorld()->GetGameViewport():nullptr;
		if (!VP) return O.Skala;
		FVector2D Sz(0,0); VP->GetViewportSize(Sz);
		if (Sz.X<=0||Sz.Y<=0) return O.Skala;
		return FMath::Min(O.Skala, static_cast<float>(FMath::Min(Sz.X/1280.,Sz.Y/720.)));
	})[UI.ToSharedRef()]; if (GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->AddViewportWidgetContent(UIHuelle.ToSharedRef(), 5);
	PadStart(true); FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); M.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); SetInputMode(M); LetzteZeit = FPlatformTime::Seconds(); if (Gast()) { Platz = 9; AnStart(); Geh(EKzSchirm::Spiel); Melde(TEXT("Verbunden"), TEXT("Die Baustelle wird geladen ..."), 6); } else if (!NetzFehler.IsEmpty()) Geh(EKzSchirm::Mehr);
	if (bErst && !bTest && !bLauf && !GIsEditor) { if (UGameUserSettings* G = GEngine->GetGameUserSettings()) { G->SetFullscreenMode(EWindowMode::WindowedFullscreen); G->SetScreenResolution(G->GetDesktopResolution()); G->SetOverallScalabilityLevel(3); G->SetFrameRateLimit(120); G->SetVSyncEnabled(false); G->ApplySettings(false); } OptionenSichern(); }
}
void AKzSteuerung::EndPlay(const EEndPlayReason::Type R)
{
	PadStart(false); if (!UI) { if(bTrainDirty&&GetWorld())if(AKzSteuerung* C=Chef();C&&C!=this)TrainingSaveRemote(C,true); Super::EndPlay(R); return; } Ruf.Aus(); FKzOnline::Get().Schliesse(); if (Platz >= 0) Sichern(); OptionenSichern(); if (UIHuelle && GetWorld() && GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(UIHuelle.ToSharedRef()); UI.Reset(); UIHuelle.Reset(); Super::EndPlay(R);
}
void AKzSteuerung::SetupInputComponent()
{
	Super::SetupInputComponent(); TastenBinden();
}
const FKey* FKzOptionen::Standard() { static const FKey F[KZahl] = { EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::LeftShift, EKeys::SpaceBar, EKeys::E, EKeys::F, EKeys::B, EKeys::P, EKeys::R, EKeys::V, EKeys::X, EKeys::Tab, EKeys::Enter }; return F; }
void AKzSteuerung::TasteSetzen(FKey K) // belegte Tasten tauschen ihren Platz
{
	const int32 N = NeueTaste; if (N < 0) return; if (K == EKeys::Escape) { NeueTaste = -1; return; } if (!KzFreieTaste(K)) { Ton((int32)EKzTon::Nein); return; }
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
	An(EKeys::LeftMouseButton, &AKzSteuerung::Maus); Los(EKeys::LeftMouseButton); An(O.Tasten[O.KArbeit], &AKzSteuerung::Arbeit); Los(O.Tasten[O.KArbeit]); An(O.Tasten[O.KAusbau], &AKzSteuerung::Bauen); An(O.Tasten[O.KAnsicht], &AKzSteuerung::Ansicht); An(O.Tasten[O.KBau], &AKzSteuerung::BauTaste); An(O.Tasten[O.KTausch], &AKzSteuerung::Tausche); An(O.Tasten[O.KPlan], &AKzSteuerung::KaufPlan); An(EKeys::RightMouseButton, &AKzSteuerung::Rechts); An(O.Tasten[O.KWeiter], &AKzSteuerung::Weiter); An(O.Tasten[O.KHoch], &AKzSteuerung::Sprung); An(O.Tasten[O.KTafel], &AKzSteuerung::Tafel); An(EKeys::Escape, &AKzSteuerung::Taste); An(EKeys::K, &AKzSteuerung::SkillTreeTaste); An(EKeys::L, &AKzSteuerung::HelmSchalten); An(EKeys::J, &AKzSteuerung::LampeStellen); An(EKeys::H, &AKzSteuerung::FrachtTaste);
	An(EKeys::One, &AKzSteuerung::Wahl<0>); An(EKeys::Two, &AKzSteuerung::Wahl<1>); An(EKeys::Three, &AKzSteuerung::Wahl<2>); An(EKeys::Four, &AKzSteuerung::Wahl<3>); An(EKeys::Five, &AKzSteuerung::Wahl<4>); An(EKeys::Six, &AKzSteuerung::Wahl<5>); An(EKeys::Seven, &AKzSteuerung::Wahl<6>); An(EKeys::Eight, &AKzSteuerung::Wahl<7>); An(EKeys::Nine, &AKzSteuerung::Wahl<8>); An(EKeys::Zero, &AKzSteuerung::Wahl<9>); An(EKeys::MouseScrollUp, &AKzSteuerung::RadHoch); An(EKeys::MouseScrollDown, &AKzSteuerung::RadRunter);
}
FString AKzSteuerung::GeraetNeu(int32 I) const { return (I == Kz::GSchaufel || I == Kz::GHacke) ? FString(TEXT("Neues Werkzeug: ")) + Kz::GrabName[I - Kz::GSchaufel][FMath::Clamp(S.Ger[I], 0, Kz::GrabStufen)] : FString(TEXT("Neues Gerät: ")) + Kz::Geraet[I].N; }
void AKzSteuerung::NimmZeug(int32 I) { if (I < 0 || I >= Kz::ZeugZahl) return; if (!(S.Zeug & (1 << I))) { Ton((int32)EKzTon::Nein); return; } if (ZeugHand != I) { if(Hand>=0&&Hand<Graben) HandAbbruch(); ZeugHand = I; Ton((int32)EKzTon::Klick, .8f); if (Welt) Welt->SchlagT = .08f; } }
void AKzSteuerung::Rad(int32 D) { if (!Laeuft() || bKran) return; if (BauN >= 0) { BauAn((BauN + D + Kz::BauZahl) % Kz::BauZahl); return; } int32 I = ZeugHand; do I = (I + D + Kz::ZeugZahl) % Kz::ZeugZahl; while (!(S.Zeug & (1 << I))); NimmZeug(I); }
void AKzSteuerung::KaufZ(int32 I)
{
	if(I<0||I>=Kz::ZeugZahl)return; if (S.Zeug & (1 << I)) { NimmZeug(I); return; } KaufSkill(Kz::SKTool0+I); if(S.Zeug&(1<<I)) NimmZeug(I);
}
void AKzSteuerung::SkillTreeAn(bool b)
{
 if(b==bSkillTree)return; if(b){if(Schirm!=EKzSchirm::Spiel||Platz<0||Training.Aktiv()||!Frage.IsEmpty()||Faehrt()||bKran)return;bSkillTafelVor=bTafel;bTafel=true;bSkillTree=true;HandAus();BauAn(-1);}else{bSkillTree=false;bTafel=bSkillTafelVor;} Ton((int32)EKzTon::Klick); ++UIStand;
}
void AKzSteuerung::SkillTreeTaste(){SkillTreeAn(!bSkillTree);}
void AKzSteuerung::KaufSkill(int32 I)
{
 if(!S.SkillKaufbar(I)){Ton((int32)EKzTon::Nein);return;} if(Gast()){Senden(TuSkill,I);return;}
 if(S.SkillKaufen(I)){Ton((int32)EKzTon::Kauf);Melde(TEXT("Skill freigeschaltet"),Kz::Skills[I].Name,2.0f);StandT=0;Sichern();}
}
void AKzSteuerung::TrainingStart(int32 Station)
{
 if(!Laeuft()||Faehrt()||AutoT>=0||Nah!=Station||!(Station==Hantel||Station==Laufband)||(Gast()&&!bTrainIdentityReady))return; if(Gast())TrainingFinishLocal(); const int32 I=Station==Laufband?1:0; if(!Training.Start(I==1,S.Train[I])){Melde(TEXT("Training abgeschlossen"),TEXT("Maximale Trainingsstufe erreicht."),2);return;} HandAus();bTrainPadA=bTrainPadRT=false;Training.SetController(bPad);TrainStartZeit=FPlatformTime::Seconds();TrainArt=I;TrainXPAwarded=0;Training.SetProgress(S.Train[I],S.TrainXP[I],S.TrainXPGoal(I));if(Gast()){TrainActiveSession=++TrainSessionSerial;TrainFrameNext=TrainFrameSent=0;TrainFrames.Reset();ServerTrainingBegin(TrainActiveSession,I);}Ton((int32)EKzTon::Klick);
}
void AKzSteuerung::TrainingReward(int32 I,int32 XP)
{
 if(I<0||I>1||TrainArt!=I||XP<=0||S.Train[I]>=25)return; XP=FMath::Clamp(XP,1,100); if(Gast()){if(TrainActiveSession<=0)return;TrainPredicted.Add({TrainActiveSession,TrainFrameNext,I,XP});} const int32 N=S.TrainXPAdd(I,XP);StandT=0;Training.SetProgress(S.Train[I],S.TrainXP[I],S.TrainXPGoal(I)); if(N){Ton((int32)EKzTon::Karte);Melde(I?TEXT("Ausdauerlevel erhöht"):TEXT("Kraftlevel erhöht"),FString::Printf(TEXT("Level %d / 25"),S.Train[I]),3);if(!Gast())Sichern();}
}
void AKzSteuerung::KaufG(int32 I)
{
	if (!S.KaufeGeraet(I)) { Ton((int32)EKzTon::Nein); return; } Ton((int32)EKzTon::Kauf, .7f); if (Gast()) Senden(TuGeraet, I); else if (S.Ger[I] == 1 || I >= Kz::GSchaufel) { const FString T = GeraetNeu(I); if (Netz) Netz->AlleMelde(T, Kz::GeraetKurz[I], 5); else Melde(T, Kz::GeraetKurz[I]); }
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
		const bool bM=InMine(); if(bM&&bSeil){const FVector Ort=WindenBasis*100;Hoer->Dauer(EKzDauer::KranSeil,.45f,.72f+.007f*FMath::Min(SeilV,30.f),&Ort);}
		const float Tief = bM ? FMath::Clamp((float)Pos.Z / -12, 0.f, 1.f) : 0, Ho = FMath::Clamp((float)(Pos.Z - 8) / 90, 0.f, 1.f);
		if (bFahrt) { const float V = FMath::Abs(FahrV); const FVector P = Pos * 100; Hoer->Dauer(EKzDauer::Motor, .45f + .35f * FMath::Min(1.f, V / 12), .75f + V * .06f + .04f * FMath::Clamp(FahrV, -1.f, 1.f), &P); }
		if (Welt->FeierT >= 0 && !bM) { const FVector P = AKzWelt::FeierOrt() * 100; Hoer->Dauer(EKzDauer::Menge, S.bSchnitt ? 1.f : .6f, 1, &P); }
		if (!bM) // naechster laufender Ofen, naechstes Werk, naechstes Band
		{
			static FVector Ort[3]; static bool bAn[3]; static float Uhr = 0; if ((Uhr -= Dt) <= 0)
			{
				Uhr = .3f; float Be[3] = { 6e3f, 6e3f, 6e3f }; bAn[0] = bAn[1] = bAn[2] = false; auto Pr = [&](int32 A, const FVector& O_) { const float D = FVector::DistSquared(O_, Pos); if (D < Be[A]) { Be[A] = D; Ort[A] = O_ * 100; bAn[A] = true; } };
				for (const FKzMaschine& M : S.Masch) if (M.T != Kz::WMontage && M.Ist.M > 0 && M.L > 0 && M.Stau != 1) Pr(M.T == Kz::WOfen ? 0 : 1, FVector(Kz::ZellOrt(M.Y * Kz::BX + M.X), 2)); for (int32 C : S.Dampf) Pr(1, FVector(Kz::ZellOrt(C), 1)); if (Hand == 0) Pr(0, S.AktOrt(0));
				for (const FKzLinie& L : S.Linien) if (L.An > .2f) for (int32 I = 0; I < L.Zellen.Num(); I += 2) Pr(2, FVector(Kz::ZellOrt(L.Zellen[I].C), .5));
			}
			if (bAn[0]) Hoer->Dauer(EKzDauer::Ofen, .7f, 1, &Ort[0]); if (bAn[1]) Hoer->Dauer(EKzDauer::Werk, .5f, 1, &Ort[1]); if (bAn[2]) Hoer->Dauer(EKzDauer::Band, .35f, 1, &Ort[2]);
			if (bKran && LiftT < 0 && Laeuft()) {
				const auto& K=Welt->KH;
				// Use each mechanism's actual velocity separately. The trolley slides against its
				// end stops even when the control stays held, so suppress the commanded velocity there.
				const float VR=((K.R<=4.001f&&K.vR<0)||(K.R>=89.999f&&K.vR>0))?0.f:K.vR;
				const float Top=Welt->LiftOben()+2.f;
				const float R=FMath::Clamp(FMath::Abs(VR)/13.f,0.f,1.f), Z=FMath::Clamp(FMath::Abs(K.vZ)/(12.f+Top*.12f),0.f,1.f), G=FMath::Clamp(FMath::Abs(K.vG)/(20.f*FMath::Min(1.f,46.f/FMath::Max(20.f,K.R))),0.f,1.f);
				const bool bR=R>.018f,bZ=Z>.018f,bG=G>.018f;
				const float Mix=1.f/FMath::Sqrt(FMath::Max(1.f,float(bR)+float(bZ)+float(bG)));
				const FVector H=Welt->HakenP3(), Mast(0,0,Top), Katze(H.X,H.Y,Top-1.6f);
				// Wheels and rope generate sound on the boom; steel conduction brings some of
				// their sound towards the cabin while preserving the spatial source direction.
				const FVector Rail=FMath::Lerp(Mast,Katze,.58)*100, Rope=FMath::Lerp(Mast,Katze,.46)*100, Ring=(Mast+FVector(0,0,-1.7))*100;
				if(bR) Hoer->Dauer(EKzDauer::KranKatze,.90f*FMath::Sqrt(R)*Mix,.92f+.13f*R+(VR>0?.02f:-.025f),&Rail);
				if(bZ) Hoer->Dauer(EKzDauer::KranSeil,(K.vZ>0?.88f:.76f)*(K.bHaengt?1.08f:.94f)*FMath::Sqrt(Z)*Mix,.95f+.12f*Z+(K.vZ>0?-.035f:.035f),&Rope);
				if(bG) Hoer->Dauer(EKzDauer::KranDreh,.87f*FMath::Sqrt(G)*Mix,.87f+.15f*G+(K.vG>0?.02f:-.02f),&Ring);
			}
			if(LiftT>=0 || FahrtT>=0){ const float T=LiftT>=0?LiftT:FahrtT, V=FMath::Clamp(4.f*T*(1.f-T),0.f,1.f); const FVector P=Pos*100; Hoer->Dauer(EKzDauer::Aufzug,.09f+.45f*V,.88f+.12f*V,&P); }
		}
		if(S.FrachtRest>0 && S.FrachtDauer>0 && !S.FrachtBlockiert()){ const float T=FMath::Clamp(1.f-S.FrachtRest/S.FrachtDauer,0.f,1.f); const float V=FMath::Clamp(4.f*T*(1.f-T),0.f,1.f); const FVector M=S.FrachtOrt; const FVector P=FVector(M.X,M.Y,S.FrachtKorbZ())*100; Hoer->Dauer(EKzDauer::Fracht,.12f+.37f*V,.9f+.10f*V,&P); }
		Hoer->Dauer(EKzDauer::Wind, .06f + .7f * Ho, .9f + .25f * Ho); Hoer->Dauer(EKzDauer::Voegel, (bM ? .4f : .16f) * (1 - Tief) * (1 - Ho)); if (!bM && Welt->StadtStufe() == 0) Hoer->Dauer(EKzDauer::Stadt, .22f * (1 - .6f * Ho)); if (Tief > 0) Hoer->Dauer(EKzDauer::Schacht, .6f * Tief);
	}
	else Hoer->Dauer(EKzDauer::Voegel, .12f); Hoer->Tick(Dt, Eff, Mus * (Schirm == EKzSchirm::Spiel ? 1 : .85f));
}
void AKzSteuerung::Melde(const FString& T, const FString& K, float Dauer) { Meldung = T; MeldungKlein = K; MeldungT = Dauer; }

// ---------------------------------------------------------------- Bildschirme
void AKzSteuerung::Geh(EKzSchirm Z)
{
	if(Z!=EKzSchirm::Spiel){if(bSkillTree)SkillTreeAn(false);Training.Cancel();TrainArt=-1;} if (Z == EKzSchirm::Einstellungen) Herkunft = Schirm; if (Z == EKzSchirm::Pause && Schirm == EKzSchirm::Spiel) Sichern(); if (Z == EKzSchirm::Staende) PlaetzeLesen(); if (Z == EKzSchirm::Haupt) bHosten = false; if (Schirm == EKzSchirm::Mehr && Z != Schirm) { if (!Offen()) Ruf.Aus(); NetzInfo.Empty(); NetzFehler.Empty(); OptionenSichern(); } Schirm = Z; Hand = -1; ++UIStand; LetzteZeit = FPlatformTime::Seconds();
}
void AKzSteuerung::Zurueck()
{
	if(Training.Aktiv()){if(int32 XP=Training.TakeXP();XP>0)TrainingReward(Training.Laufband()?1:0,XP);Training.Cancel();TrainArt=-1;return;} if(bSkillTree){SkillTreeAn(false);return;} if (!Frage.IsEmpty()) { Antwort(false); return; }
	switch (Schirm) { case EKzSchirm::Tasten: { const EKzSchirm H = Herkunft; NeueTaste = -1; Geh(EKzSchirm::Einstellungen); Herkunft = H; break; } case EKzSchirm::Einstellungen: OptionenSichern(); Geh(Herkunft); break; case EKzSchirm::Staende: case EKzSchirm::Ueber: case EKzSchirm::Mehr: Geh(EKzSchirm::Haupt); break; case EKzSchirm::Spiel: if (bTafel) bTafel = false; else if (bKran) KranAn(false); else if (BauN >= 0) BauAn(-1); else Geh(EKzSchirm::Pause); break; case EKzSchirm::Pause: Geh(EKzSchirm::Spiel); break; default: Fragen(TEXT("Build the Eiffel beenden?"), TEXT("Beenden"), [this] { Beenden(); }); }
}
void AKzSteuerung::Taste() { Ton((int32)EKzTon::Klick); Zurueck(); }
void AKzSteuerung::Starte(int32 P)
{
	PlaetzeLesen(); const bool bAlt = Plaetze[P].bDa; S = bAlt ? Plaetze[P].S : FKzStand(); S.Netz(); S.bKranSelbst = false; Korb[0]=S.KorbSicherung[0];Korb[1]=S.KorbSicherung[1]; S.KorbSicherung[0]=S.KorbSicherung[1]=FKzZahl(); Platz = P; O.LetzterPlatz = P; OptionenSichern(); Floats.Reset(); MeldungT = 0; GoldT = 60; double T = 0; FKzZahl X;
	const double Weg = bAlt && S.Zeit > 0 ? (double)(FDateTime::UtcNow().ToUnixTimestamp() - S.Zeit) : 0; const bool bWeg = S.Abwesend(Weg, T, X);
	AnStart(); bHelmAn=false; Welt->bHelmAn=false; DingStand = Kz::DingeUnter(S.Rekord); Welt->Neu(S); ZeugHand = 0; Geh(EKzSchirm::Spiel); Sichern(); if (bHosten) { bHosten = false; Oeffnen(); } if (bWeg) Melde(TEXT("Willkommen zurück!"), FString::Printf(TEXT("In %s wurden %s Bauteile montiert."), *Kz::Zeit(T), *Kz::Fmt(X)), 8);
	if ((!bAlt || S.Spielzeit < 5) && !bTest && !bLauf && !bHostTest) TutFrage();
}
void AKzSteuerung::ZumHaupt() { if(Gast())TrainingFinishLocal(); Sichern(); if (Laeuftweiter()) { Platz = -1; Ruf.Aus(); UGameplayStatics::OpenLevel(this, TEXT("/Game/KZ/Start")); return; } Platz = -1; Welt->Neu(Demo); PlaetzeLesen(); Floats.Reset(); MeldungT = 0; Geh(EKzSchirm::Haupt); }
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
	if (bSteg) { if (StegNah() == 1) return false; Wo = Welt->StegOrt(0, -4.f) + FVector(0, 0, 1.9); T = TEXT("Krankabine"); return true; } if (Pos.Z > 30) return false; if(InMine()&&Pos.Z< -1.8&&(KorbVoll()||Korb[0]+Korb[1]>=S.KorbMax()*.93||S.Fuhre[1][0]+S.Fuhre[1][1]>=S.AutoMax()*.93))return false; if (InMine() || bFahrt) return MinePfeil(Wo,T); const FKzZahl Cap=S.Platz()*2+S.AutoMax();if ((S.Fuhre[0][0].M>0&&!(S.Lager[4]>=Cap))||(S.Fuhre[0][1].M>0&&!(S.Lager[5]>=Cap)))return MinePfeil(Wo,T);
	if (!S.KranAuto() && S.KranWartet() > 0) { Wo = AKzWelt::PultOrt() + FVector(0, 0, 3); T = TEXT("Kranaufzug"); return true; } int32 V = S.Vorschlag(); if (V > 4) return MinePfeil(Wo, T); if (V < 0) return false; if (V == 2 || V == 3) V = 1; Wo = S.AktOrt(V) + FVector(0, 0, V == 4 ? 5.2 : V ? 2.7 : 5); T = V == 4 ? TEXT("Montageplatz") : V ? TEXT("Werkbank") : TEXT("Feldschmiede"); return true;
}
FString AKzSteuerung::TutText() const
{
 auto Sch=[](int32 N,const TCHAR*T){return FString::Printf(TEXT("Tutorial %d von 15:  %s"),N,T);};
 if(AutoT>=0||LiftT>=0)return FString();
 const bool bLa=(S.Fuhre[0][0]+S.Fuhre[0][1]).M>0;
 if(bKran){float W,H;const bool bNah=Welt->KranNah(S,W,H);if(W<0)return Sch(13,TEXT("Kein Großteil fertig. Montier erst weiter."));if(!Welt->KH.bHaengt)return Sch(14,bPad?TEXT("Linker Stick: Haken ausrichten; A heben, LT senken; mit {E} anhängen."):TEXT("{A}/{D} schwenken, {W}/{S} Katze fahren; {LEER} heben, {UM} senken. Mit {E} anhängen."));return Sch(15,bNah?TEXT("Der Haken sitzt am Ziel: mit {E} absetzen."):TEXT("Teil anheben, zum leuchtenden Ziel fahren und genau absenken."));}
 if(bSteg)return Sch(13,TEXT("Lauf zur Krankabine und setz dich mit {E} ans Pult."));
 if(InMine()){
  const FKzZahl La=S.Fuhre[1][0]+S.Fuhre[1][1],Kv=Korb[0]+Korb[1];
  const bool bVoll=La>=S.AutoMax()*.93,bKorb=KorbVoll()||Kv>=S.KorbMax()*.93;
  if(bFahrt)return La>=S.AutoMax()*.5?Sch(6,TEXT("Fahr die Straße entlang zurück zur Baustelle.")):Sch(2,La.M>0?TEXT("Park am Garten oder fahr zurück, wenn du genug Rohstoffe hast."):TEXT("Park neben dem Garten; bei Stillstand mit {F} aussteigen."));
  if(Pos.Z< -1.8){if(bSeil)return Sch(5,TEXT("Warte, bis die Seilwinde dich sicher hochgezogen hat."));if(S.Ger[Kz::GFrachtLift]>0&&bKorb)return Sch(5,TEXT("Am freien Schacht H: Materialkorb rufen, erneut H zum Beladen. {F} bringt dich hoch."));if(bKorb||bVoll)return Sch(5,TEXT("Unter freiem Schacht {F}: Korb hochziehen; erneut {F} zum Aufstieg."));}
  if(bVoll)return Sch(6,TEXT("Steig mit {E} ins Auto und fahr zurück zur Baustelle."));
  if(bKorb||(Nah==AutoHeck&&Kv.M>0))return Sch(5,TEXT("Am Autoheck {E} halten, um deinen Korb einzuladen."));
  FVector Wo;FString Ziel;MinePfeil(Wo,Ziel);
  if(Nah==Hacken||Ziel==TEXT("Erz")||Ziel==TEXT("Kohle"))return Sch(4,TEXT("Ziel auf freiliegendes Erz oder Kohle und halte {E}. Dein Korb füllt sich."));
  return Sch(3,TEXT("Ziel auf Erde und halte {E}, bis Erz oder Kohle freiliegt."));
 }
 if(bLa){const FKzZahl Cap=S.Platz()*2+S.AutoMax();const bool Kann=(S.Fuhre[0][0].M>0&&!(S.Lager[4]>=Cap))||(S.Fuhre[0][1].M>0&&!(S.Lager[5]>=Cap));if(!bFahrt&&!Kann)return Sch(8,TEXT("Rohstofflager voll. Verarbeite zuerst Vorräte in Feldschmiede oder Hochofen."));}
 if(bLa)return Sch(7,bFahrt?TEXT("Park auf der Baustelle und steig bei Stillstand mit {F} aus."):TEXT("Am Heck {E} halten: Erz und Kohle landen im Rohstofflager."));
 if(!S.KranAuto()&&S.KranWartet()>0)return Sch(13,TEXT("Ein Großteil ist bereit. Mit {E} am Kranaufzug hochfahren."));
 const int32 V=S.Vorschlag();
 if(bFahrt||V>4||V<0)return Sch(1,bFahrt?TEXT("Fahr mit {WASD} auf die Straße zur Mine."):TEXT("Du brauchst Erz und Kohle: mit {E} ins Auto steigen."));
 if(V==0)return Sch(8,TEXT("Halte {E} an der Feldschmiede: Erz und Kohle werden Eisen im Lager."));
 if(V>=1&&V<=3){if(BankWare()!=V)return Sch(8+V,TEXT("Mit {R} das passende Werkstück oder Automatik wählen; dann {E} halten."));return V==1?Sch(9,TEXT("An der Werkbank {E} halten: Eisen wird zu Nieten.")):V==2?Sch(10,TEXT("An der Werkbank {E} halten: Eisen wird zu Platten.")):Sch(11,TEXT("An der Werkbank {E} halten: Eisen wird zu Trägern."));}
 return Sch(12,TEXT("Am Montageplatz {E} halten: je Bauteil 70 Nieten, 2 Platten, 1 Träger."));
}

// ---------------------------------------------------------------- Kaufen
int32 AKzSteuerung::KaufZahl(int32 I) const { return S.Menge > 0 ? S.Menge : FMath::Max(1, S.MaxKauf(I)); }
void AKzSteuerung::KaufW(int32 I)
{
	if (I != Kz::WMontage && !S.Zahl(I)) { for (int32 N = 0; N < Kz::BauZahl; ++N) if (Kz::BauArt[N].B == I) { if (!S.Frei(I) || !(S.Geld >= S.PreisNeu(I))) { Ton((int32)EKzTon::Nein); return; } bTafel = false; BauAn(N); } return; }
	const int32 Alt = S.L[I], K = KaufZahl(I); if (!S.Kaufe(I, K)) { Ton((int32)EKzTon::Nein); return; } if (Gast()) Senden(TuWerk, I, K); Ton((int32)EKzTon::Kauf, .85f + .09f * I);
	if (Alt / 25 != S.L[I] / 25) Melde(TEXT("Neue Technik: ") + Kz::WerkName(I, S.L[I]), TEXT("Mehr als doppelte Leistung")); else if (Alt / 10 != S.L[I] / 10) Melde(FString::Printf(TEXT("%s, Stufe %d"), *Kz::WerkName(I, S.L[I]), S.L[I]), TEXT("Meilenstein: mehr als doppelte Leistung")); else if (!Alt) Melde(Kz::Werk[I].N + FString(TEXT(" läuft von allein")), Kz::Werk[I].T);
}
void AKzSteuerung::KaufV(int32 V) { if(V>=0&&V<Kz::VerbZahl)KaufSkill(Kz::SKVerbHand+V); }
void AKzSteuerung::KaufB(int32 I) { const bool b = S.KaufeBaum(I); if (b && Gast()) Senden(TuBaum, I); Ton((int32)(b ? EKzTon::Karte : EKzTon::Nein)); }
void AKzSteuerung::Karte(int32 J) { if (!S.Wahl.IsValidIndex(J)) return; const FKzWahl W = S.Wahl[J]; Ton((int32)EKzTon::Karte); if (Gast()) { Senden(TuKarte, J, W.K); S.Wahl.Reset(); return; } S.NimmKarte(J); if (Netz) Netz->AlleMelde(Kz::KartenName[W.K], O.Name + TEXT(": ") + Kz::KartenText(W.K, W.A), 4); else Melde(Kz::KartenName[W.K], Kz::KartenText(W.K, W.A)); }
void AKzSteuerung::Ausstellung()
{
	const double F = S.MedGewinn(); if (F <= 0) return; if (Gast()) { Melde(TEXT("Das entscheidet der Gastgeber"), TEXT("Nur er kann die Weltausstellung eröffnen.")); return; } Fragen(FString::Printf(TEXT("Weltausstellung eröffnen?\n\nDu fängst wieder beim ersten Eiffelturm an und bekommst %s Medaillen. Medaillen, dauerhafte Verbesserungen, Album und Rekord bleiben."), *Kz::De(F, 0)), TEXT("Eröffnen"), [this, F] {
		if (!S.Ausstellung()) return; AnStart(); Welt->Neu(S); Welt->Blitz(); if (Netz) Netz->AlleFeiern(true); Ton((int32)EKzTon::Knall); Melde(TEXT("Die Weltausstellung ist eröffnet!"), Kz::De(F, 0) + TEXT(" Medaillen für dauerhafte Verbesserungen"), 6); Sichern(); });
}
FString AKzSteuerung::Hinweis() const
{
    if(Schirm==EKzSchirm::Spiel&&S.Tut==1&&!S.Ausstellungen&&!S.Turm&&BauN<0){const FString T=TutText();if(!T.IsEmpty())return T;}
    if(Schirm==EKzSchirm::Spiel&&InMine()&&!bSeil&&!bFahrt&&AutoT<0&&S.Ger[Kz::GFrachtLift]>0&&Pos.Z>=-1.8&&S.FrachtNahOben(Pos))
    {
        if(S.FrachtRest>0)return S.FrachtBlockiert()?TEXT("Materialaufzug: Schacht versperrt"):TEXT("Materialaufzug unterwegs");
        if(S.FrachtPhase==FKzStand::FrachtUnten)return TEXT("[{H}] Leeren Materialkorb zurückrufen");
        if((S.Fracht[0]+S.Fracht[1]).M>0)return TEXT("Ladung im Korb: Auto in die Ladezone fahren");
    }
	if (Schirm == EKzSchirm::Spiel && InMine() && AutoT < 0 && Pos.Z < -1.8) { const FString M = FString::Printf(TEXT("%d m tief    "), FMath::RoundToInt32(-Pos.Z)); if (bSeil) return M + TEXT("Die Seilwinde zieht dich hoch"); if(S.Ger[Kz::GFrachtLift]>0){if(S.FrachtRest>0)return M+TEXT("[{F}] Seilwinde   [{H}] Materialaufzug unterwegs");if(S.FrachtPhase==FKzStand::FrachtUnten)return M+TEXT("[{F}] Seilwinde   [{H}] Korb am Schacht beladen");return M+TEXT("[{F}] Seilwinde   [{H}] leeren Materialkorb rufen");} return M + ((Korb[0].M > 0 || Korb[1].M > 0) && S.AutoMax() - (S.Fuhre[1][0] + S.Fuhre[1][1]) >= FKzZahl(1e-6) ? TEXT("[{F}]  Korb ins Auto ziehen") : TEXT("[{F}]  mit der Seilwinde nach oben")); }
	if (Schirm == EKzSchirm::Spiel && S.Steht()) { const int32 Se = FMath::Max(0, FMath::CeilToInt32(HaltT)); if (Pos.Z > 40) return FString(TEXT("Der Turm ist fertig! {ENTER}-Taste: den nächsten beginnen, zehnmal so groß.")); return S.bSchnitt ? FString::Printf(TEXT("Der Turm ist eröffnet! Der nächste beginnt in %d s oder mit der {ENTER}-Taste."), Se) : FString::Printf(TEXT("Eröffnungsfeier! Lauf zum Turm und schneide das rote Band durch, noch %d s."), Se); }
	if (Schirm != EKzSchirm::Spiel || S.Ausstellungen || S.Turm || BauN >= 0) return FString(); if (S.Tut == 1) return TutText(); if (Welt->GoldDa() && S.GoldGes < 2) return TEXT("Eine goldene Niete! Lauf hin und schnapp sie dir.");
	if (S.Tut != 2 || bKran || bSteg || bFahrt || LiftT >= 0 || InMine() || AutoT >= 0) return FString(); // nach dem Tutorial noch kurze Tipps zu den Maschinen, ohne Tutorial nichts
	int32 M = S.Masch.Num() - 1, Ba = 0; for (uint8 Q : S.Band) Ba += Q > 0; if (!M) return S.Geld >= S.PreisNeu(Kz::WNiete) ? TEXT("Genug Francs für die Nietenpresse: {B} öffnen, mit {R} drehen, platzieren.") : TEXT("Jedes Bauteil bringt Francs. Spar auf deine erste Maschine, die Nietenpresse.");
	if (!Ba && !S.Frei(Kz::BaBand)) return TEXT("Mit {E} Maschine füllen oder fertige Ware abholen; {F} verbessert sie."); if (!Ba) return TEXT("Mit {B} Förderband wählen, zuerst Ausgang, dann passenden Eingang anklicken.");
	if (!S.Zahl(Kz::WErz) && S.Frei(Kz::WKohle)) return TEXT("Jetzt kannst du Lieferungen bestellen. Stell sie auf die Rampen am Eingang, dann kommen Erz und Kohle von allein."); if (S.Abschnitt < 5 && EtageDa(0) && Pos.Z < 5) return TEXT("Die erste Etage steht. Der gelbe Aufzug am rechten Turmbein bringt dich hinauf."); return FString();
}

// ---------------------------------------------------------------- Handarbeit
bool AKzSteuerung::HandZielPasst() const { return Hand==Nah && (Hand<0||Hand>1||(S.HatHandWerk(NahHandWerk)&&HandWerkZiel==NahHandWerk)) && (Hand!=Maschine || (S.Masch.IsValidIndex(NahM)&&HandMaschinenZelle==S.Masch[NahM].Y*Kz::BX+S.Masch[NahM].X)); }
void AKzSteuerung::HandAn(int32 I) { if (Schirm != EKzSchirm::Spiel || !Frage.IsEmpty()) return; if(I==Maschine&&!S.Masch.IsValidIndex(NahM))return; if(I>=0&&I<=1&&!S.HatHandWerk(NahHandWerk)&&!bTest&&!bLauf)return; if(Hand>=0&&(Hand!=I||(I<=1&&HandWerkZiel!=NahHandWerk)))HandAbbruch(); Hand = I; HandWerkZiel=I>=0&&I<=1?NahHandWerk:-1; HandMaschinenZelle=I==Maschine?S.Masch[NahM].Y*Kz::BX+S.Masch[NahM].X:-1; if (!bErstG) { bErstG = true; GriffT = FMath::Max(GriffT, .3f / (float)S.HandTempo()); } bAusNach = false; } // erst ausholen, dann treffen; schnelles Tippen spart keine Zeit
void AKzSteuerung::HandAus() { if (bErstG && Hand >= 0 && GriffT < .45f && Laeuft() && !bFahrt && AutoT < 0) { bAusNach = true; return; } HandAbbruch(); }
void AKzSteuerung::Griff(bool bErst)
{
	if (Hand >= Graben) { MineGriff(bErst); return; } if(!bTest&&!bLauf&&!HandZielPasst()){HandAbbruch();return;} if (Hand == Maschine) { // Ware von Hand tragen: Fertiges mitnehmen, Zutaten einfuellen
		if (!S.Masch.IsValidIndex(NahM)||(!bTest&&!bLauf&&!HandZielPasst()))return; const int32 C = S.Masch[NahM].Y * Kz::BX + S.Masch[NahM].X; const bool b = S.Fuell(NahM); if (b && Gast()) Senden(TuFuell, C); if (b) { Welt->SchlagT = 0; Welt->MaschPuls(NahM); Laut(EKzLaut::Laden, .8f); } else if (bErst) Ton((int32)EKzTon::Nein); return;
	}
	const int32 I = Hand == 1 ? BankWare() : Hand; if (I < 0 || I > 6) return; const FKzZahl W = S.Handgriff(I, ZeugHand); if (Gast()) Senden(TuGriff, I<4&&S.HatHandWerk(HandWerkZiel)?7+HandWerkZiel*4+I:I, ZeugHand); else if (Netz) Netz->AlleGriff(MeineId(), I); Welt->SchlagT = 0; if (bPad && O.bWackeln) PlayDynamicForceFeedback(.22f, .06f, true, true, false, false); int32 Gx = 0, Gy = 0; GetViewportSize(Gx, Gy); const float X = Gx * .5f, Y = Gy * .43f; const bool bMaus = true; FKzFloat F; F.Ort = FVector2D(X + FMath::FRandRange(-40.f, 40.f), Y - 30 + FMath::FRandRange(-12.f, 12.f));
	if (W.M <= 0 || W.E < -5) { if (bErst) Ton((int32)EKzTon::Nein); if (bErst && bMaus) { F.Text = I==Kz::WMontage&&!S.KranAuto()&&S.KranWartet()>=3?TEXT("Montageplatz voll - Kran einsetzen"): S.Stau[I] == 2 ? TEXT("Vorrat ist voll") : I == 0 ? TEXT("Erz und Kohle fehlen") : I < 4 ? TEXT("Kein Eisen da") : TEXT("Es fehlen Teile"); F.Art = 2; Floats.Add(F); } return; }
	Welt->Griff(I,HandWerkZiel); Laut(I > 4 ? EKzLaut::Schaufel : EKzLaut::Hammer, .8f, I > 4 ? 1 : .82f + .1f * I); F.Text = TEXT("+") + Kz::WareText(I, W) + TEXT(" ") + (I == 4 ? (W >= FKzZahl(1.5) ? TEXT("Bauteile") : TEXT("Bauteil")) : Kz::Werk[I].Ware); F.Art = S.HandRausch > 0; if (Floats.Num() > 20) Floats.RemoveAt(0); if (bMaus) Floats.Add(F);
}
void AKzSteuerung::Spielen(double Dt)
{
	if (Dt > 60 && Gast()) Dt = 0; if (Dt > 60) { double T; FKzZahl X; if (S.Abwesend(Dt, T, X)) Melde(TEXT("Willkommen zurück!"), FString::Printf(TEXT("In %s wurden %s Bauteile montiert."), *Kz::Zeit(T), *Kz::Fmt(X)), 8); Dt = 0; }
	int32 E = 0; const int32 Ab = S.Abschnitt, Tu = S.Turm; const bool bVor = S.Steht(); if (!bVor) HaltT = Tu == 0 ? 120 : 45; else if ((HaltT -= (float)Dt) <= 0 && Pos.Z < 40 && !Gast() && !bLauf && !bTest) S.Schneide(.5);
	S.bHalt = bFestTest || !bLauf && !bTest && (HaltT > 0 || Pos.Z > 40 || (Netz && Netz->Leute.ContainsByPredicate([](const FKzMit& M) { return M.Ort.Z > 40; }))); // der fertige Turm bleibt stehen, solange man oben ist oder ihn noch anschaut
	for (double R = Dt; R > 1e-9; R -= .25) E |= S.Tick(FMath::Min(R, .25));
	for(int32 I=0;I<FKzStand::HandStaffMax;++I)if(S.HandStaffPulse[I]!=HandStaffHeard[I]){HandStaffHeard[I]=S.HandStaffPulse[I];const int32 Job=S.HandStaffJob[I];if(S.HandStaffPulse[I]&&Job>=0&&Job<=3&&!InMine()&&Schirm==EKzSchirm::Spiel)LautBei(Job==0?EKzLaut::Schaufel:EKzLaut::Hammer,S.HandWerkOrt(S.HandStaffPlace[I])+FVector(0,0,1),Job==0?.27f:.43f,Job==0?.92f:1.f);}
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
	if(Training.Aktiv()){const int32 I=Training.Laufband()?1:0;Training.SetProgress(S.Train[I],S.TrainXP[I],S.TrainXPGoal(I));Training.SetController(bPad);const int32 AlteTreffer=Training.Treffer();TrainingFrame(FMath::Min(Dt,.20f),IsInputKeyDown(EKeys::W)||IsInputKeyDown(O.Tasten[O.KVor])||(Training.Laufband()&&bTrainPadA),IsInputKeyDown(EKeys::S),IsInputKeyDown(EKeys::LeftMouseButton)||IsInputKeyDown(EKeys::SpaceBar)||(!Training.Laufband()&&(bTrainPadA||bTrainPadRT)),IsInputKeyDown(EKeys::Escape),Schirm==EKzSchirm::Spiel&&Frage.IsEmpty()&&!bTafel&&Platz>=0&&bVorn);if(const int32 Hit=Training.TrefferTon(AlteTreffer);Hit>0)Ton((int32)(Hit==2?EKzTon::TrainPerfekt:EKzTon::TrainGut));if(const int32 XP=Training.TakeXP();XP>0)TrainingReward(I,XP);if(!Training.Aktiv())TrainArt=-1;}
    if(Gast()){if(Training.Aktiv())TrainingSendFrames();else TrainingFinishLocal();}
	const bool bWeiter = (Schirm == EKzSchirm::Spiel && Frage.IsEmpty()) || (Laeuftweiter() && Platz >= 0 && (!Gast() || bVerbunden)); if (Schirm == EKzSchirm::Mehr) { Ruf.Hoere(); if (!NetzFehler.IsEmpty()) NetzInfo.Empty(); }
	if (bWeiter)
	{
		if (bLauf) { Echt = Dt; } Spielen(Echt); }
	Zeiger(); if (Platz >= 0) Laufen(Laeuft() ? FMath::Min(Dt, .1f) : 0); if (Platz >= 0 && S.Tut == 1 && S.Gesetzt > 0 && !Gast()) TutEnde(); Welt->bLauf = Platz >= 0; if (Platz >= 0) Abgleich(Dt); else Welt->Figuren.Reset(); if (Schirm != EKzSchirm::Spiel) Hand = -1;
	Welt->TrainingArt=Training.Running()?(Training.Laufband()?1:0):-1; Welt->TrainingLiftPose=Training.LiftPose(); Welt->TrainingBeltPosition=Training.BeltPosition(); Welt->TrainingBeltSpeed=Training.BeltSpeed(); if (Platz >= 0) Welt->Zeige(S, bWeiter ? Dt : 0); else { Demo.Teile = Demo.Teile + FKzZahl(Dt * 25); if (Demo.Anteil() > .97) Demo.Teile = FKzZahl(Kz::TurmTeile * .3); for (uint8& St : Demo.Stau) St = 0; for (FKzLinie& Q : Demo.Linien) { Q.An = 1; Q.Lauf += Dt; } for (FKzMaschine& M : Demo.Masch) M.Ist = Demo.RateM(M); Welt->Zeige(Demo, Dt); }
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
			const int32 V = FMath::Max(0, S.Vorschlag()), St = V == 2 || V == 3 ? 1 : V; static FVector Alt; static float Fest = 0; const FVector2D Z(S.AktOrt(St)); const FVector2D D = Z - FVector2D(Pos.X, Pos.Y); Geh2 = Nah == St ? FVector::ZeroVector : FVector(D.GetSafeNormal(), 0); BankW = V > 0 && V < 4 ? V : 0;
			if (Nah != St && FVector::Dist2D(Alt, Pos) < .5f) { if ((Fest += Dt) > 2) { Pos = FVector(Z + FVector2D(St > 4 ? -2.8 : 0, St == 0 ? 3 : St == 1 ? -3 : 0), .1); Fest = 0; } } else { Fest = 0; Alt = Pos; } if (Nah == St) { if (Hand != St) HandAn(St); } else if (Hand >= 0) HandAus(); }
			if (FMath::FRand() < Dt * .3f) { S.NachPlan(); FKzZahl P; if (S.PlanNaechstes(P) == -1) for (int32 I = 0; I < 8 && S.Kaufe(S.Engpass(), 1); ++I) {} for (int32 I = 0; I < Kz::GeraetZahl; ++I) if (I != Kz::GLack && S.Geld * .3 >= S.GerPreis(I)) S.KaufeGeraet(I); for (int32 I = 0; I < Kz::VerbZahl; ++I) if (S.Geld * .3 >= S.VerbPreis(I)) S.KaufeVerb(I); } if (Welt->GoldDa() && !InMine() && AutoT < 0 && FMath::FRand() < Dt * .2f) Pos = Welt->GoldOrt() / 100 - FVector(0, 0, 1.5f);
		}
		if (TestT > 60 * TestN) { UE_LOG(LogTemp, Display, TEXT("KZLAUF min %d Turm %d Abschnitt %d Hoehe %s Francs %s Werke %d %d %d %d %d Bohrer %d %d Maschinen %d Montage %s/s Ort %s"), TestN, S.Turm, S.Abschnitt, *Kz::Laenge(S.Rekord), *Kz::Fmt(S.Geld), S.L[0], S.L[1], S.L[2], S.L[3], S.L[4], S.L[5], S.L[6], S.Masch.Num(), *Kz::Fmt(S.Fluss(), true), *Pos.ToCompactString()); ++TestN; }
		if (TestN > 30) { Sichern(); PlaetzeLesen(); UE_LOG(LogTemp, Display, TEXT("KZLAUF FERTIG Spielstand %s"), Plaetze[0].bDa && Plaetze[0].S.Packen() == S.Packen() ? TEXT("gleich") : TEXT("UNGLEICH")); FPlatformMisc::RequestExit(false); bLauf = false; } return;
	}
	auto Stand = [this](int32 Tu, double An, int32 St, bool bKarte = false, int32 Reiter = 0) { Platz = 2; S = FKzStand(); S.Turm = Tu; S.Teile = S.Soll() * An; while (S.Abschnitt < 9 && An >= FKzTurm::Get().Grenze[S.Abschnitt]) ++S.Abschnitt; if (St) { const int32 Q[7] = { St, St + 2, St + 4, St + 1, St + 3, St, St }; S.MusterAus(Q); } else S.Netz(); for (int32 I = 0; I < 6; ++I) S.Lager[I] = FKzZahl(St ? 25 + I : 0); S.Geld = FKzZahl(4.27, 2 + St * .061 + (St ? 1 : 0)); S.Up[Kz::VPatent] = St / 12; for (int32 I = 0; I < Kz::GeraetZahl; ++I) S.Ger[I] = St >= 14 ? FMath::Max(St >= 24 ? 1 : I < 4 ? 1 : 0, St / 30) : 0; if (St) { const FKzZahl Te = S.Teile, Ge = S.Geld; for (int32 I = 0; I < 240; ++I) { S.Fliess(.25); S.Teile = Te; } S.Geld = Ge; } S.Gesetzt = S.KranFertig(); S.Pruefe(); S.Schwung = .6; if (bKran) KranAn(false); AutoT = -1; BauAn(-1); DingStand = Kz::DingeUnter(S.Rekord); if (bKarte) { S.Offen = 1; S.Mischen(); } Welt->Neu(S); ZeugHand = 0; AnStart(); bTafel = Reiter > 0; Schirm = EKzSchirm::Spiel; UI->Reiter = Reiter; ++UIStand; MeldungT = 0; };
    if(FParse::Param(FCommandLine::Get(),TEXT("KzBasketHudQA"))) {
        static FString Report;static bool OK=true;static int32 Target=0;
        auto Check=[&](const TCHAR* Name,bool b){OK&=b;Report+=FString::Printf(TEXT("KZ1181 %s %s\n"),Name,b?TEXT("PASS"):TEXT("FAIL"));};
        auto Finish=[&](){Report+=OK?TEXT("KZ1181 FINAL PASS\n"):TEXT("KZ1181 FINAL FAIL\n");const bool Saved=FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("BasketHudQA.txt")));Platz=-1;FPlatformMisc::RequestExitWithStatus(false,OK&&Saved?0:1);};
        auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Bilder")/(FString(Name)+TEXT(".png")),true,false);};
        auto Hit=[&](){Nah=-1;MineNah();Check(TEXT("actual aim selects exposed deposit"),Nah==Hacken&&GrabK==Target);Hand=Hacken;MineGriff(true);Hand=-1;};
        if(TestT<.25f)return;
        if(TestN==0){FString QA=FPaths::ConvertRelativePathToFull(Ordner());FPaths::NormalizeDirectoryName(QA);if(!QA.Contains(TEXT("/LumenQA/"))||!QA.EndsWith(TEXT("/Pruefung"))||FPaths::FileExists(QA/TEXT("Turm3.txt"))||FPaths::FileExists(QA/TEXT("Turm3.txt.alt"))||FPaths::FileExists(QA/TEXT("Turm3.txt.neu"))){Check(TEXT("isolated empty QA slot"),false);Finish();return;}O.Skala=1.4;}
        if(TestN==0||TestN==6){Stand(0,0,0);S.Tut=0;S.Offen=0;S.Wahl.Reset();S.GartenNeu(4);S.Knollen.Reset();FKzKnolle K;K.X=3;K.Y=0;K.Z=.35;K.Z0=.35;K.Gr=.5;K.N=K.N0=90;K.W=TestN==0?0:1;S.Knollen.Add(K);++S.GNr;Welt->Neu(S);Target=0;Pos=AKzWelt::MineO()+FVector(5,0,.03);Blick=(AKzWelt::MineO()+FVector(K.X,K.Y,K.Z)-Pos-FVector(0,0,1.12)).Rotation();VZ=0;Korb[0]=Korb[1]=FKzZahl();Floats.Reset();}
        else if(TestN==1||TestN==7){Hit();Check(TEXT("non-full mining amount"),!KorbVoll()&&Floats.Num()>0&&Floats.Last().Text.StartsWith(TEXT("+"))&&Floats.Last().Text.EndsWith(TestN==1?TEXT(" Erz"):TEXT(" Kohle")));Shot(TestN==1?TEXT("1181_ore_amount"):TEXT("1181_coal_amount"));}
        else if(TestN==2||TestN==8){Korb[0]=Korb[1]=FKzZahl();Korb[TestN==2?0:1]=S.KorbMax()-FKzZahl(.0001);Hit();Check(TEXT("actual final hit fills basket and replaces amount"),KorbVoll()&&KorbVollHinweis()&&Floats.Num()>0&&Floats.Last().Art==3&&Floats.Last().Text==TEXT("Korb ist voll")&&MineText(false)==TEXT("Korb ist voll"));Shot(TestN==2?TEXT("1181_ore_full"):TEXT("1181_coal_full"));}
        else if(TestN==3||TestN==9){Floats.Reset();Check(TEXT("full warning persists without transient"),KorbVollHinweis());Shot(TestN==3?TEXT("1181_ore_persistent"):TEXT("1181_coal_persistent"));}
        else if(TestN==4||TestN==10){const int32 N=S.Knollen[0].N;Hit();Check(TEXT("full basket does not consume resource"),S.Knollen[0].N==N&&KorbVoll()&&Floats.Last().Art==3);S.Lade(Korb);Check(TEXT("real unload removes warning"),!KorbVoll()&&!KorbVollHinweis());Floats.Reset();}
        else if(TestN==5||TestN==11){Hit();Check(TEXT("quantity returns after unloading"),!KorbVoll()&&Floats.Num()>0&&Floats.Last().Text.StartsWith(TEXT("+")));Shot(TestN==5?TEXT("1181_ore_after_unload"):TEXT("1181_coal_after_unload"));}
        else if(TestN==12){Stand(0,0,0);S.Tut=1;S.Offen=0;S.Wahl.Reset();Pos=AKzWelt::AutoOrt(false,2)+FVector(1,1,.05);Blick=(AKzWelt::AutoOrt(false,2)-Pos).Rotation();Check(TEXT("tutorial vehicle no longer Ente"),TutText().Contains(TEXT("Auto"))&&!TutText().Contains(TEXT("Ente")));}
        else if(TestN==13){Shot(TEXT("1181_tutorial_start"));}
        else if(TestN==14){Pos=AKzWelt::AutoOrt(true,2)+FVector(1,1,.05);Blick=(AKzWelt::AutoOrt(true,2)-Pos).Rotation();S.Fuhre[1][0]=S.AutoMax();Check(TEXT("tutorial return trip has explicit instruction"),TutText().Contains(TEXT("6 von"))&&TutText().Contains(TEXT("Auto"))&&!TutText().Contains(TEXT("Ente")));}
        else if(TestN==15){Shot(TEXT("1181_tutorial_return"));}
        else if(TestN==16){Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(1)+FVector(1,0,.1);Nah=Laufband;TrainingStart(Laufband);Training.Tick(.01f,false,false,false,false);Training.Tick(.02f,true,false,false,false);Training.QASetPose(-1,.50f,5.2f);}
        else if(TestN==17){Shot(TEXT("1181_treadmill"));}
        else if(TestN==18){Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(0)+FVector(1,0,.1);Nah=Hantel;TrainingStart(Hantel);Training.QASetPose(.5f);}
        else if(TestN==19){Shot(TEXT("1181_bench"));}
        else if(TestN==20){Training.Cancel();TrainArt=-1;Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;const auto& Grenzen=AKzWelt::ModulGrenzen();S.Gesetzt=Grenzen[1];S.Teile=S.TeileBei((double)S.Gesetzt/Grenzen.Last());Welt->Neu(S);Pos=FVector(65,70,.1);Blick=(FVector(49,62,1.5)-Pos-FVector(0,0,1.12)).Rotation();bAussen=false;}
        else if(TestN==21){Shot(TEXT("1181_sockel_nordost"));}
        else if(TestN==22){Pos=FVector(62,67,.1);Blick=(FVector(49,62,1.5)-Pos-FVector(0,0,1.12)).Rotation();}
        else if(TestN==23){Shot(TEXT("1181_sockel_nordost_nah"));}
        else if(TestN==24){Stand(0,0,0);S.Tut=0;S.Offen=0;S.Wahl.Reset();S.GartenNeu(4);S.Knollen.Reset();const int32 C=S.MineColumn(.25,.25),W=FKzStand::MineWidthCells;for(int32 J=-3;J<=3;++J)for(int32 I=-3;I<=3;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});for(int32 I:{C,C+1,C+W})S.MineAir.Add(I,{FIntPoint(0,2),FIntPoint(4,8)});++S.GNr;Welt->Neu(S);Pos=AKzWelt::MineO()+FVector(1.6,1.6,-2.9);Blick=(AKzWelt::MineO()+FVector(.25,.25,-1.5)-Pos-FVector(0,0,1.12)).Rotation();VZ=0;bAussen=false;}
        else if(TestN==25){Shot(TEXT("1181_voxel_remnant"));}
        else {Finish();return;}
        ++TestN;TestT=0;bWarten=true;return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("KzManagementQA"))) {
        // Opt-in QA only, cannot touch ordinary save slots.
        static FString Report,OldPlot,NewPlot;
        static bool OK=true; static double Cash=0;
        auto Check=[&](const TCHAR* Name,bool b){OK&=b;const FString L=FString::Printf(TEXT("KZMANAGE %s %s\n"),Name,b?TEXT("PASS"):TEXT("FAIL"));Report+=L;UE_LOG(LogTemp,Display,TEXT("%s"),*L);};
        auto Key=[](FKey K){FSlateApplication& A=FSlateApplication::Get();const FKeyEvent E(K,FModifierKeysState(),A.GetUserIndexForKeyboard(),false,0,0);A.ProcessKeyDownEvent(E);A.ProcessKeyUpEvent(E);};
        auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Bilder")/(FString(Name)+TEXT(".png")),true,false);};
        auto Finish=[&](){Report+=OK?TEXT("KZMANAGE FINAL PASS\n"):TEXT("KZMANAGE FINAL FAIL\n");const bool Saved=FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("ManagementQA.txt")));Platz=-1;FPlatformMisc::RequestExitWithStatus(false,OK&&Saved?0:1);};
        auto WorkerPos=[&](int32 Station){return S.AktOrt(Station)+FRotator(0,S.WerkDreh[Station]*90,0).RotateVector(Station==0?FVector(.48,-1.745,.02):FVector(1.084,-.897,.02));};
        auto ViewWorker=[&](int32 St,bool Reverse){const FRotator R(0,S.WerkDreh[St]*90,0);Pos=WorkerPos(St)+R.RotateVector(FVector(Reverse?3.5:-3.8,-3,.08));Blick=(WorkerPos(St)+FVector(0,0,1.05)-Pos-FVector(0,0,1.12)).Rotation();};
        if(TestT<((TestN==26||TestN==28||TestN==30||TestN==32)?.035f:.85f))return;
        switch(TestN){
        case 0:{
            FString QA=FPaths::ConvertRelativePathToFull(Ordner());FPaths::NormalizeDirectoryName(QA);
            if((!QA.Contains(TEXT("/LumenQA/"))&&!QA.Contains(TEXT("/QA118-20261229/")))||!QA.EndsWith(TEXT("/Pruefung"))||FPaths::FileExists(QA/TEXT("Turm3.txt"))||FPaths::FileExists(QA/TEXT("Turm3.txt.alt"))||FPaths::FileExists(QA/TEXT("Turm3.txt.neu"))){Check(TEXT("isolated empty QA slot"),false);Finish();return;}
            Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Geld=FKzZahl(100000);GoldT=100;O.Skala=1.4;S.GartenNeu(4);{const int32 C=S.MineColumn(0,0),W=FKzStand::MineWidthCells;for(int32 J=-3;J<=3;++J)for(int32 I=-3;I<=3;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});}++S.GNr;for(FKzKnolle& K:S.Knollen)K.N=0;
            OldPlot=S.MinePlotCapture();Cash=S.Geld.Num();SkillTreeAn(true);break;}
        case 1:Check(TEXT("skill overlay opens with construction selected"),bSkillTree&&!UI->SkillIsMine());Key(EKeys::Tab);break;
        case 2:Check(TEXT("keyboard Tab selects mine"),bSkillTree&&UI->SkillIsMine());Key(EKeys::M);break;
        case 3:Check(TEXT("first plot exhausted"),S.MinePlotRest(1)<=.00001f);Shot(TEXT("118_land_exhausted"));break;
        case 4:Key(EKeys::Right);break;
        case 5:Shot(TEXT("118_land_buy_focus"));break;
        case 6:Cash=(S.Geld-S.MinePlotPrice()).Num();Key(EKeys::Enter);break;
        case 7:Check(TEXT("keyboard purchase exact price and old archive"),S.MinePlotActive==2&&S.MinePlotCount==2&&S.MinePlotArchive[0]==OldPlot&&FMath::IsNearlyEqual(S.Geld.Num(),Cash,1e-5));Check(TEXT("new plot has fresh deposits"),S.MinePlotRest(2)>.1);S.MineAir.Add(S.MineColumn(1,1),{FIntPoint(2,6)});NewPlot=S.MinePlotCapture();Shot(TEXT("118_land_purchased"));break;
        case 8:Key(EKeys::Gamepad_DPad_Left);break;
        case 9:Key(EKeys::Gamepad_FaceButton_Bottom);break;
        case 10:Check(TEXT("controller reselect old terrain free exact"),S.MinePlotActive==1&&S.MinePlotCapture()==OldPlot&&S.MinePlotArchive[1]==NewPlot&&FMath::IsNearlyEqual(S.Geld.Num(),Cash,1e-5));Shot(TEXT("118_land_reselected"));break;
        case 11:Key(EKeys::Gamepad_RightThumbstick);break;
        case 12:Key(EKeys::Gamepad_LeftShoulder);break;
        case 13:Check(TEXT("controller shoulder switches construction"),bSkillTree&&!UI->SkillIsMine());Key(EKeys::Gamepad_RightThumbstick);break;
        case 14:Shot(TEXT("118_staff_initial"));Cash=(S.Geld-S.HandStaffPrice()).Num();Key(EKeys::Gamepad_FaceButton_Bottom);break;
        case 15:Check(TEXT("controller A hires one worker at exact price"),S.HandStaffCount==1&&S.HandStaffJob[0]==-1&&FMath::IsNearlyEqual(S.Geld.Num(),Cash,1e-5));Key(EKeys::Enter);break;
        case 16:Check(TEXT("keyboard Enter assigns forge"),S.HandStaffJob[0]==0);Key(EKeys::Gamepad_DPad_Down);break;
        case 17:Cash=(S.Geld-S.HandStaffPrice()).Num();Key(EKeys::Gamepad_FaceButton_Bottom);break;
        case 18:Check(TEXT("controller hires second worker"),S.HandStaffCount==2&&S.HandStaffJob[1]==-1&&FMath::IsNearlyEqual(S.Geld.Num(),Cash,1e-5));Key(EKeys::Gamepad_FaceButton_Bottom);break;
        case 19:Check(TEXT("controller assigns second worker to occupied forge"),S.HandStaffJob[1]==0&&S.HandStaffPlace[1]==0);Key(EKeys::Gamepad_FaceButton_Bottom);Check(TEXT("controller cycles to workbench"),S.HandStaffJob[0]==0&&S.HandStaffJob[1]==1);S.Lager[0]=S.Lager[1]=S.Lager[4]=S.Lager[5]=FKzZahl();S.HandStaffTick(2.6f);Check(TEXT("both workers blocked by missing input"),S.HandStaffStatus[0]==2&&S.HandStaffStatus[1]==2);Shot(TEXT("118_staff_no_input"));break;
        case 20:S.Lager[4]=S.Lager[5]=S.Lager[0]=S.Platz()*.5;{const double A=S.Lager[4].Num(),B=S.Lager[0].Num();const uint32 P=S.HandStaffPulse[0],Q=S.HandStaffPulse[1];S.HandStaffTick(2.6f);Check(TEXT("both staff perform real recipe transactions"),S.HandStaffStatus[0]==1&&S.HandStaffStatus[1]==1&&S.Lager[4].Num()<A&&S.Lager[1].M>0&&S.HandStaffPulse[0]>P&&S.HandStaffPulse[1]>Q);(void)B;}Shot(TEXT("118_staff_working"));break;
        case 21:Key(EKeys::Gamepad_DPad_Up);break;
        case 22:for(int32 Q=0;Q<4;++Q)Key(EKeys::Gamepad_FaceButton_Bottom);break;
        case 23:Check(TEXT("second job remains bench; first cycles to idle"),S.HandStaffJob[0]==-1&&S.HandStaffJob[1]==1);Key(EKeys::Gamepad_FaceButton_Bottom);break;
        case 24:Check(TEXT("controller reassigns forge"),S.HandStaffJob[0]==0);Key(EKeys::Gamepad_FaceButton_Right);break;
        case 25:{Check(TEXT("controller closes overlay"),!bSkillTree);const int32 A=10*Kz::BX+16,B=29*Kz::BX+16;const bool a=S.Schieb(S.WerkZelle[0],A,3),b=S.Schieb(S.WerkZelle[1],B,1);Check(TEXT("both hand stations moved and rotated for scene"),a&&b&&S.WerkZelle[0]==A&&S.WerkZelle[1]==B&&S.WerkDreh[0]==3&&S.WerkDreh[1]==1);Welt->WerkStationen(S);ViewWorker(0,false);S.HandStaffTick(2.5f);break;}
        case 26:{const FVector A=WorkerPos(0),B=WorkerPos(1);auto HasLegs=[&](const FVector& Center){TArray<UInstancedStaticMeshComponent*> Pieces;Welt->GetComponents<UInstancedStaticMeshComponent>(Pieces);int32 Hits=0;for(auto* Piece:Pieces){if(!Piece||!Piece->IsVisible()||!Piece->GetStaticMesh()||Piece->GetStaticMesh()->GetName()!=TEXT("SM_F_ArtBein2"))continue;for(int32 Q=0;Q<Piece->GetInstanceCount();++Q){FTransform Tr; if(Piece->GetInstanceTransform(Q,Tr,false)&&FVector::Dist2D(Tr.GetLocation(),Center*100)<18.f)++Hits;}}return Hits>=2;};const bool C=HasLegs(A),D=HasLegs(B);Check(TEXT("rendered worker positions follow both actual relocated rotated stations"),C&&D);Check(TEXT("real staff production active at rendered strike"),S.HandStaffSwing[0]>.3f&&S.HandStaffSwing[1]>.3f); auto TipAt=[&](int32 Station,const TCHAR* Mesh,const FVector& Tip,const FVector& Target){const FVector Goal=(S.AktOrt(Station)+FRotator(0,S.WerkDreh[Station]*90,0).RotateVector(Target))*100; TArray<UInstancedStaticMeshComponent*> Pieces;Welt->GetComponents<UInstancedStaticMeshComponent>(Pieces);double Best=1e9;for(auto* Piece:Pieces){if(!Piece||!Piece->IsVisible()||!Piece->GetStaticMesh()||Piece->GetStaticMesh()->GetName()!=Mesh)continue;for(int32 Q=0;Q<Piece->GetInstanceCount();++Q){FTransform Tr;if(Piece->GetInstanceTransform(Q,Tr,false))Best=FMath::Min(Best,FVector::Dist(Goal,Tr.TransformPosition(Tip)));}}Report+=FString::Printf(TEXT("KZMANAGE station %d tool contact offset %.2f cm\n"),Station,Best);return Best<20.;};Check(TEXT("real coal bed and anvil tool-tip contact"),TipAt(0,TEXT("SM_PH_Spade0"),FVector(0,0,95.3),FVector(.25,-.28,1.05))&&TipAt(1,TEXT("SM_PH_CrossPein"),FVector(6.88,.43,31.19),FVector(.86,-.08,1.28)));Shot(TEXT("118_staff_forge_rotated"));break;}
        case 27:ViewWorker(0,true);S.HandStaffTick(2.5f);break;
        case 28:Shot(TEXT("118_staff_forge_reverse"));break;
        case 29:ViewWorker(1,false);S.HandStaffTick(2.5f);break;
        case 30:Shot(TEXT("118_staff_bench_rotated"));break;
        case 31:ViewWorker(1,true);S.HandStaffTick(2.5f);break;
        case 32:Shot(TEXT("118_staff_bench_reverse"));break;
        case 33:Pos=AKzWelt::MineO()+FVector(3.0,2.4,.05);VZ=0;Blick=(AKzWelt::MineO()+FVector(0,0,-1)-Pos-FVector(0,0,1.12)).Rotation();break;
        case 34:Check(TEXT("actual revisited old terrain and exhausted resources retained"),InMine()&&S.MinePlotActive==1&&S.MinePlotCapture()==OldPlot);Shot(TEXT("118_plot1_revisited_scene"));break;
        case 35:Pos=FVector(128,0,.1);VZ=0;SkillTreeAn(true);break;
        case 36:Key(EKeys::Tab);break;
        case 37:Key(EKeys::M);break;
        case 38:Key(EKeys::Right);break;
        case 39:Key(EKeys::Enter);break;
        case 40:Check(TEXT("UI can return to second parcel"),S.MinePlotActive==2&&S.MinePlotCapture()==NewPlot);Key(EKeys::Escape);break;
        case 41:Pos=AKzWelt::MineO()+FVector(3.0,2.4,.05);VZ=0;Blick=(AKzWelt::MineO()+FVector(0,0,-1)-Pos-FVector(0,0,1.12)).Rotation();break;
        case 42:Shot(TEXT("118_plot2_scene"));break;
        default:Finish();return;
        }
        ++TestN;TestT=0;bWarten=true;return;
    }
	if(FParse::Param(FCommandLine::Get(),TEXT("KzModulCollisionTest"))) {
        Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.bKranFrei=false;S.Ger[Kz::GKran]=0;S.Gesetzt=0;const auto& Grenzen=AKzWelt::ModulGrenzen();S.Teile=S.TeileBei((double)Grenzen[2]/Grenzen.Last());Welt->Neu(S);Welt->bLauf=true;bAussen=false;
        bool Gut=true;FString Bericht;auto Pruef=[&](const TCHAR* Name,bool b){Bericht+=FString::Printf(TEXT("KZMODULE %s %s\n"),Name,b?TEXT("PASS"):TEXT("FAIL"));Gut&=b;};
        Pos=FVector(38,0,.1);Laufen(0);Abgleich(0);Welt->Zeige(S,1.f/60);
        Pruef(TEXT("actual assembled geometry generated collider parts"),Welt->ModulKontakte.Num()>0);
        FVector Kontakt=FVector::ZeroVector;bool bKontakt=false;const FVector Slot=AKzWelt::SlotOrt(0);
        for(const auto& Teil:Welt->ModulKontakte){const FVector Q(Teil.Mitte.X,Teil.Mitte.Y,.1);if(FVector::Dist2D(Q,Slot)<9&&Welt->ModulBlockiert(Q,.4,1.35)){Kontakt=Q;bKontakt=true;break;}}
        Pruef(TEXT("ground part blocks player capsule"),bKontakt);
        if(bKontakt){
            const FVector Start=Kontakt+FVector(-15,0,0);FVector2D Ziel(Kontakt);Welt->ModulSchieb(Ziel,Start,.4f,1.35f);
            Pruef(TEXT("swept walking cannot tunnel through rendered module"),!Welt->ModulBlockiert(FVector(Ziel,.1),.4,1.35)&&FVector2D::DistSquared(Ziel,FVector2D(Kontakt))>.01);
            FVector2D Flucht(Kontakt);Welt->ModulSchieb(Flucht,Kontakt,.4f,1.35f);Pruef(TEXT("new part overlap recovers to clear point"),!Welt->ModulBlockiert(FVector(Flucht,.1),.4,1.35));
            FVector2D AutoZiel(Kontakt);Welt->ModulSchieb(AutoZiel,Start,1.08f,2.1f);Pruef(TEXT("vehicle footprint cannot tunnel through ground part"),!Welt->ModulBlockiert(FVector(AutoZiel,.1),1.08,2.1));
            auto& H=Welt->KH;H.G=FMath::RadiansToDegrees(FMath::Atan2(Slot.Y,Slot.X));H.R=Slot.Size2D();H.Z=3;bool bP=false;for(int32 I=0;I<40&&!H.bHaengt;++I,H.Z+=1)Welt->KranGreif(S,bP);H.Z=FMath::Max(35.f,H.M.Hoch*H.Sk+12);Welt->Zeige(S,1.f/60);Pruef(TEXT("actual picked up module clears ground obstruction"),H.bHaengt&&!Welt->ModulBlockiert(Kontakt,.4,1.35));
        }
        Pos=FVector(128,0,.1);Blick=FRotator(-35,32,0);bAussen=false;Laufen(0);Abgleich(0);Welt->Zeige(S,1.f/60);
        Pruef(TEXT("first person own shadow six body instances and hidden shadow"),Welt->EigenSchattenInstanzen()==6&&Welt->EigenSchattenKonfigOK());
        Pos+=FVector(3,3,0);Blick.Yaw+=100;Laufen(0);Abgleich(0);Welt->Zeige(S,1.f/60);Pruef(TEXT("first person shadow remains while moving and turning"),Welt->EigenSchattenInstanzen()==6);
        bFahrt=true;Laufen(0);Abgleich(0);Welt->Zeige(S,1.f/60);Pruef(TEXT("no floating pedestrian shadow while in vehicle"),Welt->EigenSchattenInstanzen()==0);bFahrt=false;
        const FVector Tisch=S.AktOrt(1),DachA=Tisch+FVector(-4.2,0,3.8),DachB=Tisch+FVector(0,0,3.8);const FVector DachCam=Welt->KameraSweep(S,DachA,DachB,.24f,false,false);
        Pruef(TEXT("camera stops before relocated workshop roof"),!Welt->KameraHindernis(S,DachCam,.24f,false,false)&&FVector::Dist(DachCam,DachB)>.1);
        const FVector Van=AKzWelt::WagenO[0]+FVector(0,0,1.0);Pruef(TEXT("walking camera protects parked van body"),Welt->KameraHindernis(S,Van,.24f,false,true));
        S.GartenNeu(4);const FVector Mo=AKzWelt::MineO();Pruef(TEXT("camera cannot enter unexcavated mine ceiling"),Welt->KameraHindernis(S,Mo+FVector(-7.5,-4.5,-1),.24f,true,false));
        Bericht+=Gut?TEXT("KZMODULE FINAL PASS\n"):TEXT("KZMODULE FINAL FAIL\n");FFileHelper::SaveStringToFile(Bericht,*(FPaths::ProjectSavedDir()/TEXT("ModuleCollisionQA.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);UE_LOG(LogTemp,Display,TEXT("%s"),*Bericht);Platz=-1;FPlatformMisc::RequestExitWithStatus(false,Gut?0:1);return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("KzRawStockTest"))) {
		// Isolated controller QA: real driving, rear unload, production consumption, then empty stock.
		Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Masch.Reset();S.Netz();S.Lager[0]=S.Lager[4]=S.Lager[5]=FKzZahl();bAussen=false;Welt->bLauf=true;
		bool Gut=true;FString Bericht;auto Pruef=[&](const TCHAR* Name,bool b){const FString Zeile=FString::Printf(TEXT("KZROHLAGER %s %s"),Name,b?TEXT("PASS"):TEXT("FAIL"));UE_LOG(LogTemp,Display,TEXT("%s"),*Zeile);Bericht+=Zeile+TEXT("\n");Gut&=b;};
        // Prompt uses exact manual production capacity and crane backlog state, not just missing ingredients.
        Nah=0;S.Lager[0]=S.Platz()*1.5;S.Lager[4]=FKzZahl(1);S.Lager[5]=FKzZahl();
        Pruef(TEXT("forge 150 percent of base storage, missing coal correctly identified"),!S.Geht(Kz::WOfen)&&Einladung()==TEXT("Es fehlt Erz oder Kohle"));
        S.Lager[0]=S.Platz()*2;Pruef(TEXT("forge actual full storage correctly identified"),!S.Geht(Kz::WOfen)&&Einladung()==TEXT("Vorrat ist voll"));
        Nah=Kz::WMontage;S.Lager[1]=S.Lager[2]=S.Lager[3]=FKzZahl(1);const auto& Grenzen=AKzWelt::ModulGrenzen();S.Teile=S.TeileBei((double)Grenzen[2]/Grenzen.Last());S.Gesetzt=0;S.bKranFrei=false;S.Ger[Kz::GKran]=0;
        Pruef(TEXT("all ingredients present, blocked crane backlog correctly identified"),S.KranWartet()>=3&&!S.Geht(Kz::WMontage)&&Einladung()==TEXT("Montageplatz voll - Kran einsetzen"));
        Hand=Kz::WMontage;Floats.Reset();Griff(true);Pruef(TEXT("failed manual assembly shows same crane message"),Floats.Num()>0&&Floats.Last().Text==TEXT("Montageplatz voll - Kran einsetzen"));
        Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Masch.Reset();S.Netz();S.Lager[0]=S.Lager[4]=S.Lager[5]=FKzZahl();bAussen=false;Welt->bLauf=true;Nah=-1;Hand=-1;Floats.Reset();
		Welt->RohLagerAktualisieren(S);
		Pruef(TEXT("both truly empty piles hidden"),Welt->RohLagerSicht(0)==0&&Welt->RohLagerSicht(1)==0&&Welt->RohLagerHaufen.Num()==2&&!Welt->RohLagerHaufen[0]->IsVisible()&&!Welt->RohLagerHaufen[1]->IsVisible());
		// The loading bay is outside the buildable grid and clear width for the actual van.
		AKzWelt::WagenO[0]=FVector(124.7,-12.5,.1);AKzWelt::WagenG[0]=0;Pos=AKzWelt::WagenO[0];Einsteigen();FahrIn=FVector2D(.45,0);
		for(int32 I=0;I<300&&Pos.X<132.f;++I)FahrLauf(1.f/60);
		Pruef(TEXT("drive into material receiving lane"),Pos.X>131.9&&Pos.X<136&&FMath::Abs(Pos.Y+12.5)<.2&&bFahrt);
		FahrIn=FVector2D::ZeroVector;FahrV=0;Aussteigen(false);
		S.Fuhre[0][0]=S.AutoMax()*.50;S.Fuhre[0][1]=S.AutoMax()*.50;
		const FKzZahl ErzVor=S.Fuhre[0][0],KohleVor=S.Fuhre[0][1];Pos=AKzWelt::AutoOrt(false,1)+FVector(-.25,0,.1);Nah=-1;MineNah();
		Pruef(TEXT("real rear unload interaction reachable"),Nah==AutoHeck);
		for(int32 I=0;I<12&&(S.Fuhre[0][0]+S.Fuhre[0][1]).M>0;++I){Hand=AutoHeck;MineGriff(true);}Hand=-1;
		Welt->RohLagerAktualisieren(S);
		const float ErzSk=Welt->RohLagerSicht(0),KohleSk=Welt->RohLagerSicht(1);const FKzZahl ErzM=S.Lager[4],KohleM=S.Lager[5];
		Pruef(TEXT("unloaded cargo conserved and two piles grown"),(S.Fuhre[0][0]+S.Fuhre[0][1]).M==0&&FMath::IsNearlyEqual(ErzM.Num(),ErzVor.Num(),1e-6)&&FMath::IsNearlyEqual(KohleM.Num(),KohleVor.Num(),1e-6)&&ErzSk>0&&KohleSk>0&&Welt->RohLagerHaufen[0]->IsVisible()&&Welt->RohLagerHaufen[1]->IsVisible());
		Pruef(TEXT("quantity boards show exact game-format stocks"),Welt->RohLagerBeschriftung[0].Contains(Kz::WareText(5,ErzM))&&Welt->RohLagerBeschriftung[1].Contains(Kz::WareText(6,KohleM)));
		for(int32 I=0;I<50&&S.Lager[4].M>0&&S.Lager[5].M>0;++I)S.Handgriff(Kz::WOfen,0);
		Welt->RohLagerAktualisieren(S);
		Pruef(TEXT("actual forge consumption reduces both pile volumes"),S.Lager[0].M>0&&ErzM>=S.Lager[4]&&KohleM>=S.Lager[5]&&Welt->RohLagerSicht(0)<ErzSk&&Welt->RohLagerSicht(1)<KohleSk);
		// Consuming the remaining ore through real production clears its pile (coal may remain).
		for(int32 I=0;I<500&&S.Lager[4].M>0&&S.Lager[5].M>0;++I)S.Handgriff(Kz::WOfen,0);
		Welt->RohLagerAktualisieren(S);
		Pruef(TEXT("depleted material no longer visible"),S.Lager[4].M==0&&Welt->RohLagerSicht(0)==0&&!Welt->RohLagerHaufen[0]->IsVisible());
		// Old saves still unload at their original valid site positions: no new hard restriction.
		AKzWelt::WagenO[0]=FVector(125.2,0,.1);AKzWelt::WagenG[0]=0;Pos=AKzWelt::AutoOrt(false,1)+FVector(-.25,0,.1);Nah=-1;MineNah();S.Fuhre[0][0]=S.AutoMax()*.1;Hand=AutoHeck;MineGriff(true);Hand=-1;
		Pruef(TEXT("old valid unloading locations still work"),S.Fuhre[0][0].M==0&&S.Lager[4].M>0);
		Bericht+=Gut?TEXT("KZROHLAGER FINAL PASS\n"):TEXT("KZROHLAGER FINAL FAIL\n");FFileHelper::SaveStringToFile(Bericht,*(FPaths::ProjectSavedDir()/TEXT("RawStockQA.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);UE_LOG(LogTemp,Display,TEXT("%s"),*Bericht);Platz=-1;FPlatformMisc::RequestExitWithStatus(false,Gut?0:1);return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("KzVehicleCraneTest"))) {
		// Isolated real controller QA, only reachable with -KzBilder.
		bool bAll=true; FString QAProtokoll; auto Check=[&](const TCHAR* Name,bool bGood){const FString Zeile=FString::Printf(TEXT("KZVEHICLE %s %s"),Name,bGood?TEXT("PASS"):TEXT("FAIL"));UE_LOG(LogTemp,Display,TEXT("%s"),*Zeile);QAProtokoll+=Zeile+TEXT("\n");bAll&=bGood;};
		Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Masch.Reset();S.Dampf.Reset();bAussen=false;Welt->bLauf=true;
		// Test low-speed full steering in both directions and intermediate inputs, over 600 movement ticks.
		for(const float Turn:{-1.f,-.5f,0.f,.5f,1.f}){
			Pos=FVector(152,36,.1);AKzWelt::WagenO[0]=Pos;AKzWelt::WagenG[0]=0;Einsteigen();FahrV=1.5f;FahrIn=FVector2D(.35f,Turn);
			for(int32 I=0;I<120;++I)FahrLauf(1.f/60);
			const float G=AKzWelt::WagenG[0]; const bool bTurn=FMath::Abs(Turn)<.001f?FMath::Abs(G)<.1f:G*Turn>1.f;
			Check(TEXT("road steering + finite driving"),bTurn&&!Pos.ContainsNaN()&&FMath::Abs(FahrV)<15);
			Welt->Fuesse=Pos*100;Welt->bImAuto=true;Welt->Zeige(S,1.f/60);
			bool bRad=Welt->WagenK.IsValidIndex(0)&&Welt->WagenK[0]->GetInstanceCount()>=(AKzWelt::bZuk?1:4);
			for(int32 I=0;I<4&&bRad;++I){FTransform R;const int32 Slot=AKzWelt::bZuk?(I==0?0:I==1?6:I==2?5:7):0; bRad&=Welt->WagenK.IsValidIndex(Slot)&&Welt->WagenK[Slot]->GetInstanceTransform(AKzWelt::bZuk?0:I,R);bRad&=FMath::Abs(R.GetRotation().RotateVector(FVector(0,1,0)).Z)<.0001&&R.GetScale3D().GetMin()>0;}
			Check(TEXT("four wheel axes horizontal and positive scale"),bRad);
            if(AKzWelt::bZuk){bool Pivot=bRad;const FTransform Car(FRotator(0,G,0),AKzWelt::WagenO[0]);for(int32 I=0;I<4&&Pivot;++I){FTransform R;const int32 Slot=I==0?0:I==1?6:I==2?5:7;Pivot&=Welt->WagenK[Slot]->GetInstanceTransform(0,R);const FVector L=Car.InverseTransformPosition(R.GetLocation()/100);Pivot&=FMath::Abs(L.X-(I%2?-1.22:1.24))<.002&&FMath::Abs(FMath::Abs(L.Y)-.60753)<.002&&FMath::Abs(L.Z-.30882)<.002;}Check(TEXT("Zuk real wheel centers preserved"),Pivot);}

			bool bCam=true;for(float Pitch:{-80.f,-40.f,-10.f,12.f,75.f})for(float Yaw:{-180.f,-90.f,0.f,90.f,180.f}){Blick=FRotator(Pitch,Yaw,0);bHaube=false;const FVector C=FahrKamera();bCam&=!C.ContainsNaN()&&C.Z>AKzWelt::WagenO[0].Z+.25&&FVector::Dist(C,AKzWelt::WagenO[0])<10;}
			bHaube=true;bCam&=!FahrKamera().ContainsNaN();bHaube=false;Check(TEXT("25 chase camera angles + hood transition"),bCam);
			FahrV=0;Aussteigen(false);Check(TEXT("safe parked exit"),!bFahrt&&!Pos.ContainsNaN());
		}
        // Real door-side clearance: car body fits between machines but a person cannot exit into them.
        S.Masch.Reset();FKzMaschine Hind;Hind.T=Kz::WOfen;Hind.L=1;Hind.X=16;Hind.Y=19;S.Masch.Add(Hind);
        AKzWelt::WagenO[0]=FVector(100,0,.1);AKzWelt::WagenG[0]=0;Pos=AKzWelt::WagenO[0];Einsteigen();Aussteigen(false);
        Check(TEXT("blocked left door chooses clear right door"),!bFahrt&&Pos.Y>1.2);
        Hind.Y=23;S.Masch.Add(Hind);Pos=AKzWelt::WagenO[0];Einsteigen();const FVector DoorStay=Pos;FahrV=.5f;Aussteigen(false);
        Check(TEXT("both doors blocked: stays in car without moving"),bFahrt&&Pos.Equals(DoorStay,.001)&&FMath::IsNearlyEqual(FahrV,.5f));Aussteigen(true);S.Masch.Reset();
		// Real automatic door logic at both side latches, rear and closed positions.
		AKzWelt::WagenO[0]=FVector(152,36,.1);AKzWelt::WagenG[0]=0;Welt->bImAuto=false;
		auto DoorPose=[&](FVector Delta){Pos=AKzWelt::WagenO[0]+Delta;Welt->Fuesse=Pos*100;for(int32 I=0;I<15;++I)Welt->Zeige(S,.1f);};
		DoorPose(FVector(.3,2.1,0));Check(TEXT("right front door opens independently"),Welt->TuerVornA[0]>56&&Welt->TuerVornA[1]<2&&Welt->TuerA<2);
		DoorPose(FVector(.3,-2.1,0));Check(TEXT("left front door opens independently"),Welt->TuerVornA[1]>56&&Welt->TuerVornA[0]<2);
		if(AKzWelt::bZuk)DoorPose(FVector(-3.9,0,0));DoorPose(FVector(-2.8,0,0));Check(TEXT("rear access opens, side doors shut"),Welt->TuerA>94&&Welt->TuerVornA[0]<2&&Welt->TuerVornA[1]<2);
		DoorPose(FVector(9,0,0));Check(TEXT("all doors close away from vehicle"),Welt->TuerA<2&&Welt->TuerVornA[0]<2&&Welt->TuerVornA[1]<2); DoorPose(FVector(AKzWelt::bZuk?.72:.3,1.3,0));Check(TEXT("door sweep limited near standing player"),Welt->TuerVornA[0]>5&&Welt->TuerVornA[0]<46);
		// Trailer route through mine road, low-speed left and right articulation, then backward.
		Stand(0,0,0);S.Ger[Kz::GHaenger]=1;S.Offen=0;S.Wahl.Reset();Pos=AKzWelt::MineO()+FVector(18,-35,.1);AKzWelt::WagenO[1]=Pos;AKzWelt::WagenG[1]=90;AKzWelt::HaengLauf(true);Einsteigen();FahrV=0;
		bool bTrail=true;for(const FVector2D In:{FVector2D(.65,.35),FVector2D(.65,-.35),FVector2D(-.6,.25)}){FahrIn=In;for(int32 I=0;I<90;++I){FahrLauf(1.f/60);AKzWelt::HaengLauf(false);const float A=FMath::Abs(FMath::FindDeltaAngleDegrees(AKzWelt::WagenG[1],AKzWelt::HaengG[1]));bTrail&=A<=72.1f&&!Pos.ContainsNaN()&&!AKzWelt::HaengO[1].ContainsNaN();}}
		Check(TEXT("mine road trailer articulation + reverse"),bTrail);FahrV=0;Aussteigen(false);
		// Deliberately reverse the loaded trailer toward a machine while the van itself still has metres of clearance.
		Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Masch.Reset();S.Dampf.Reset();S.Ger[Kz::GHaenger]=1;
		FKzMaschine TrailBlock;TrailBlock.T=Kz::WOfen;TrailBlock.L=1;TrailBlock.X=17;TrailBlock.Y=39;S.Masch.Add(TrailBlock);
		Pos=FVector(110,36,.1);AKzWelt::WagenO[0]=Pos;AKzWelt::WagenG[0]=0;AKzWelt::bHaenger=true;AKzWelt::HaengLauf(true);Einsteigen();FahrV=-1.5f;FahrIn=FVector2D(-.65,0);
		for(int32 I=0;I<120;++I){FahrLauf(1.f/60);AKzWelt::HaengLauf(false);}
		const double TrailerStop=AKzWelt::WagenO[0].X;
		Check(TEXT("trailer rear stops at machine without van contact"),TrailerStop>=(AKzWelt::bZuk?109.50:109.16)&&TrailerStop<109.9&&AKzWelt::HaengO[0].X-.98>=104.53);
		FahrV=0;FahrIn=FVector2D(.65,0);for(int32 I=0;I<45;++I){FahrLauf(1.f/60);AKzWelt::HaengLauf(false);}
		Check(TEXT("trailer can pull forward after rear contact"),AKzWelt::WagenO[0].X>TrailerStop+.3);Aussteigen(true);S.Masch.Reset();
		// Crane exact end stops, camera rotation, hook pickup/place and safe lift endpoints.
		Stand(0,.3,0);S.Gesetzt=0;S.Offen=0;S.Wahl.Reset();Welt->Neu(S);Welt->Zeige(S,.05f);KranTurm=S.Turm;KranAn(true);
		for(int32 I=0;I<1500;++I)Welt->KranSteuer(1,1,1,1.f/60);
		Check(TEXT("crane outward and upper end stops"),FMath::IsNearlyEqual(Welt->KH.R,90.f,.02f)&&FMath::IsNearlyEqual(Welt->KH.Z,Welt->LiftOben()-1.29f,.05f));
		for(int32 I=0;I<1500;++I)Welt->KranSteuer(-1,-1,-1,1.f/60);
		Check(TEXT("crane inward and lower end stops"),FMath::IsNearlyEqual(Welt->KH.R,4.f,.02f)&&FMath::IsNearlyEqual(Welt->KH.Z,1.6f,.02f));
		bool bKamera=true;for(float A:{-180.f,-90.f,0.f,90.f,180.f})for(float R:{4.f,24.f,52.f,90.f}){Welt->KH.G=A;Welt->KH.R=R;for(float Pitch:{-80.f,-25.f,12.f,65.f}){FRotator V(Pitch,A+90,0);const FVector C=Welt->KranKamera(false,V),D=Welt->KranKamera(true,V);bKamera&=!C.ContainsNaN()&&!D.ContainsNaN()&&D.Z>=1.5f;}}
		Check(TEXT("80 crane cab + hook camera poses finite"),bKamera);
		// Pick up actual assembled module and steer with it, then drop on exact install point.
		const FVector Slot=AKzWelt::SlotOrt(S.Gesetzt);auto& KranHaken=Welt->KH;
		KranHaken.G=FMath::RadiansToDegrees(FMath::Atan2(Slot.Y,Slot.X));KranHaken.R=Slot.Size2D();KranHaken.Z=3;KranHaken.Pend=FVector2D::ZeroVector;KranHaken.PV=FVector2D::ZeroVector;KranHaken.HV=FVector2D::ZeroVector;KranHaken.vG=KranHaken.vR=KranHaken.vZ=0;
		bool bPerfekt=false;const int32 Greif=Welt->KranGreif(S,bPerfekt);Check(TEXT("actual module pickup"),Greif==-1&&KranHaken.bHaengt);
		for(int32 I=0;I<120;++I)Welt->KranSteuer(.8f,.3f,.65f,1.f/60);
		Check(TEXT("loaded hook pendulum and cable remain finite"),KranHaken.bHaengt&&KranHaken.Pend.Size()<=4.001&&KranHaken.Z>=KranHaken.M.Hoch*KranHaken.Sk+2.35f&&!Welt->LastP().ContainsNaN());
		const FVector Ziel=KranHaken.M.Pv*AKzWelt::W/100;KranHaken.G=FMath::RadiansToDegrees(FMath::Atan2(Ziel.Y,Ziel.X));KranHaken.R=Ziel.Size2D();KranHaken.Z=Ziel.Z+KranHaken.M.Hoch*KranHaken.Sk+2.2f;KranHaken.Pend=FVector2D::ZeroVector;
		const int32 Absetz=Welt->KranGreif(S,bPerfekt);Check(TEXT("actual module placement near target"),Absetz>0&&!KranHaken.bHaengt&&bPerfekt&&S.Setze(Absetz,true));
		KranAn(false);LiftAn(false);for(int32 I=0;I<800&&LiftT>=0;++I)LiftLauf(1.f/60);Check(TEXT("lift reaches ground"),LiftT<0&&Pos.Z<1);
		// Actual timed save path in isolated test slot; no intended audio cue in Sichern.
		Stand(0,0,0);S.Offen=0;S.Wahl.Reset();GoldT=100;Hand=-1;SichernUhr=O.Sichern-.01f;S.Zeit=0;
		int32 TonVor=0;if(Hoer)for(int32 I:Hoer->Gespielt)TonVor+=I;
		const double Beginn=FPlatformTime::Seconds();Spielen(.02);const double Millis=(FPlatformTime::Seconds()-Beginn)*1000;
		int32 TonNach=0;if(Hoer)for(int32 I:Hoer->Gespielt)TonNach+=I;
		Check(TEXT("timed autosave writes and resets, no sampled SFX"),S.Zeit>0&&SichernUhr<.01f&&SichernT>0&&TonVor==TonNach);
		UE_LOG(LogTemp,Display,TEXT("KZVEHICLE autosave tick %.2f ms sampled SFX delta %d"),Millis,TonNach-TonVor);
		UE_LOG(LogTemp,Display,TEXT("KZVEHICLE FINAL %s"),bAll?TEXT("PASS"):TEXT("FAIL")); QAProtokoll+=FString::Printf(TEXT("KZVEHICLE autosave tick %.2f ms sampled SFX delta %d\nKZVEHICLE FINAL %s\n"),Millis,TonNach-TonVor,bAll?TEXT("PASS"):TEXT("FAIL")); const bool bQAFile=FFileHelper::SaveStringToFile(QAProtokoll,*(FPaths::ProjectSavedDir()/TEXT("VehicleQA.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); Platz=-1;FPlatformMisc::RequestExitWithStatus(false,bAll&&bQAFile?0:1);return;
	}
	if (FParse::Param(FCommandLine::Get(),TEXT("KzMineBodyTest"))) {
		// Run the real controller movement used by the game. This explicitly opt-in
		// QA branch is only reachable with -KzBilder and uses an isolated save folder.
		Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.GartenNeu(4);S.Knollen.Reset();
		const float X=.24f,Y=.24f;const FVector M=AKzWelt::MineO();
		S.MineAir.Add(S.MineColumn(X,Y),{FIntPoint(0,4)});++S.GNr;
		Pos=M+FVector(X,Y,0);VZ=0;bBoden=true;Blick=FRotator(-88,0,0);
		for(int32 I=0;I<60;++I)Laufen(1.f/60);
		bool Ok=bBoden&&FMath::Abs(Pos.Z)<.02f&&S.MineFits(X,Y,Pos.Z);
		UE_LOG(LogTemp,Display,TEXT("KZMINETEST ledge %.3f grounded=%d valid=%d"),Pos.Z,bBoden,Ok);
		for(float Z=-.15f;Z>=-2.2f;Z-=.5f)S.MineCarve(X,Y,Z);
		const float Floor=S.MineBodyFloor(X,Y,0);
		for(int32 I=0;I<120;++I){Laufen(1.f/60);Ok&=S.MineFits(Pos.X-M.X,Pos.Y-M.Y,Pos.Z);}
		Ok&=bBoden&&Floor<-1.49f&&FMath::IsNearlyEqual((float)Pos.Z,Floor,.02f);
		UE_LOG(LogTemp,Display,TEXT("KZMINETEST shaft %.3f expected %.3f grounded=%d valid=%d"),Pos.Z,Floor,bBoden,Ok);
		FVector2D Next=FVector2D(Pos)+FVector2D(.12,0);float B=0;MineSchritt(Next,B);Ok&=Next.X>Pos.X+.05&&S.MineFits(Next.X-M.X,Next.Y-M.Y,Pos.Z);
		UE_LOG(LogTemp,Display,TEXT("KZMINETEST move %.3f valid=%d"),Next.X-Pos.X,Ok);
		S.GartenNeu(4);S.MineAir.Add(S.MineColumn(X,Y),{FIntPoint(0,4)});Pos=M+FVector(X,Y,-2);VZ=0;bBoden=true;
		for(int32 I=0;I<120;++I)Laufen(1.f/60);
		Ok&=bBoden&&S.MineFits(Pos.X-M.X,Pos.Y-M.Y,Pos.Z);
		UE_LOG(LogTemp,Display,TEXT("KZMINETEST recovery %.3f valid=%d"),Pos.Z,Ok);
        // User-facing pause escape: roofed but walkable tunnel, no open winch; keep all material.
        S.GartenNeu(4);S.Knollen.Reset();const int32 Pocket=S.MineColumn(.25,.25),Width=FKzStand::MineWidthCells;for(int32 J=-2;J<=2;++J)for(int32 I=-2;I<=2;++I)S.MineAir.Add(Pocket+J*Width+I,{FIntPoint(4,8)});
        Pos=M+FVector(0,0,-4);VZ=0;bBoden=true;Korb[0]=FKzZahl(.0234);Korb[1]=FKzZahl(.0456);const FKzZahl Korb0=Korb[0],Korb1=Korb[1];const uint32 MineVor=S.MineAirHash();const bool bRoofWalk=S.MineCanWalk(Pos-M)&&!S.MineBodySky(0,0,-4);Geh(EKzSchirm::Pause);MineBefreien();const bool Rettung=bRoofWalk&&Schirm==EKzSchirm::Spiel&&Pos.X>M.X+8.3&&Pos.Z==0&&S.MineAirHash()==MineVor&&Korb[0].M==Korb0.M&&Korb[0].E==Korb0.E&&Korb[1].M==Korb1.M&&Korb[1].E==Korb1.E;Ok&=Rettung;UE_LOG(LogTemp,Display,TEXT("KZMINETEST pause rescue retains ore and tunnel %s"),Rettung?TEXT("PASS"):TEXT("FAIL"));
		// Real winch action from a four-metre shaft; verify cable lowering, strictly
		// vertical ascent, level mechanical transfer, and a grounded rim landing.
		S.GartenNeu(4);S.Knollen.Reset();const int32 C=S.MineColumn(X,Y),W=FKzStand::MineWidthCells;
		for(int32 J=-2;J<=2;++J)for(int32 I=-2;I<=2;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});
		Pos=M+FVector(X,Y,-4);VZ=0;bBoden=true;Korb[0]=Korb[1]=FKzZahl();const FVector Von=Pos;
		Ok&=Winde()&&bSeil;bool SawDrop=false,SawUp=false,SawAcross=false,SawLand=false;
		for(int32 I=0;I<900&&bSeil;++I){const int32 Phase=SeilPhase;const FVector Old=Pos;Laufen(1.f/60);const FVector Lo2=Pos-M;
			Ok&=S.MineFits(Lo2.X,Lo2.Y,Lo2.Z);if(bSeil)Ok&=Welt->MeinZeug<0;if(Phase==0){SawDrop=true;Ok&=FVector::Dist(Old,Pos)<.015;}
			if(Phase==1){SawUp=true;Ok&=FVector::Dist2D(Von,Pos)<.015&&Pos.Z>=Old.Z-.015;}
			if(Phase==2){SawAcross=true;Ok&=FMath::Abs(Pos.Z-.45)<.015;}
			if(Phase==3)SawLand=true;
		}
		Ok&=SawDrop&&SawUp&&SawAcross&&SawLand&&!bSeil&&bBoden&&Pos.Z>=-.1&&Welt->bWindeSicht&&Welt->MeinZeug>=0;
		const float Landed=Pos.Z;AnStart();const bool Reset=!bSeil&&!Welt->bWindeSicht;Ok&=Reset;
		const FString Report=FString::Printf(TEXT("KZMINETEST winch drop=%d up=%d across=%d land=%d feet=%.3f reset=%d valid=%d FINAL %s"),SawDrop,SawUp,SawAcross,SawLand,Landed,Reset,Ok,Ok?TEXT("PASS"):TEXT("FAIL"));
		UE_LOG(LogTemp,Display,TEXT("%s"),*Report);Ok&=FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("MineBodyQA.txt")));
		Platz=-1;FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);return;
	}
	if(FParse::Param(FCommandLine::Get(),TEXT("KzToolQA")))
	{
		// Fully isolated QA: -KzBilder -KzToolQA [-KzToolQAQuick|-KzToolQAMotion]
		// The legacy material comparison is only reachable with this explicit test switch.
		const bool bMotion=FParse::Param(FCommandLine::Get(),TEXT("KzToolQAMotion")), bQuick=FParse::Param(FCommandLine::Get(),TEXT("KzToolQAQuick"));const bool bPH=FParse::Param(FCommandLine::Get(),TEXT("KzToolQAPH"));
		const FString Dir=FPaths::ProjectSavedDir()/TEXT("ToolQA");
		struct FToolScene { int32 Tool,Target; }; static TArray<FToolScene> Shots;
		if(Shots.IsEmpty()){
			if(bPH){for(int32 Ziel:{0,1,4})Shots.Add({0,Ziel});for(int32 T:{0,1,2,3,4})Shots.Add({Kz::ZeugZahl+T,(T&1)?6:5});}else if(bMotion||bQuick){for(int32 T:{0,1,6}) Shots.Add({T,1});}
			else { for(int32 T=0;T<Kz::ZeugZahl;++T) Shots.Add({T,1}); for(int32 T:{0,1,6}) {Shots.Add({T,0});Shots.Add({T,4});} for(int32 T=Kz::ZeugZahl;T<Kz::ZeugAlle;++T) Shots.Add({T,((T-Kz::ZeugZahl)&1)?6:5}); }
			IFileManager::Get().MakeDirectory(*Dir,true);
		}
		const int32 Frames=bMotion?20:3, Scene=TestN/Frames, Phase=TestN%Frames;
		if(!Shots.IsValidIndex(Scene)){Welt->PoseT=-1;Welt->QAPoseZeug=-1;Hand=-1;Platz=-1;UE_LOG(LogTemp,Display,TEXT("KZTOOLQA COMPLETE %d"),Shots.Num()*Frames);FPlatformMisc::RequestExit(false);return;}
		const auto A=Shots[Scene];
		if(!bGestellt){
			if(Phase==0){Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Zeug=(1<<Kz::ZeugZahl)-1;S.Geld=FKzZahl(1e6);S.Lager[0]=S.Lager[4]=S.Lager[5]=FKzZahl(10);S.Lager[1]=S.Lager[2]=S.Lager[3]=FKzZahl(4);bAussen=false;BankW=2;Hand=-1;bErstG=bAusNach=false;GriffT=0;Welt->PoseT=-1;Welt->QAPoseZeug=-1;
				if(A.Target<5){ZeugHand=A.Tool;const FVector Q=S.AktOrt(A.Target);Pos=Q+FVector(A.Target==4?3.5:0,A.Target==0?3.4:-3.4,0);Blick=(Q+FVector(0,0,A.Target==1?1.05:1.15)-Pos-FVector(0,0,1.12)).Rotation(); if(bMotion)HandAn(A.Target);}
				else {const int32 Stufe=(A.Tool-Kz::ZeugZahl)/2;const bool bPick=A.Target==6;S.Ger[bPick?Kz::GHacke:Kz::GSchaufel]=Stufe;
					if(bPick&&S.Knollen.Num()){const int32 K=0;for(int32 N=0;N<60&&!S.Frei(S.Knollen[K]);++N)S.Grabe(S.Knollen[K].X,S.Knollen[K].Y);const FVector Q=AKzWelt::MineO()+FVector(S.Knollen[K].X,S.Knollen[K].Y,S.Knollen[K].Z);Pos=Q+FVector(1.8,.3,0);Pos.Z=S.GartenZ(S.Knollen[K].X+1.8f,S.Knollen[K].Y+.3f);Blick=(Q-Pos-FVector(0,0,1.12)).Rotation();}
					else {Pos=AKzWelt::MineO()+FVector(4,0,S.GartenZ(4,0));Blick=FRotator(-42,170,0);}
				}
			}
			if(!bMotion){const float T[3]={9,.025f,.24f},W[3]={-.86f,1.f,.26f};Welt->PoseT=T[Phase];Welt->PoseW=W[Phase];Welt->QAPoseZeug=A.Tool;Welt->bGraebt=A.Target==5;}
			bGestellt=true;TestT=0;return;
		}
		const float Wait=bMotion?(Phase==0?.34f:.09f):(Phase==0?.85f:.38f);
		if(TestT>=Wait){const TCHAR* Target=A.Target==0?TEXT("forge"):A.Target==1?TEXT("workbench"):A.Target==4?TEXT("mount"):A.Target==5?TEXT("soil"):TEXT("ore");
			const FString Name=FString::Printf(TEXT("%s_tool%02d_%02d"),Target,A.Tool,Phase);
			FScreenshotRequest::RequestScreenshot(Dir/Name+TEXT(".png"),true,false);
			UE_LOG(LogTemp,Display,TEXT("KZTOOLQA %s swing=%.3f material=%s target=%d current=%d"),*Name,Welt->SchwW,*Welt->HeldToolQAInfo(),A.Target,Nah);
			++TestN;bGestellt=false;TestT=0;bWarten=true;
		}
		return;
	}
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
        { TEXT("110_forge_hot"), [this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Lager[4]=S.Lager[5]=FKzZahl(25);const FVector A=S.AktOrt(0);Pos=A+FVector(-.6,2.1,0);Blick=(A+FVector(.1,0,1.30)-Pos-FVector(0,0,1.12)).Rotation();S.Handgriff(Kz::WOfen,0);Welt->Griff(Kz::WOfen);},.25f },
        { TEXT("110_forge_idle"), [this]{},1.5f },
        { TEXT("110_furnace_running"), [this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e8);const int32 Cell=21*Kz::BX+18;const bool Ok=S.BaueM(Kz::WOfen,Cell,1);if(Ok){auto& M=S.Masch.Last();for(int32 I=0;I<6;++I)M.Ein[I]=FKzZahl(100);for(int32 I=0;I<30;++I)S.Fliess(.1f);S.bHalt=true;UE_LOG(LogTemp,Display,TEXT("KZOFENQA running=%d"),M.Ist.M>0);const FVector P(Kz::ZellOrt(Cell),0);Pos=P+FVector(0,4,.1);Blick=(P+FVector(0,0,1.0)-Pos-FVector(0,0,1.12)).Rotation();}},2 },
        { TEXT("110_furnace_blocked"), [this]{if(S.Masch.Num()>1){auto& M=S.Masch.Last();for(int32 I=0;I<6;++I)M.Ein[I]=FKzZahl();M.Ist=FKzZahl();M.Stau=1;}},2 },
        { TEXT("110_lift_bottom"), [this,Stand]{Stand(0,.30,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;Welt->LiftZ=.1f;Pos=FVector(4.5,-4.5,.1);Blick=(FVector(1.7,0,1.8)-Pos-FVector(0,0,1.12)).Rotation();},1.5f },
        { TEXT("110_lift_middle"), [this]{Welt->LiftZ=Welt->LiftOben()*.5f;Pos=FVector(8,-5,Welt->LiftZ+.25);VZ=0;Blick=(FVector(1.7,0,Welt->LiftZ+1.6)-Pos-FVector(0,0,1.12)).Rotation();},.25f },
        { TEXT("110_lift_top"), [this]{Welt->LiftZ=Welt->LiftOben();Pos=FVector(8,-5,Welt->LiftZ+.25);VZ=0;Blick=(FVector(1.7,0,Welt->LiftZ+1.6)-Pos-FVector(0,0,1.12)).Rotation();},.25f },
        { TEXT("110_zuk_cab"), [this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;bAussen=false;const FVector A=AKzWelt::WagenO[0];const FRotator CarYaw(0,AKzWelt::WagenG[0],0);Pos=A+CarYaw.RotateVector(FVector(.28,-2.16,0));Blick=(A+CarYaw.RotateVector(FVector(.95,-.20,1.10))-Pos-FVector(0,0,1.12)).Rotation();},1.5f },

		{ TEXT("106_lift_sign"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();bAussen=false;Pos=FVector(6.1,-1.35,.1);Blick=(FVector(3.31,-1.35,2.27)-Pos-FVector(0,0,1.12)).Rotation();},2},
        { TEXT("106_shadow_ground"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();bAussen=false;Pos=FVector(128,4,.1);Blick=FRotator(-55,32,0);},2},
        { TEXT("106_shadow_wall"),[this]{Pos=S.AktOrt(1)+FVector(-2.2,-2.1,.1);Blick=FRotator(-18,32,0);},2},
        { TEXT("106_shadow_third"),[this]{bAussen=true;Pos=FVector(128,4,.1);Blick=FRotator(-35,212,0);},2},
        { TEXT("104_lager_leer"), [this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Lager[4]=S.Lager[5]=FKzZahl();bAussen=false;Pos=FVector(132.8,-10.0,0);Blick=FRotator(-5,-90,0);},2 },
		{ TEXT("104_lager_ladung"), [this]{S.Fuhre[0][0]=S.AutoMax()*.50;S.Fuhre[0][1]=S.AutoMax()*.50;for(int32 I=0;I<12;++I)S.LadeAus();},2 },
		{ TEXT("104_lager_voll"), [this]{const FKzZahl Kap=S.Platz()*2+S.AutoMax();S.Lager[4]=Kap*.82;S.Lager[5]=Kap*.55;},2 },
		{ TEXT("104_lager_verkraucht"), [this]{S.Arbeite(Kz::WOfen,S.Lager[4]*.45);},2 },
		{ TEXT("104_lager_anfahrt"), [this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();const FKzZahl Kap=S.Platz()*2+S.AutoMax();S.Lager[4]=Kap*.82;S.Lager[5]=Kap*.55;AKzWelt::WagenO[0]=FVector(132,-12.5,.1);AKzWelt::WagenG[0]=0;Pos=FVector(140,-7.7,.1);Blick=(FVector(132,-15,1)-Pos-FVector(0,0,1.12)).Rotation();bAussen=false;},2 },
		// Vehicle and crane extremes for graphical QA, isolated save directory.
		{ TEXT("101_van_left_lock"), [this, Stand] { Stand(0,0,0);S.Offen=0;S.Wahl.Reset();bAussen=false;Einsteigen();FahrIn=FVector2D(0,-1);Blick=FRotator(-15,135,0); }, 2 },
		{ TEXT("101_van_right_lock"), [this] { FahrIn=FVector2D(0,1);Blick=FRotator(-15,-135,0); }, 2 },
		{ TEXT("101_van_hood"), [this] { bHaube=true;Blick=FRotator(-10,0,0);FahrIn=FVector2D(0,0); }, 2 },
		{ TEXT("101_van_side_open"), [this,Stand] { bHaube=false;bFahrt=false;Stand(0,0,0);S.Offen=0;S.Wahl.Reset();Pos=AKzWelt::WagenO[0]+FVector(.95,1.9,0);Blick=FRotator(-9,-115,0);bAussen=true; }, 2 },
		{ TEXT("101_van_front_shut"), [this] { bAussen=false;Pos=AKzWelt::WagenO[0]+FVector(4.5,4.5,0);Blick=(AKzWelt::WagenO[0]+FVector(0,0,1)-Pos-FVector(0,0,1.12)).Rotation(); }, 2 },
		{ TEXT("101_van_rear_open"), [this] { Pos=AKzWelt::WagenO[0]+FRotator(0,AKzWelt::WagenG[0],0).RotateVector(FVector(-3.9,.45,0));Blick=(AKzWelt::WagenO[0]+FVector(0,0,1)-Pos-FVector(0,0,1.12)).Rotation(); }, 2 },
		{ TEXT("110_zuk_roof_inside"), [this] { const FVector A=AKzWelt::WagenO[0]; const FRotator CarYaw(0,AKzWelt::WagenG[0],0); Pos=A+CarYaw.RotateVector(FVector(-3.9,.05,0)); Blick=(A+CarYaw.RotateVector(FVector(-.8,0,1.76))-Pos-FVector(0,0,1.12)).Rotation(); }, 2 },
		{ TEXT("101_van_rear_shut"), [this] { Pos=AKzWelt::WagenO[0]+FVector(-8.1,-2.5,0);Blick=(AKzWelt::WagenO[0]+FVector(0,0,1)-Pos-FVector(0,0,1.12)).Rotation(); }, 2 },
		{ TEXT("102_crane_outer"), [this,Stand] { Stand(0,.30,0);S.Offen=0;S.Wahl.Reset();KranTurm=S.Turm;KranAn(true);Welt->KH.G=95;Welt->KH.R=90;Welt->KH.Z=Welt->LiftOben()-1.29f;bKranLast=true;Blick=FRotator(-15,75,0); }, 2 },
		{ TEXT("102_crane_inner"), [this] { Welt->KH.G=-90;Welt->KH.R=4;Welt->KH.Z=1.6f;Blick=FRotator(-20,75,0); }, 2 },
		{ TEXT("102_crane_cab"), [this] { bKranLast=false;Blick=FRotator(-28,Welt->KH.G+90,0); }, 2 },
		{ TEXT("102_crane_loaded"), [this,Stand] { Stand(0,.30,0);S.Gesetzt=0;S.Offen=0;S.Wahl.Reset();Welt->Neu(S);KranTurm=S.Turm;KranAn(true);const FVector Slot=AKzWelt::SlotOrt(S.Gesetzt);auto& H=Welt->KH;H.G=FMath::RadiansToDegrees(FMath::Atan2(Slot.Y,Slot.X));H.R=Slot.Size2D();H.Z=3;H.Pend=FVector2D::ZeroVector;bool b;Welt->KranGreif(S,b);H.Z=FMath::Max(25.f,H.M.Hoch*H.Sk+5);H.G+=18;H.R+=6;bKranLast=true;Blick=FRotator(-18,H.G+160,0); }, 3 },
		{ TEXT("01_haupt"), [this] {}, 5 }, { TEXT("02_staende"), [this] { Geh(EKzSchirm::Staende); }, 1 }, { TEXT("03_einstellungen"), [this] { Geh(EKzSchirm::Haupt); Geh(EKzSchirm::Einstellungen); }, 1 }, { TEXT("04_start"), [this, Stand] { Stand(0, 0, 0); S.Geld = FKzZahl(); }, 3 }, { TEXT("05_fuss"), [this, Stand] { Stand(0, .13, 14); Pos = FVector(100, -8, 0); Blick = FRotator(4, 172, 0); }, 5 }, { TEXT("05_werkstatt"), [this, Stand] { Stand(0,.01,0); S.Offen=0;S.Wahl.Reset();const FVector A=S.AktOrt(1);Pos=A+FVector(-6,-5,0);Blick=(A+FVector(0,0,1.3)-Pos-FVector(0,0,1.12)).Rotation(); }, 2 }, { TEXT("05_schmiede"), [this, Stand] { Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();const FVector A=S.AktOrt(0);Pos=A+FVector(-5,5,0);Blick=(A+FVector(0,0,1.3)-Pos-FVector(0,0,1.12)).Rotation(); }, 2 },
		{ TEXT("20_montage"), [this, Stand] { Stand(0, .22, 14); Pos = FVector(82, 3, 0); Blick = FRotator(12, 190, 0); HandAn(4); }, 3 }, { TEXT("21_aussen"), [this, Stand] { Stand(0, .45, 24); Pos = FVector(108, 8, 0); Blick = FRotator(6, 184, 0); bAussen = true; }, 3 }, { TEXT("22_marsfeld"), [this, Stand] { Stand(0, .97, 36); bAussen = false; Pos = FVector(430, 10, 0); Blick = FRotator(10, 181, 0); }, 3 }, { TEXT("23_strasse"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(330, 124, 0); Blick = FRotator(6, 196, 0); }, 3 },
		{ TEXT("24_seine"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(-300, 6, 0); Blick = FRotator(12, -8, 0); }, 3 }, { TEXT("25_trocadero"), [this, Stand] { Stand(0, .8, 36); Pos = FVector(-110, 0, 0); Blick = FRotator(2, 180, 0); }, 3 }, { TEXT("26_etage1"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(35, 4, 58); Blick = FRotator(-6, 0, 0); }, 3 }, { TEXT("27_etage3"), [this, Stand] { Stand(0, .99, 0); Pos = FVector(-7, 0, 277); Blick = FRotator(-14, 185, 0); }, 3 }, { TEXT("28_etage3b"), [this, Stand] { Stand(0, .99, 0); Pos = FVector(6, 6, 277); Blick = FRotator(-12, 30, 0); }, 3 }, { TEXT("35_park"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(290, 78, 0); Blick = FRotator(2, 190, 0); }, 3 }, { TEXT("36_huegel"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(-535, 20, 25); Blick = FRotator(4, -3, 0); }, 3 }, { TEXT("37_viertel"), [this, Stand] { Stand(0, .97, 36); const auto& Q = FKzParis::Get().Autos; int32 J = 0; for (int32 I = 0; I < Q.Num(); ++I) if (Q[I].Laenge() > Q[J].Laenge()) J = I; float D = 0; const FVector2f A = Q[J].Bei(Q[J].Laenge() * .3f, D); Pos = FVector(A.X, A.Y, FKzParis::Get().Boden(FVector2D(A))); Blick = FRotator(6, D, 0); }, 3 }, { TEXT("38_viertel2"), [this] { const auto& Q = FKzParis::Get().Autos; const auto& Weg = Q[Q.Num() - 1]; float D = 0; const FVector2f A = Weg.Bei(Weg.Laenge() * .6f, D); Pos = FVector(A.X, A.Y, FKzParis::Get().Boden(FVector2D(A))); Blick = FRotator(8, D + 25, 0); }, 1 }, { TEXT("30_dach"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(-36, -10, 58); Blick = FRotator(-10, 195, 0); }, 3 }, { TEXT("31_strasse2"), [this, Stand] { Stand(0, .97, 36); Pos = FVector(420, -165, 0); Blick = FRotator(8, 200, 0); }, 3 }, { TEXT("32_mehrspieler"), [this] { Platz = -1; Geh(EKzSchirm::Mehr); }, 1 },
		{ TEXT("33_freunde"), [this, Stand] { Stand(0, .3, 24); S.Zeug = 127; ZeugHand = 4; Pos = FVector(104, 0, 0); Blick = FRotator(-2, 180, 0); for (int32 I = 0; I < 3; ++I) { FKzFigur F; F.Id = I; F.Name = I == 0 ? TEXT("Marcel") : I == 1 ? TEXT("Lucien") : TEXT("Henri"); F.Soll = F.Ist = FVector(100.5f - I * .3f, -2 + I * 2, .1f); F.SollDreh = F.Dreh = I * 35 - 30; F.Zeug = I * 2 + 1; F.Hand = I == 1 ? 0 : -1; Welt->Figuren.Add(F); } bGestelltFig = true; }, .05f }, { TEXT("34_werkzeug"), [this, Stand] { bGestelltFig = false; Stand(0, .3, 24, false, 4); S.Zeug = 7; }, 2 },
		{ TEXT("40_band"), [this, Stand] { Stand(0, .30, 40); Pos = FVector(116, 5, 0); Blick = FRotator(-6, 195, 0); }, 4 }, { TEXT("41_band2"), [this, Stand] { Stand(0, .30, 40); Pos = FVector(100, 5, 0); Blick = FRotator(-12, 190, 0); }, 4 }, { TEXT("42_zulage"), [this, Stand] { Stand(0, .3055, 40); Pos = FVector(78, 12, 0); Blick = FRotator(6, 205, 0); }, 3 }, { TEXT("43_kran"), [this, Stand] { Stand(0, .55, 40); Pos = FVector(128, 40, 0); Blick = FRotator(17, 198, 0); }, 14 }, { TEXT("44_training"), [this, Stand] { Stand(0, .3, 40); Pos = FVector(118, 3, 0); Blick = FRotator(-10, 30, 0); }, 2 }, { TEXT("45_geraete"), [this, Stand] { Stand(0, .3, 40, false, 5); }, 3 }, { TEXT("46_nest"), [this, Stand] { Stand(0, .45, 40); Pos = FVector(94, -34, 0); Blick = FRotator(2, 185, 0); }, 4 }, { TEXT("47_schleuder"), [this, Stand] { Stand(0, .45, 40); Pos = FVector(92, 36, 0); Blick = FRotator(4, 200, 0); }, 4 },
		{ TEXT("60_ente"), [this, Stand] { Stand(0, 0, 0); S.Geld = FKzZahl(); Pos = FVector(119.5, -5, 0); Blick = FRotator(-8, 40, 0); }, 2 },
		{ TEXT("61_vorort"), [this, Stand] { Stand(0, 0, 0); Pos = AKzWelt::MineO() + FVector(18.5, -9, 0); Blick = FRotator(0, 158, 0); }, 3 },
		{ TEXT("62_garten"), [this, Stand] { Stand(0, 0, 0); S.Fuhre[1][0] = S.AutoMax() * .5; S.Fuhre[1][1] = S.AutoMax() * .25; for (int32 K = 0; K < 5; ++K) for (int32 N = 0; N < 60 && !S.Frei(S.Knollen[K]); ++N) S.Grabe(S.Knollen[K].X, S.Knollen[K].Y); Pos = AKzWelt::MineO() + FVector(7.2, -3, 0); Blick = FRotator(-14, 172, 0); }, 3 },
		{ TEXT("63_erz"), [this, Stand] { Stand(0, 0, 0); int32 K = 0; for (int32 N = 0; N < 60 && !S.Frei(S.Knollen[K]); ++N) S.Grabe(S.Knollen[K].X, S.Knollen[K].Y); const FVector Q = AKzWelt::MineO() + FVector(S.Knollen[K].X, S.Knollen[K].Y, S.Knollen[K].Z); Pos = Q + FVector(1.8, .3, 0); Pos.Z = S.GartenZ(S.Knollen[K].X + 1.8f, S.Knollen[K].Y + .3f); Blick = (Q - Pos - FVector(0, 0, 1.12)).Rotation(); }, 1.5f },
		{ TEXT("98_sch0"), [this, Stand] { Stand(0, 0, 0); Pos = AKzWelt::MineO() + FVector(4, 0, 0); Pos.Z = S.GartenZ(4, 0); Blick = FRotator(-42, 170, 0); Welt->PoseT = 9; Welt->PoseW = -1; }, 1.2f }, { TEXT("98_sch1"), [this] { Welt->PoseT = .02f; Welt->PoseW = 1; }, .5f }, { TEXT("98_sch2"), [this] { Welt->PoseT = .16f; Welt->PoseW = .8f; }, .5f }, { TEXT("98_sch3"), [this] { Welt->PoseT = .3f; Welt->PoseW = .3f; }, .5f }, { TEXT("98_sch4"), [this] { Welt->PoseT = .43f; Welt->PoseW = 0; }, .5f }, { TEXT("98_sch5"), [this] { Welt->PoseT = .6f; Welt->PoseW = -.4f; }, .5f },
		{ TEXT("98_stahl"), [this] { S.Ger[Kz::GSchaufel] = 1; Welt->PoseT = 9; Welt->PoseW = 0; }, .9f }, { TEXT("98_breit"), [this] { S.Ger[Kz::GSchaufel] = 2; }, .9f }, { TEXT("98_druck"), [this] { S.Ger[Kz::GSchaufel] = 3; }, .9f }, { TEXT("98_motor"), [this] { S.Ger[Kz::GSchaufel] = 4; }, .9f }, { TEXT("98_motor1"), [this] { Welt->PoseT = .02f; Welt->PoseW = 1; }, .5f },
		{ TEXT("99_hack0"), [this, Stand] { Stand(0, 0, 0); int32 K = 0; for (int32 N = 0; N < 60 && !S.Frei(S.Knollen[K]); ++N) S.Grabe(S.Knollen[K].X, S.Knollen[K].Y); const FVector Q = AKzWelt::MineO() + FVector(S.Knollen[K].X, S.Knollen[K].Y, S.Knollen[K].Z); Pos = Q + FVector(1.8, .3, 0); Pos.Z = S.GartenZ(S.Knollen[K].X + 1.8f, S.Knollen[K].Y + .3f); Blick = (Q - Pos - FVector(0, 0, 1.12)).Rotation(); Welt->PoseT = 9; Welt->PoseW = -1; }, 1.2f }, { TEXT("99_hack1"), [this] { Welt->PoseT = .02f; Welt->PoseW = 1; }, .5f }, { TEXT("99_stahl"), [this] { S.Ger[Kz::GHacke] = 1; Welt->PoseT = 9; Welt->PoseW = 0; }, .9f }, { TEXT("99_press"), [this] { S.Ger[Kz::GHacke] = 2; }, .9f }, { TEXT("99_bohr"), [this] { S.Ger[Kz::GHacke] = 3; }, .9f }, { TEXT("99_dia"), [this] { S.Ger[Kz::GHacke] = 4; }, .9f }, { TEXT("99_dia1"), [this] { Welt->PoseT = .02f; Welt->PoseW = 1; }, .5f }, { TEXT("99_ende"), [this] { Welt->PoseT = -1; }, .2f },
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
		{ TEXT("91_dampf"), [this, Stand] { bFestTest = false; Stand(1, .4, 20); S.Ger[Kz::GHaenger] = 1; S.Lack = 1; for (int32 C : { 17 * Kz::BX + 12, 25 * Kz::BX + 12 }) S.Dampf.Add(C); S.Netz(); Pos = FVector(Kz::ZellOrt(17 * Kz::BX + 12), 0) + FVector(4.4, 0, 0); Blick = FRotator(-6, 180, 0); }, 3 }, { TEXT("92_ente"), [this] { Pos = AKzWelt::WagenO[0] + FVector(3.2, 5.6, 0); Blick = FRotator(-8, 232, 0); }, 2 }, { TEXT("92_hecktuer"), [this, Stand] { Stand(0,.12,4); S.Ger[Kz::GHaenger]=0; const FVector A=AKzWelt::WagenO[0]; const FVector D=FRotator(0,AKzWelt::WagenG[0],0).Vector(); Pos=A-D*8.5;Pos.Z=0;Blick=(A+FVector(0,0,1.25)-Pos-FVector(0,0,1.12)).Rotation(); }, 2 },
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
		{ TEXT("18_pause"), [this] { Geh(EKzSchirm::Pause); }, 1 }, { TEXT("19_frage"), [this] { Geh(EKzSchirm::Spiel); Ausstellung(); }, 1 }, { TEXT("97_mehr"), [this] { Frage.Empty(); Geh(EKzSchirm::Mehr); }, 2 },
 { TEXT("98_skilltree"), [this, Stand] { Stand(0,.15,4); S.Geld=FKzZahl(12500); S.SkillKaufen(Kz::SKTool1); S.SkillKaufen(Kz::SKBag); S.Train[0]=5; S.Train[1]=3; SkillTreeAn(true); }, 2 },
 { TEXT("98_skilltree_mine"), [this, Stand] { SkillTreeAn(false); Stand(0,.15,4); Pos=AKzWelt::MineO()+FVector(8.25,-6,1.3); S.Geld=FKzZahl(12500); S.SkillKaufen(Kz::SKShovelRadius); S.SkillKaufen(Kz::SKShovelSpeed); S.SkillKaufen(Kz::SKShovel); SkillTreeAn(true); if(UI.IsValid())UI->SkillSection(true); }, 2 },
 { TEXT("99_laufband"), [this, Stand] { SkillTreeAn(false); Stand(0,.15,4); Pos=AKzWelt::TrainOrt(1)+FVector(1,0,.1); Nah=Laufband; TrainingStart(Laufband); Training.Tick(.01f,false,false,false,false); Training.Tick(.02f,true,false,false,false); }, 1.0f },
 { TEXT("99_hantel"), [this, Stand] { Training.Cancel();TrainArt=-1; Stand(0,.15,4); Pos=AKzWelt::TrainOrt(0)+FVector(1,0,.1); Nah=Hantel; TrainingStart(Hantel); }, 3 },
 { TEXT("99_hantel_mitte"),[this,Stand]{Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(0)+FVector(1,0,.1);Nah=Hantel;TrainingStart(Hantel);Training.QASetPose(.5f);},.6f },
 { TEXT("99_hantel_oben"),[this,Stand]{Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(0)+FVector(1,0,.1);Nah=Hantel;TrainingStart(Hantel);Training.QASetPose(1.f);},.6f },
 { TEXT("99_hantel_ausstieg"),[this,Stand]{Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(0)+FVector(1.7,-1.7,0);Blick=(AKzWelt::TrainOrt(0)+FVector(0,0,.7)-Pos-FVector(0,0,1.12)).Rotation();},1.f },
 { TEXT("99_laufband_hinten"),[this,Stand]{Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(1)+FVector(1,0,.1);Nah=Laufband;TrainingStart(Laufband);Training.Tick(.01f,false,false,false,false);Training.Tick(.02f,true,false,false,false);Training.QASetPose(-1,.11f,5.2f);},.6f },
 { TEXT("99_laufband_vorne"),[this,Stand]{Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(1)+FVector(1,0,.1);Nah=Laufband;TrainingStart(Laufband);Training.Tick(.01f,false,false,false,false);Training.Tick(.02f,true,false,false,false);Training.QASetPose(-1,.94f,1.4f);},.6f },
 { TEXT("99_laufband_ausstieg"),[this,Stand]{Training.Cancel();TrainArt=-1;Stand(0,.15,4);Pos=AKzWelt::TrainOrt(1)+FVector(1.9,-1.8,0);Blick=(AKzWelt::TrainOrt(1)+FVector(0,0,.7)-Pos-FVector(0,0,1.12)).Rotation();},1.f },
 { TEXT("98_minenlicht"), [this, Stand] { Training.Cancel();TrainArt=-1; Stand(0,.15,4); S.Ger[Kz::GHelm]=1;S.Ger[Kz::GLampe]=2;S.Ger[Kz::GFrachtLift]=1;S.GartenNeu(4);S.Offen=0;S.Wahl.Reset();for(int32 J=0;J<Kz::GN;++J)for(int32 I=0;I<Kz::GN;++I){const float X=Kz::GX0+I*Kz::GSchritt,Y=Kz::GY0+J*Kz::GSchritt;const float R=FMath::Sqrt(X*X+Y*Y);if(R<5)S.Tief[J*Kz::GN+I]=(uint16)(240*FMath::Clamp((5-R)/1.1f,0.f,1.f));}S.Knollen.Reset();++S.GNr;Pos=AKzWelt::MineO()+FVector(0,0,S.GartenZ(0,0));bHelmAn=true;Welt->bHelmAn=true;Blick=FRotator(-5,25,0); }, 2 }, { TEXT("98_minenlicht_aus"), [this] { bHelmAn=false;Welt->bHelmAn=false; }, 2 }, { TEXT("98_minenlicht_arbeit"), [this] { const FVector L=AKzWelt::MineO()+FVector(1.7,1.3,S.GartenZ(1.7,1.3));S.LampeSetzen(L); }, 2 },
 { TEXT("98_minenarbeiter"), [this, Stand] { Training.Cancel();TrainArt=-1;SkillTreeAn(false);Stand(0,.15,4);S.Offen=0;S.Wahl.Reset();S.GartenNeu(4);S.Ger[Kz::GSchaufel]=1;S.Ger[Kz::GHacke]=1;S.SkillRanks[Kz::SKMineWorkers]=3;S.SkillRanks[Kz::SKMineHaul]=1;for(int32 I=0;I<5;++I)for(int32 J=0;J<30&&!S.Frei(S.Knollen[I]);++J)S.Grabe(S.Knollen[I].X,S.Knollen[I].Y);const int32 Id=S.MineWorkerTarget(0);if(S.Knollen.IsValidIndex(Id)){const FKzKnolle& K=S.Knollen[Id];const FVector Q=AKzWelt::MineO()+FVector(K.X,K.Y,S.GartenZ(K.X,K.Y)+.7f);Pos=Q+FVector(4.5,-2.5,0);const FVector Lo=Pos-AKzWelt::MineO();Pos.Z=S.GartenZ(Lo.X,Lo.Y);Blick=(Q-Pos-FVector(0,0,1.12)).Rotation();} }, 4 },
 {TEXT("98_minenstollen"), [this,Stand]{Training.Cancel();TrainArt=-1;SkillTreeAn(false);Stand(0,.15,4);S.Offen=0;S.Wahl.Reset();S.GartenNeu(4);S.Ger[Kz::GHelm]=1;S.Ger[Kz::GLampe]=4;S.SkillRanks[Kz::SKShovelRadius]=2;for(int32 I=0;I<30;++I)S.Grabe(0,0);const float Z=FMath::Max(-10.f,S.GartenZ(0,0)+1.2f);for(float X=.5f;X<=6.5f;X+=.4f){S.MineCarve(X,0,Z);S.MineCarve(X,0,Z-.45f);S.MineCarve(X,0,Z+.45f);}Pos=AKzWelt::MineO()+FVector(2,0,S.MineFloor(2,0,Z));const FVector L=AKzWelt::MineO()+FVector(4.5,.4,S.MineFloor(4.5,.4,Z));S.LampeSetzen(L);bHelmAn=true;Welt->bHelmAn=true;Blick=FRotator(12,0,0);},3 },
 {TEXT("98_minenwinde"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.GartenNeu(4);const int32 C=S.MineColumn(.24f,.24f),W=FKzStand::MineWidthCells;for(int32 J=-2;J<=2;++J)for(int32 I=-2;I<=2;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});Pos=AKzWelt::MineO()+FVector(.24,.24,-4);VZ=0;bBoden=true;Korb[0]=Korb[1]=FKzZahl();Winde();Blick=FRotator(68,(WindenBasis-Pos).Rotation().Yaw,0);},1.7f},
 {TEXT("98_minenwinde_oben"),[this]{bSeil=false;Pos=WindenBasis+FVector(2.5,2.4,0);Pos.Z=0;Blick=(WindenBasis+FVector(0,0,1.35)-Pos-FVector(0,0,1.12)).Rotation();},1.5f},
 {TEXT("98_minenstollen_dach"),[this]{Pos=AKzWelt::MineO()+FVector(4,0,S.GartenZ(4,0));Blick=FRotator(-32,180,0);},2},
 // Isolated UI stress: exact German monetary notation and stock values at live viewport scaling.
 { TEXT("108_rotation_preview"), [this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const FVector A(Kz::ZellOrt(21*Kz::BX+18),0);Pos=A+FVector(-6,-5,0);Blick=(A-Pos-FVector(0,0,1.12f)).Rotation();BauAn(0);BauBild();Tausche();BauBild();UE_LOG(LogTemp,Display,TEXT("KZROT preview %d ok %d"),BauDreh,bBauOk);},1.7f},
 { TEXT("108_rotation_commit"), [this]{BauBild();BauKlick();BauAn(-1);const int32 I=S.MaschineBei(21*Kz::BX+18);UE_LOG(LogTemp,Display,TEXT("KZROT commit %d"),I>0?S.Masch[I].Dreh:-1);if(I>0)Welt->MaschPuls(I);},1.1f},
 { TEXT("108_rotation_move180"), [this]{const int32 C=21*Kz::BX+18;const FVector A(Kz::ZellOrt(C),0);Blick=(A+FVector(0,0,.8)-Pos-FVector(0,0,1.12f)).Rotation();BauAn(8);BauBild();BauKlick();Blick=(A-Pos-FVector(0,0,1.12f)).Rotation();Tausche();BauBild();BauKlick();BauAn(-1);const int32 I=S.MaschineBei(C);if(I>0)Welt->MaschPuls(I);UE_LOG(LogTemp,Display,TEXT("KZROT move %d"),I>0?S.Masch[I].Dreh:-1);},1.1f},
 { TEXT("108_rotation_move270"), [this]{const int32 C=21*Kz::BX+18;const FVector A(Kz::ZellOrt(C),0);S.Schieb(C,C,3);Pos=A+FVector(4,-5,.1);Blick=(A+FVector(0,0,.9)-Pos-FVector(0,0,1.12f)).Rotation();const int32 I=S.MaschineBei(C);if(I>0)Welt->MaschPuls(I);},1.1f},
 { TEXT("108_rotation_workbench_preview"), [this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();const FVector A=S.AktOrt(1);Pos=A+FVector(0,-4,0);Blick=(A+FVector(0,0,.7)-Pos-FVector(0,0,1.12f)).Rotation();BauAn(8);BauBild();BauKlick();const FVector B(Kz::ZellOrt(32*Kz::BX+15),0);Pos=B+FVector(0,-7,0);Blick=(B-Pos-FVector(0,0,1.12f)).Rotation();BauBild();Tausche();BauBild();},1.7f},
 { TEXT("108_rotation_workbench_commit"), [this]{BauBild();BauKlick();BauAn(-1);const FVector A=S.AktOrt(1);Pos=A+FVector(-4,0,.1);Blick=(A+FVector(0,0,1.4)-Pos-FVector(0,0,1.12f)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZROT workbench %d %d"),S.WerkZelle[1],S.WerkDreh[1]);},1.7f},
 { TEXT("108_rotation_workbench_below"), [this]{const FVector A=S.AktOrt(1);Pos=A+FVector(0,-1.7,.1);Blick=(A+FVector(0,0,2.7)-Pos-FVector(0,0,1.12f)).Rotation();},1.7f},
 { TEXT("108_rotation_belt"), [this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const int32 C=21*Kz::BX+18,D=16*Kz::BX+12;const bool Ok=S.BaueM(Kz::WOfen,C,1)&&S.BaueM(Kz::WNiete,D,3)&&S.BaueBand(C,D);UE_LOG(LogTemp,Display,TEXT("KZROT connection %d lines %d"),Ok,S.Linien.Num());if(Ok&&S.Linien.Num()&&S.Linien[0].Zellen.Num()){const auto Z=S.Linien[0].Zellen[0];static const FVector2D Ri[4]={{1,0},{0,1},{-1,0},{0,-1}};const FVector2D V=Ri[Z.Her],Q=Kz::ZellOrt(Z.C),Side(-V.Y,V.X);Pos=FVector(Q+Side*4.5+V*.6,.1);Blick=(FVector(Q-V*.6,.55)-Pos-FVector(0,0,1.12f)).Rotation();}},1.7f},
 { TEXT("105_move_preview"), [this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Geld=FKzZahl(10000);const FVector A=S.AktOrt(1);Pos=A+FVector(0,-4,0);Blick=(A+FVector(0,0,.7)-Pos-FVector(0,0,1.12f)).Rotation();BauAn(8);BauBild();BauKlick();const FVector B(Kz::ZellOrt(32*Kz::BX+15),0);Pos=B+FVector(0,-7,0);Blick=(B-Pos-FVector(0,0,1.12f)).Rotation();BauBild();UE_LOG(LogTemp,Display,TEXT("KZMOVE preview %d %d %d"),BauA,BauZiel,bBauOk);},2},
 { TEXT("105_move_done"), [this]{BauBild();BauKlick();BauAn(-1);const FVector A=S.AktOrt(1);UE_LOG(LogTemp,Display,TEXT("KZMOVE bench %d expected %d"),S.WerkZelle[1],32*Kz::BX+15);Pos=A+FVector(0,-4,0);Blick=(A+FVector(0,0,1.05)-Pos-FVector(0,0,1.12f)).Rotation();},2},
 { TEXT("105_forge_done"), [this]{const FVector A=S.AktOrt(0);Pos=A+FVector(0,4,0);Blick=(A+FVector(0,0,.7)-Pos-FVector(0,0,1.12f)).Rotation();BauAn(8);BauBild();BauKlick();const FVector B(Kz::ZellOrt(10*Kz::BX+16),0);Pos=B+FVector(0,7,0);Blick=(B-Pos-FVector(0,0,1.12f)).Rotation();BauBild();BauKlick();BauAn(-1);const FVector C=S.AktOrt(0);UE_LOG(LogTemp,Display,TEXT("KZMOVE forge %d expected %d"),S.WerkZelle[0],10*Kz::BX+16);Pos=C+FVector(0,4,0);Blick=(C+FVector(0,0,.85)-Pos-FVector(0,0,1.12f)).Rotation();},2},
 { TEXT("105_belt_join"), [this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Geld=FKzZahl(10000);const int32 A=21*Kz::BX+18,B=16*Kz::BX+12;const bool Ok=S.BaueM(Kz::WOfen,A)&&S.BaueM(Kz::WNiete,B)&&S.BaueBand(A,B);UE_LOG(LogTemp,Display,TEXT("KZMOVE belt %d lines %d"),Ok,S.Linien.Num());if(Ok&&S.Linien.Num()&&S.Linien[0].Zellen.Num()){const auto Z=S.Linien[0].Zellen[0];static const FVector2D Ri[4]={{1,0},{0,1},{-1,0},{0,-1}};const FVector2D D=Ri[Z.Her],Q=Kz::ZellOrt(Z.C),Side(-D.Y,D.X);Pos=FVector(Q+Side*4.5+D*.6,.1);Blick=(FVector(Q-D*.6,.55)-Pos-FVector(0,0,1.12f)).Rotation();}},2},
 { TEXT("105_forge_roof_below"), [this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();const FVector A=S.AktOrt(0);Pos=A+FVector(0,1.72,0);Blick=(A+FVector(0,0,2.60)-Pos-FVector(0,0,1.12f)).Rotation();},2},
 { TEXT("105_forge_roof_outside"), [this]{const FVector A=S.AktOrt(0);Pos=A+FVector(-4.3,4.2,0);Blick=(A+FVector(0,0,2.6)-Pos-FVector(0,0,1.12f)).Rotation();},2},
 {TEXT("103_funds_thousand"),[this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Geld=FKzZahl(999999);Kz::bWissenschaftlich=false;},1},
 {TEXT("103_funds_million"),[this]{S.Geld=FKzZahl(1.23,6);},1},
 {TEXT("103_funds_named"),[this]{S.Geld=FKzZahl(9.99,33);for(int32 I=0;I<6;++I)S.Lager[I]=FKzZahl(1.25,24+I);},1},
 {TEXT("103_funds_scientific"),[this]{S.Geld=FKzZahl(1.23,15000);for(int32 I=0;I<6;++I)S.Lager[I]=FKzZahl(1.25,15000+I);Kz::bWissenschaftlich=true;},1},
 {TEXT("103_funds_shop"),[this]{bTafel=true;UI->Reiter=0;++UIStand;},1},
 {TEXT("103_funds_skill"),[this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Geld=FKzZahl(1.23,15000);Kz::bWissenschaftlich=true;SkillTreeAn(true);},2},
 {TEXT("103_funds_mine"),[this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Geld=FKzZahl(1.23,15000);S.Ger[Kz::GRucksack]=6;S.Ger[Kz::GAuto]=12;S.Ger[Kz::GHaenger]=6;Korb[0]=S.KorbMax()*.57;Korb[1]=S.KorbMax()*.31;S.Fuhre[1][0]=S.AutoMax()*.58;S.Fuhre[1][1]=S.AutoMax()*.35;Pos=AKzWelt::MineO()+FVector(8.25,-6,1.3);Blick=FRotator(-5,90,0);Kz::bWissenschaftlich=true;},2},
 {TEXT("106_materials_werkbank"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();Kz::bWissenschaftlich=false;S.Tut=0;S.Lager[1]=FKzZahl(1.5);S.Lager[2]=FKzZahl();S.Lager[3]=FKzZahl(4.5);S.Masch[0].Ein[1]=FKzZahl(2);Pos=S.AktOrt(1)+FVector(0,3.2,.1);Blick=(S.AktOrt(1)+FVector(0,0,.7)-Pos-FVector(0,0,1.12)).Rotation();},2},
 {TEXT("106_materials_montage"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();Kz::bWissenschaftlich=false;S.Tut=0;S.Lager[1]=FKzZahl(1.5);S.Lager[2]=FKzZahl();S.Lager[3]=FKzZahl(4.5);S.Masch[0].Ein[1]=FKzZahl(2);Pos=S.AktOrt(4)+FVector(0,6,.1);Blick=(S.AktOrt(4)-Pos).Rotation();},2},
 {TEXT("106_materials_bauen"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();Kz::bWissenschaftlich=false;S.Tut=0;S.Lager[1]=FKzZahl();S.Lager[2]=FKzZahl(1.25,18);S.Lager[3]=FKzZahl(4.5);S.Masch[0].Ein[1]=FKzZahl(2);Pos=FVector(101,12,.1);Blick=FRotator(-35,0,0);BauAn(0);},2},
 {TEXT("107_rohlager_anschluss"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);S.Lager[4]=S.Platz()*.5;S.Lager[5]=S.Platz()*.3;const int32 C=12*Kz::BX+19;S.BaueM(Kz::WOfen,C);S.BaueBand(Kz::RohQuelle0,C);S.BaueBand(Kz::RohQuelle0+1,C);Pos=FVector(122,-27,.1);Blick=(FVector(132,-20,1)-Pos-FVector(0,0,1.12)).Rotation();},2},
 // Test fixtures for the physical port models. Each is isolated for KzNur.
 {TEXT("120_ports_press"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const int32 C=12*Kz::BX+13;const bool Ok=S.BaueM(Kz::WNiete,C,0);const FVector A(Kz::ZellOrt(C),0);Pos=A+FVector(5,-3,.1);Blick=(A+FVector(2.2,0,.7)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZPORTS press=%d"),Ok);},1.7f},
 {TEXT("120_ports_walz_max"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const int32 C=12*Kz::BX+13;const bool Ok=S.BaueM(Kz::WPlatte,C,1);const int32 I=S.MaschineBei(C);if(I>0)S.Masch[I].L=151;S.Netz();const FVector A(Kz::ZellOrt(C),0);Pos=A+FVector(3,5,.1);Blick=(A+FVector(0,2.4,.7)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZPORTS walz=%d"),Ok);},1.7f},
 {TEXT("120_ports_furnace_max"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const int32 C=12*Kz::BX+13;const bool Ok=S.BaueM(Kz::WOfen,C,0);const int32 I=S.MaschineBei(C);if(I>0)S.Masch[I].L=151;S.Netz();const FVector A(Kz::ZellOrt(C),0);Pos=A+FVector(5,-3,.1);Blick=(A+FVector(2.3,0,.8)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZPORTS furnace=%d"),Ok);},1.7f},
 {TEXT("120_ports_traeger_max"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const int32 C=12*Kz::BX+13;const bool Ok=S.BaueM(Kz::WTraeger,C,3);const int32 I=S.MaschineBei(C);if(I>0)S.Masch[I].L=151;S.Netz();const FVector A(Kz::ZellOrt(C),0);Pos=A+FVector(-3,-5,.1);Blick=(A+FVector(0,-2.4,.8)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZPORTS carrier=%d"),Ok);},1.7f},
 {TEXT("120_ports_weiche"),[this,Stand]{Stand(0,.01,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const int32 F=12*Kz::BX+9,C=12*Kz::BX+14,N=12*Kz::BX+19,P=18*Kz::BX+14;const bool Ok=S.BaueM(Kz::WOfen,F)&&S.BaueM(Kz::WNiete,N)&&S.BaueM(Kz::WPlatte,P)&&S.BaueBand(F+1,C)&&S.BaueWeiche(C)&&S.BaueBand(C,N)&&S.BaueBand(C,P);const int32 I=S.MaschineBei(F);if(I>0)S.Masch[I].Aus=FKzZahl(25);const FVector A(Kz::ZellOrt(C),0);Pos=A+FVector(2.6,-2.6,.1);Blick=(A+FVector(0,0,.45)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZPORTS splitter=%d lines=%d"),Ok,S.Linien.Num());},2.f},
 {TEXT("108_mine_unstick_pause"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.GartenNeu(4);const int32 C=S.MineColumn(.25,.25),W=FKzStand::MineWidthCells;for(int32 J=-1;J<=0;++J)for(int32 I=-1;I<=0;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(4,8)});Pos=AKzWelt::MineO()+FVector(0,0,-4);Blick=FRotator(0,0,0);Geh(EKzSchirm::Pause);},2},
 {TEXT("109_ph_workbench_props"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;const FVector A=S.AktOrt(1);Pos=A+FVector(-2.2,-2.5,.1);Blick=(A+FVector(0,0,.75)-Pos-FVector(0,0,1.12)).Rotation();},2},
 {TEXT("109_ph_workbench_props_rotated"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;const int32 Cell=29*Kz::BX+16;const bool bMoved=S.Schieb(S.WerkZelle[1],Cell,1);Welt->WerkStationen(S);const FVector A=S.AktOrt(1);Pos=A+FRotator(0,90,0).RotateVector(FVector(-2.2,-2.5,.1));Blick=(A+FVector(0,0,.75)-Pos-FVector(0,0,1.12)).Rotation();TArray<UStaticMeshComponent*> Components;Welt->GetComponents<UStaticMeshComponent>(Components);int32 Props=0,Parented=0;for(auto* C:Components)if(C&&C->ComponentHasTag(TEXT("PH_WorkbenchProp"))){++Props;Parented+=C->GetAttachParent()==Welt->HandStationen[1].Get();}UE_LOG(LogTemp,Display,TEXT("KZPH props=%d parented=%d moved=%d"),Props,Parented,bMoved);},2},
 {TEXT("1182_no_idle_crane_rocket"),[this,Stand]{Stand(0,.15,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Masch[0].L=65;S.Netz();Welt->Neu(S);Pos=FVector(96,0,28);Blick=FRotator(-19,180,0);UE_LOG(LogTemp,Display,TEXT("KZ1182 ambient montage level=%d"),S.L[Kz::WMontage]);},2},
 {TEXT("1183_canopy_0"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Geld=FKzZahl(100000);const bool Added=S.BaueHandWerk(1,29*Kz::BX+16,0);Welt->WerkStationen(S);const FVector A=S.HandWerkOrt(3);const FRotator Yaw(0,0,0);Pos=A+Yaw.RotateVector(FVector(-7,-8,2.4));Blick=(A+FVector(0,0,2.7)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZ1183_CANOPY rot=0 placed=%d"),Added);},1},
 {TEXT("1183_canopy_90"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Geld=FKzZahl(100000);const bool Added=S.BaueHandWerk(1,29*Kz::BX+16,1);Welt->WerkStationen(S);const FVector A=S.HandWerkOrt(3);const FRotator Yaw(0,90,0);Pos=A+Yaw.RotateVector(FVector(-7,-8,2.4));Blick=(A+FVector(0,0,2.7)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZ1183_CANOPY rot=90 placed=%d"),Added);},1},
 {TEXT("1183_canopy_180"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Geld=FKzZahl(100000);const bool Added=S.BaueHandWerk(1,29*Kz::BX+16,2);Welt->WerkStationen(S);const FVector A=S.HandWerkOrt(3);const FRotator Yaw(0,180,0);Pos=A+Yaw.RotateVector(FVector(-7,-8,2.4));Blick=(A+FVector(0,0,2.7)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZ1183_CANOPY rot=180 placed=%d"),Added);},1},
 {TEXT("1183_canopy_270"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Geld=FKzZahl(100000);const bool Added=S.BaueHandWerk(1,29*Kz::BX+16,3);Welt->WerkStationen(S);const FVector A=S.HandWerkOrt(3);const FRotator Yaw(0,270,0);Pos=A+Yaw.RotateVector(FVector(-7,-8,2.4));Blick=(A+FVector(0,0,2.7)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZ1183_CANOPY rot=270 placed=%d"),Added);},1},
 {TEXT("1182_multi_workbench"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Geld=FKzZahl(100000);const int32 Cell=29*Kz::BX+16;const bool Added=S.BaueHandWerk(1,Cell,1);for(int32 J=0;J<4;++J)S.HandStaffHire(J);for(int32 J=0;J<3;++J)S.HandStaffAssign(J,FKzStand::HandStaffCode(1,J+1));S.HandStaffAssign(3,FKzStand::HandStaffCode(3,1));S.Lager[0]=S.Platz()*.5;S.HandStaffTick(2.5f);Welt->WerkStationen(S);const FVector A=S.HandWerkOrt(1);Pos=A+FVector(-4.6,-5.1,.1);Blick=(A+FVector(0,0,.8)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZ1182 staff bench1=%d bench2=%d added=%d"),S.HandStaffAt(1),S.HandStaffAt(3),Added);},2},
 {TEXT("1182_extra_workbench"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Geld=FKzZahl(100000);S.BaueHandWerk(1,29*Kz::BX+16,1);for(int32 J=0;J<3;++J){S.HandStaffHire(J);S.HandStaffAssign(J,FKzStand::HandStaffCode(3,J+1));}S.Lager[0]=S.Platz()*.5;S.HandStaffTick(2.5f);Welt->WerkStationen(S);const FVector A=S.HandWerkOrt(3);Pos=A+FVector(-5.1,-3.6,.1);Blick=(A+FVector(0,0,.8)-Pos-FVector(0,0,1.12)).Rotation();},2},
 {TEXT("1182_demolished_starter"),[this,Stand]{Stand(0,0,0);S.Offen=0;S.Wahl.Reset();S.Tut=0;const FVector A=S.HandWerkOrt(1);S.ReissHandWerk(1);Welt->WerkStationen(S);Pos=A+FVector(-5,-4,.1);Blick=(A+FVector(0,0,.6)-Pos-FVector(0,0,1.12)).Rotation();UE_LOG(LogTemp,Display,TEXT("KZ1182 starter mesh visible=%d"),Welt->HandStationen[1]->IsVisible());},2} };
	if (TestN < Bi.Num() && !bGestellt) { static FString Nur; static bool bLies = FParse::Value(FCommandLine::Get(), TEXT("KzNur="), Nur, false); if (bLies) { TArray<FString> L; Nur.ParseIntoArray(L, TEXT(",")); while (TestN < Bi.Num() && !L.Contains(FString(Bi[TestN].N).Left(2)) && !L.Contains(FString(Bi[TestN].N))) ++TestN; } }
	if (TestN >= Bi.Num()) { if (TestT > 2) { Platz = -1; UE_LOG(LogTemp, Display, TEXT("KZBILDER FERTIG")); FPlatformMisc::RequestExit(false); TestT = -99; } return; }
	if (!bGestellt) { Bi[TestN].F(); bGestellt = true; FKzMess::Aus(1); TestT = 0; TestMs = 0; TestF = 0; return; }
	if (TestT > Bi[TestN].Warte) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Bilder") / FString(Bi[TestN].N) + TEXT(".png"), true, false); UE_LOG(LogTemp, Display, TEXT("KZBILD %s ms=%.1f Spiel %.1f Zeichnen %.1f Grafik %.1f |%s"), Bi[TestN].N, TestMs / FMath::Max(1, TestF) * 1000, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), *FKzMess::Aus(TestF)); ++TestN; bGestellt = false; TestT = 0; bWarten = true; }
}

// -KzHost und -KzGast: zwei echte Spiele verbinden sich ueber das Netzwerk und bauen zusammen
void AKzSteuerung::NetzTest(float Dt)
{
	static int32 N = 0; static float T = 0; static double G0 = 0; T += Dt; auto Aus = [this](const TCHAR* W) { UE_LOG(LogTemp, Display, TEXT("KZNETZ %s %s: Leute %d Figuren %d Francs %s Werke %d %d Griffe %.0f Zeug %d Maschinen %d Baender %d Teile %s Fuhre %s %s Gesetzt %d Garten %08x Tunnel %08x Knolle %d"), bHostTest ? TEXT("Gastgeber") : TEXT("Gast"), W, Netz ? Netz->Leute.Num() : 0, Welt->Figuren.Num(), *Kz::Fmt(S.Geld), S.L[0], S.L[1], S.Griffe, S.Zeug, S.Masch.Num(), S.Linien.Num(), *Kz::Fmt(S.Teile), *Kz::Fmt(S.Fuhre[1][0] + S.Fuhre[1][1], true), *Kz::Fmt(S.Fuhre[0][0] + S.Fuhre[0][1], true), S.Gesetzt, FCrc::MemCrc32(S.Tief, sizeof(S.Tief)), FCrc::StrCrc32(*S.MineAirPack()), S.Knollen.Num() ? S.Knollen[0].N : -1); };
	if(FParse::Param(FCommandLine::Get(),TEXT("KzTrainNetQA"))){TrainingNetQA(Dt);return;}
	if(FParse::Param(FCommandLine::Get(),TEXT("KzBusNetQA"))){BusNetzTest(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("KzCraneNetQA"))){KranNetTest(Dt);return;}
	if(FParse::Param(FCommandLine::Get(),TEXT("KzPlotStaffNetQA")))
    {
        static bool Ok=true;static FString Original;static int32 OriginalSeed=0;static double InitialCash=0;static int32 Checks=0;
        auto End=[&](bool bPass,const FString& Extra){const bool Fine=Ok&&bPass;const FString Report=FString::Printf(TEXT("KZPLOTSTAFFNET %s plot=%d owned=%d staff=%d job=%d checks=%d %s FINAL %s"),bHostTest?TEXT("HOST"):TEXT("GUEST"),S.MinePlotActive,S.MinePlotCount,S.HandStaffCount,S.HandStaffJob[0],Checks,*Extra,Fine?TEXT("PASS"):TEXT("FAIL"));UE_LOG(LogTemp,Display,TEXT("%s"),*Report);FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/(bHostTest?TEXT("PlotStaffHostQA.txt"):TEXT("PlotStaffGuestQA.txt"))));FPlatformMisc::RequestExitWithStatus(false,Fine?0:1);N=99;};
        auto RemoteInMine=[&](){if(!GetWorld())return false;for(FConstPlayerControllerIterator I=GetWorld()->GetPlayerControllerIterator();I;++I)if(const AKzSteuerung* C=Cast<AKzSteuerung>(I->Get());C&&C!=this&&C->Fern.Ort.X>4000)return C->MinePlotReservation==S.MinePlotActive;return false;};
        if(bHostTest){
            if(N==0&&T>1){Loesche(0);Starte(0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.bPolier=false;S.GartenNeu(4);S.Geld=FKzZahl(10000);S.Lager[4]=S.Lager[5]=FKzZahl(10);S.Lager[0]=FKzZahl();S.Knollen[0].N--;S.Grabe(0,0,0);S.bFrachtAutoMine=false;Original=S.MinePlotCapture();OriginalSeed=S.GSaat;InitialCash=S.Geld.Num();Ok=Horche(FString());N=1;T=0;}
            else if(N==1&&RemoteInMine()){++Checks;Ok&=!MinePlotsCanChange();MinePlotPick(2,true);Ok&=S.MinePlotActive==1&&S.MinePlotCount==1&&S.Geld.Num()==InitialCash;N=2;T=0;}
            else if(N==2&&MinePlotsCanChange()&&T>1){++Checks;MinePlotPick(2,true);Ok&=S.MinePlotCount==2&&S.MinePlotActive==2&&S.GSaat!=OriginalSeed&&S.MinePlotArchive[0]==Original;N=3;T=0;}
            else if(N==3&&RemoteInMine()){++Checks;Ok&=!MinePlotsCanChange();MinePlotPick(1,false);Ok&=S.MinePlotActive==2;N=4;T=0;}
            else if(N==4&&MinePlotsCanChange()&&T>1){++Checks;MinePlotPick(1,false);Ok&=S.MinePlotActive==1&&S.MinePlotCapture()==Original&&S.MinePlotCount==2;N=5;T=0;}
            else if(N==5&&S.HandStaffCount==1&&S.HandStaffJob[0]==Kz::WOfen&&S.Lager[0].M>0){++Checks;Ok&=S.Lager[4].Num()<10&&S.Lager[5].Num()<10&&FMath::IsNearlyEqual(S.Geld.Num(),InitialCash-1500-600,.001);Ok&=Sichern();PlaetzeLesen();Ok&=Plaetze[0].bDa&&Plaetze[0].S.MinePlotCount==2&&Plaetze[0].S.HandStaffCount==1&&Plaetze[0].S.MinePlotArchive[1].Len()>0;N=6;T=0;}
            else if(N==6&&T>7){End(Checks==5,FString::Printf(TEXT("ore=%.7g coal=%.7g iron=%.7g"),S.Lager[4].Num(),S.Lager[5].Num(),S.Lager[0].Num()));}
        }else{
            if(N==0&&T>1){Geh(EKzSchirm::Mehr);O.Name=TEXT("PlotStaffQA");N=1;T=0;}
            else if(N==1&&T>3){Beitrete(TEXT("127.0.0.1"));N=2;T=0;}
            else if(N==2&&bVerbunden&&T>1){OriginalSeed=S.GSaat;Ok&=S.MinePlotActive==1;Losfahren();N=3;T=0;}
            else if(N==3&&InMine()&&AutoT<0&&T>6){++Checks;Ok&=S.MinePlotCount==1&&S.MinePlotActive==1;Losfahren();N=4;T=0;}
            else if(N==4&&!InMine()&&AutoT<0&&S.MinePlotActive==2){++Checks;Ok&=S.MinePlotCount==2&&S.GSaat!=OriginalSeed&&S.MinePlotArchive[0].IsEmpty();Losfahren();N=5;T=0;}
            else if(N==5&&InMine()&&AutoT<0&&T>6){++Checks;Ok&=S.MinePlotActive==2;Losfahren();N=6;T=0;}
            else if(N==6&&!InMine()&&AutoT<0&&S.MinePlotActive==1){++Checks;Ok&=S.GSaat==OriginalSeed&&S.MinePlotCount==2;HandStaffHireUI(0);N=7;T=0;}
            else if(N==7&&S.HandStaffCount==1){HandStaffAssignUI(0,Kz::WOfen);N=8;T=0;}
            else if(N==8&&S.HandStaffJob[0]==Kz::WOfen&&S.Lager[0].M>0){++Checks;Ok&=S.Lager[4].Num()<10&&S.Lager[5].Num()<10;End(Checks==5,FString::Printf(TEXT("ore=%.7g coal=%.7g iron=%.7g"),S.Lager[4].Num(),S.Lager[5].Num(),S.Lager[0].Num()));}
        }
        if(N<99&&T>30){End(false,TEXT("state timeout"));}
        return;
    }
	if(FParse::Param(FCommandLine::Get(),TEXT("KzWinchNetQA"))){
		// Two actual peers each ride a real winch while the other observes the
		// replicated phase, visible eight-piece rig, hook location and cleanup.
		static int32 Phases=0,Checks=0;static bool Ok=true,ResetSeen=false,DisconnectSeen=false,OwnLand=false;
		const FVector M=AKzWelt::MineO();const float X=-7.76f,Y=-4.76f,CX=-4.24f,CY=3.24f;
		auto Go=[&](float Px,float Py,float Z){Pos=M+FVector(Px,Py,Z);VZ=0;bBoden=true;HandAus();Blick=FRotator(-5,0,0);};
		auto Observe=[&](){const int32 Count=Welt->FernWindenSichtbar();Ok&=Count==Welt->FernWinden.Num()&&Count<=1;
			for(const FKzFernWinde& W:Welt->FernWinden){Phases|=1<<W.Phase;++Checks;Ok&=Welt->FernWindenGeometrieOK(W.Id);
				const FKzFigur* F=Welt->Figuren.FindByPredicate([&](const FKzFigur& G){return G.Id==W.Id;});Ok&=F&&F->bWindeRide==(W.Phase<4);
				if(F&&W.Phase>0&&W.Phase<4)Ok&=FVector::Dist2D(F->Soll,W.Haken)<.6&&FMath::Abs(W.Haken.Z-F->Soll.Z-.78)<.18;
			}};
		auto Ende=[&](const TCHAR* Grund){Ok&=Phases==31&&Checks>15&&OwnLand&&(bHostTest?DisconnectSeen:ResetSeen);
			const FString Report=FString::Printf(TEXT("KZWINCHNET %s phases=%02x geometry_checks=%d own_landing=%d reset=%d disconnect=%d visible_end=%d reason=%s FINAL %s"),bHostTest?TEXT("HOST"):TEXT("GUEST"),Phases,Checks,OwnLand,ResetSeen,DisconnectSeen,Welt->FernWindenSichtbar(),Grund,Ok?TEXT("PASS"):TEXT("FAIL"));
			UE_LOG(LogTemp,Display,TEXT("%s"),*Report);FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/(bHostTest?TEXT("WinchNetHostQA.txt"):TEXT("WinchNetGuestQA.txt"))));N=99;FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);};
		if(bHostTest){
			if(N==0&&T>1){Loesche(0);Starte(0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.GartenNeu(4);for(const FVector2D Q:{FVector2D(X,Y),FVector2D(CX,CY)}){const int32 C=S.MineColumn(Q.X,Q.Y),W=FKzStand::MineWidthCells;for(int32 J=-2;J<=2;++J)for(int32 I=-2;I<=2;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,8)});}++S.GNr;Go(-11,Y,0);Ok=Horche(FString());N=1;T=0;}
			else if(N==1){Observe();if(Phases&16){Go(CX,CY,S.MineBodyFloor(CX,CY,0));N=2;T=0;}else if(T>40)Ende(TEXT("guest-ride-timeout"));}
			else if(N==2&&T>.7f){Ok&=Winde()&&bSeil;N=3;T=0;}
			else if(N==3){Observe();if(!bSeil){OwnLand=bBoden&&Pos.Z>=-.1&&Welt->bWindeSicht;N=4;T=0;}else if(T>15)Ende(TEXT("host-ride-timeout"));}
			else if(N==4&&T>2){AnStart();ResetSeen=!Welt->bWindeSicht;Go(-11,Y,0);N=5;T=0;}
			else if(N==5){if(Netz&&Netz->Leute.Num()==1&&Welt->FernWinden.IsEmpty()&&Welt->FernWindenSichtbar()==0){DisconnectSeen=true;Ende(TEXT("guest-disconnected"));}else if(T>20)Ende(TEXT("disconnect-timeout"));}
		}else{
			if(N==0&&T>1){Geh(EKzSchirm::Mehr);O.Name=TEXT("WinchQA");N=1;T=0;}
			else if(N==1&&T>3){Beitrete(TEXT("127.0.0.1"));N=2;T=0;}
			else if(N==2&&bVerbunden&&T>1){Go(X,Y,S.MineBodyFloor(X,Y,0));N=3;T=0;}
			else if(N==2&&T>18)Ende(TEXT("join-timeout"));
			else if(N==3&&T>.75f){Ok&=Winde()&&bSeil;N=4;T=0;}
			else if(N==4){Observe();if(!bSeil){OwnLand=bBoden&&Pos.Z>=-.1&&Welt->bWindeSicht;N=5;T=0;}else if(T>15)Ende(TEXT("guest-ride-timeout"));}
			else if(N==5){Observe();if((Phases&16)&&Welt->FernWinden.IsEmpty()&&Welt->FernWindenSichtbar()==0){ResetSeen=true;Ok&=Phases==31&&Checks>15&&OwnLand;const FString Report=FString::Printf(TEXT("KZWINCHNET GUEST phases=%02x geometry_checks=%d own_landing=%d reset=1 disconnect=0 visible_end=0 reason=host-reset FINAL %s"),Phases,Checks,OwnLand,Ok?TEXT("PASS"):TEXT("FAIL"));FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("WinchNetGuestQA.txt")));ZumHaupt();N=6;T=0;}else if(T>25)Ende(TEXT("host-reset-timeout"));}
			else if(N==6&&T>3){FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);N=99;}
		}return;
	}

	if(FParse::Param(FCommandLine::Get(),TEXT("KzMineNetQA"))){
		// Dedicated two-process loopback test: actual host RPCs, replicated saves,
		// guest tool actions, lamp, cage delivery, and rejection of a remote strike.
		static int32 StartOre=0,Swings=0,StartWerk=-1,ZielWerk=-1;static double CargoVor=0;static float NextSwing=0;static bool Ok=true;static uint32 StartHash=0;const FVector M=AKzWelt::MineO();
		// Seed 4 has an exposed ore within the previous (.24,.24) downward ray.
		// Use a checked empty shaft site (>2.7m from any ore above -10m), so
		// the normal MineNah pickaxe priority cannot abort legal earth digging.
		const float X=-7.76f,Y=-4.76f,CX=-4.24f,CY=3.24f;
		auto WerkZiel=[&](){for(int32 C=8*Kz::BX+8;C<Kz::BX*Kz::BY;++C)if(C!=S.WerkZelle[0]&&S.PasstHandWerk(0,C))return C;return -1;};
		auto RohInsgesamt=[&](){return (S.Fuhre[1][0]+S.Fuhre[1][1]+S.Fuhre[0][0]+S.Fuhre[0][1]+S.Fracht[0]+S.Fracht[1]+S.Lager[4]+S.Lager[5]).Num();};
		if(bHostTest){
			if(N==0&&T>1){Loesche(0);Starte(0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.GartenNeu(4);S.Ger[Kz::GLampe]=2;S.Ger[Kz::GFrachtLift]=1;S.bFrachtAutoMine=true;AKzWelt::WagenZurueck();
				for(const FVector2D Q:{FVector2D(X,Y),FVector2D(CX,CY)}){const int32 C=S.MineColumn(Q.X,Q.Y),W=FKzStand::MineWidthCells,R=Q.X==CX?4:2;for(int32 J=-R;J<=R;++J)for(int32 I=-R;I<=R;++I)S.MineAir.Add(C+J*W+I,{FIntPoint(0,6)});}
				const FKzKnolle K=S.Knollen[0];for(int32 J=0;J<3&&!S.Frei(S.Knollen[0]);++J)S.MineCarve(K.X,K.Y,K.Z-.1f*J);
				++S.GNr;StartHash=S.MineAirHash();StartOre=S.Knollen[0].N;G0=S.Griffe;StartWerk=S.WerkZelle[0];ZielWerk=WerkZiel();Ok=Horche(FString())&&ZielWerk>=0;N=1;T=0;
				UE_LOG(LogTemp,Display,TEXT("KZMINENET HOST_START hash=%08x ore=%d exposed=%d listen=%d"),StartHash,StartOre,S.Frei(S.Knollen[0]),Ok);}
			else if(N==1&&T>55){
				Ok&=S.MineAirHash()!=StartHash&&S.MineSurface(X,Y)<-3.f&&S.Knollen[0].N==StartOre-1&&S.MinenLampen.Num()==1&&(S.Lager[4]+S.Lager[5]).M>0&&S.WerkZelle[0]==ZielWerk&&ZielWerk!=StartWerk&&S.PasstHandWerk(0,ZielWerk);
				Ok&=Sichern();PlaetzeLesen();Ok&=Plaetze[0].bDa&&Plaetze[0].S.MineAirPack()==S.MineAirPack()&&Plaetze[0].S.MinenLampen.Num()==S.MinenLampen.Num()&&Plaetze[0].S.WerkZelle[0]==ZielWerk&&FMath::IsNearlyEqual((Plaetze[0].S.Lager[4]+Plaetze[0].S.Lager[5]).Num(),(S.Lager[4]+S.Lager[5]).Num(),1e-8);
				const FString Report=FString::Printf(TEXT("KZMINENET HOST_END start_hash=%08x hash=%08x depth=%.2f ore_start=%d ore=%d lamps=%d cargo=%.7g stock=%.7g werk_start=%d werk=%d saved=%d FINAL %s"),StartHash,S.MineAirHash(),S.MineSurface(X,Y),StartOre,S.Knollen[0].N,S.MinenLampen.Num(),RohInsgesamt(),(S.Lager[4]+S.Lager[5]).Num(),StartWerk,S.WerkZelle[0],Plaetze[0].bDa,Ok?TEXT("PASS"):TEXT("FAIL"));
				UE_LOG(LogTemp,Display,TEXT("%s"),*Report);Ok&=FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("MineNetHostQA.txt")));
				FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);N=99;}
		}else{
			auto Go=[&](float Px,float Py,float Z){Pos=M+FVector(Px,Py,Z);VZ=0;bBoden=true;HandAus();Blick=FRotator(-88,0,0);};
			if(N==0&&T>1){Geh(EKzSchirm::Mehr);O.Name=TEXT("MineQA");N=1;T=0;}
			else if(N==1&&T>3){Beitrete(TEXT("127.0.0.1"));N=2;T=0;}
			else if(N==2&&bVerbunden&&T>1){StartHash=S.MineAirHash();StartOre=S.Knollen[0].N;StartWerk=S.WerkZelle[0];ZielWerk=WerkZiel();Ok&=ZielWerk>=0;Go(X,Y,S.MineBodyFloor(X,Y,0));N=3;T=0;NextSwing=.9f;
				UE_LOG(LogTemp,Display,TEXT("KZMINENET GUEST_START hash=%08x ore=%d"),StartHash,StartOre);}
			else if(N==2&&T>18){UE_LOG(LogTemp,Error,TEXT("KZMINENET guest join timeout"));FFileHelper::SaveStringToFile(TEXT("KZMINENET GUEST_END join timeout FINAL FAIL"),*(FPaths::ProjectSavedDir()/TEXT("MineNetGuestQA.txt")));FPlatformMisc::RequestExitWithStatus(false,1);N=99;}
			else if(N==3&&Swings<4&&T>NextSwing){Nah=-1;MineNah();const uint32 Before=S.MineAirHash();const int32 Ziel=Nah;if(Nah==Graben){Hand=Graben;MineGriff(true);Hand=-1;++Swings;Ok&=S.MineAirHash()!=Before;}else Ok=false;
				UE_LOG(LogTemp,Display,TEXT("KZMINENET GUEST_DIG stroke=%d target=%d feet=%.2f hash_before=%08x hash_predicted=%08x valid=%d"),Swings,Ziel,Pos.Z,Before,S.MineAirHash(),Ok);NextSwing=T+1.1f;if(!Ok){N=4;T=0;}}
			else if(N==3&&Swings==4&&T>NextSwing+1.1f){Ok&=S.MineAirHash()!=StartHash&&S.MineSurface(X,Y)<-3.f&&S.MineFits(Pos.X-M.X,Pos.Y-M.Y,Pos.Z);N=4;T=0;}
			else if(N==4&&T>.2f){const FKzKnolle& K=S.Knollen[0];Go(K.X+1.1f,K.Y,S.MineBodyFloor(K.X+1.1f,K.Y,0));Blick=(M+FVector(K.X,K.Y,K.Z)-Pos-FVector(0,0,1.12)).Rotation();N=5;T=0;}
			else if(N==5&&T>.8f){Ok&=S.Frei(S.Knollen[0]);Nah=Hacken;GrabK=0;Hand=Hacken;MineGriff(true);Hand=-1;N=6;T=0;}
			else if(N==6&&T>1.3f){Ok&=S.Knollen[0].N==StartOre-1&&(Korb[0]+Korb[1]).M>0;Pos=S.AktOrt(0)+FVector(0,3,0);N=7;T=0;}
			else if(N==7&&T>.7f){Senden(TuHack,0);N=8;T=0;}
			else if(N==8&&T>1.1f){Ok&=S.Knollen[0].N==StartOre-1;Go(CX,CY,S.MineBodyFloor(CX,CY,0));N=9;T=0;}
			else if(N==9&&T>.9f){LampeStellen();N=10;T=0;}
			else if(N==10&&T>1.2f){Ok&=S.MinenLampen.Num()==1;FrachtAktion();N=11;T=0;}
			else if(N==11&&T>3&&S.FrachtPhase==FKzStand::FrachtUnten){FrachtAktion();N=12;T=0;}
            else if(N==11&&T>8){Ok=false;N=12;T=0;}
            else if(N==12&&T>5){Ok&=(Korb[0]+Korb[1]).M<=0&&(S.Fuhre[1][0]+S.Fuhre[1][1]+S.Fracht[0]+S.Fracht[1]).M>0;CargoVor=RohInsgesamt();
				// Use the original transport request and real unload interaction, then relocate a
				// manual workstation through its two-click construction action, not direct assignment.
				S.Fahre(false);Senden(TuFahr,0);Pos=AKzWelt::AutoOrt(false,1)+FVector(-1.4,0,.1);N=13;T=0;}
			else if(N==13&&T>1.1f){Hand=AutoHeck;Nah=AutoHeck;MineGriff(true);Hand=-1;N=14;T=0;}
			else if(N==14&&T>1.3f){Ok&=(S.Lager[4]+S.Lager[5]).M>0&&FMath::IsNearlyEqual(RohInsgesamt(),CargoVor,1e-8);BauAn(8);BauZiel=StartWerk;bBauOk=true;BauKlick();BauZiel=ZielWerk;bBauOk=true;BauKlick();BauAn(-1);N=15;T=0;}
			else if(N==15&&T>1.4f){Ok&=S.WerkZelle[0]==ZielWerk&&ZielWerk!=StartWerk&&S.PasstHandWerk(0,ZielWerk)&&FMath::IsNearlyEqual(RohInsgesamt(),CargoVor,1e-8);
				const FString Report=FString::Printf(TEXT("KZMINENET GUEST_END start_hash=%08x hash=%08x depth=%.2f ore_start=%d ore=%d lamps=%d cargo=%.7g stock=%.7g werk_start=%d werk=%d swings=%d FINAL %s"),StartHash,S.MineAirHash(),S.MineSurface(X,Y),StartOre,S.Knollen[0].N,S.MinenLampen.Num(),RohInsgesamt(),(S.Lager[4]+S.Lager[5]).Num(),StartWerk,S.WerkZelle[0],Swings,Ok?TEXT("PASS"):TEXT("FAIL"));
				UE_LOG(LogTemp,Display,TEXT("%s"),*Report);Ok&=FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("MineNetGuestQA.txt")));ZumHaupt();N=16;T=0;}
			else if(N==16&&T>3){FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);N=99;}
		}return;
	}

	if (bHostTest)
	{
		if (N == 0 && T > 1) { Loesche(0); bHosten = true; Starte(0); S.Geld = FKzZahl(5000); S.Teile = FKzZahl(50); for (FKzZahl& Q : S.Lager) Q = FKzZahl(12); S.MineCarve(-6.f, -5.f, -5.f); S.MineCarve(-5.5f,-5.f,-5.f); N = 1; T = 0; } else if (N >= 1 && T > 8) { Aus(TEXT("Stand")); T = 0; if (++N > 12) { FPlatformMisc::RequestExit(false); } }
		if (N == 3 && T < .1f) { S.Offen = 1; S.Mischen(); }
	}
	else
	{
		if (N == 0 && T > 1) { if (!bVerbunden && !Gast()) { Geh(EKzSchirm::Mehr); N = 1; T = 0; } } else if (N == 1 && (Ruf.Funde.Num() || T > 6)) { UE_LOG(LogTemp, Display, TEXT("KZNETZ Gast findet %d Baustellen"), Ruf.Funde.Num()); O.Name = TEXT("Gast"); if (FString C; FParse::Param(FCommandLine::Get(), TEXT("KzOnline")) && FFileHelper::LoadFileToString(C, *(FPaths::ProjectSavedDir() / TEXT("code.txt")))) BeitreteCode(C); else Beitrete(TEXT("127.0.0.1")); N = 2; T = 0; } else if (N == 2 && bVerbunden && T > 1) { Aus(TEXT("angekommen")); Pos = S.AktOrt(0) + FVector(0, 3, .1); G0 = S.Griffe; N = 3; T = 0; }
		else if (N == 3) { if (Hand < 0 && Nah == 0) HandAn(0); if (T > 5) { HandAus(); auto Setz = [this](int32 Nr, int32 A, int32 Z) { BauAn(Nr); BauA = A; BauZiel = Z; bBauOk = true; BauKlick(); BauAn(-1); }; Setz(3, -1, 21 * Kz::BX + 18); Setz(0, -1, 13 * Kz::BX + 12); Setz(4, 21 * Kz::BX + 18, 13 * Kz::BX + 12); KaufW(4); KaufZ(1); N = 4; T = 0; } } else if (N == 4 && T > 1.5f) { Aus(TEXT("hat gearbeitet")); Pos = FVector(79, 0, .1f); N = 5; T = 0; } else if (N == 5) { if (Hand < 0 && Nah == 4) HandAn(4); if (T > 4) { HandAus(); N = 6; T = 0; } } else if (N == 6 && (S.Wahl.Num() || T > 12)) { UE_LOG(LogTemp, Display, TEXT("KZNETZ Gast Karten %d"), S.Wahl.Num()); if (S.Wahl.Num()) Karte(0); for (int32 E : AKzWelt::ModulGrenzen()) if (E > S.Gesetzt) { if (S.Setze(E, false)) Senden(TuKran, E, 0); break; } N = 7; T = 0; Losfahren(); } else if (N == 7 && T < 24) { if (InMine()) BotMine(Dt); if (T > 23) { HandAus(); Geh2 = FVector::ZeroVector; } } else if (N == 7 && T > 26) { Aus(TEXT("Ende")); N = 8; T = 0; ZumHaupt(); } else if (N == 8 && T > 5) { UE_LOG(LogTemp, Display, TEXT("KZNETZ Gast zurueck im Menue %d Modus %d"), Schirm == EKzSchirm::Haupt, (int32)GetNetMode()); N = 9; FPlatformMisc::RequestExit(false); }
	}
}
