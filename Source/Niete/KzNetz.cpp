#include "KzNetz.h"
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzKlang.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameSession.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Common/UdpSocketBuilder.h"
AKzNetz::AKzNetz() { bReplicates = true; bAlwaysRelevant = true; SetNetUpdateFrequency(30); PrimaryActorTick.bCanEverTick = false; }
void AKzNetz::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AKzNetz, Stand); DOREPLIFETIME(AKzNetz, Nr); DOREPLIFETIME(AKzNetz, Leute); DOREPLIFETIME(AKzNetz, Rausch); DOREPLIFETIME(AKzNetz, HandRausch); DOREPLIFETIME(AKzNetz, HaltT); DOREPLIFETIME(AKzNetz, GoldNr); DOREPLIFETIME(AKzNetz, bGold); DOREPLIFETIME(AKzNetz, GoldOrt);
}
static AKzSteuerung* Ich(const UObject* W) { for (FConstPlayerControllerIterator I = W->GetWorld()->GetPlayerControllerIterator(); I; ++I) if (AKzSteuerung* C = Cast<AKzSteuerung>(I->Get()); C && C->IsLocalController()) return C; return nullptr; }
void AKzNetz::AlleGriff_Implementation(int32 Wer, int32 I) { if (AKzSteuerung* C = Ich(this); C && C->Welt && Wer != C->MeineId() && I >= 0 && I < 7) C->Welt->Griff(I); }
void AKzNetz::AlleMelde_Implementation(const FString& T, const FString& K, float D) { if (AKzSteuerung* C = Ich(this)) { C->Melde(T, K, D); C->Ton((int32)EKzTon::Karte, 1, .6f); } }
void AKzNetz::AlleFeiern_Implementation(bool b) { if (AKzSteuerung* C = Ich(this); C && C->Welt && C->GetNetMode() == NM_Client) { if (b) C->Welt->Blitz(); else C->Welt->Feier(); C->Ton((int32)EKzTon::Stufe); } }

// ---------------------------------------------------------------- Suche im Netzwerk
static ISocketSubsystem* Sys() { return ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM); }
void FKzRuf::Aus() { if (S) { S->Close(); if (Sys()) Sys()->DestroySocket(S); S = nullptr; } Funde.Reset(); }
void FKzRuf::Rufe(const FString& Name, int32 L, int32 T)
{
	const double J = FPlatformTime::Seconds(); if (J - Letzt < 1 || !Sys()) return; Letzt = J; if (S && bHoert) Aus(); if (!S) { S = FUdpSocketBuilder(TEXT("KzRuf")).AsNonBlocking().WithBroadcast(); bHoert = false; } if (!S) return;
	const FTCHARToUTF8 U(*FString::Printf(TEXT("BTE1|%s|%d|%d"), *Name.Replace(TEXT("|"), TEXT(" ")), L, T)); TSharedRef<FInternetAddr> A = Sys()->CreateInternetAddr(); A->SetBroadcastAddress(); A->SetPort(RufPort); int32 G = 0; S->SendTo((const uint8*)U.Get(), U.Length(), G, *A);
}
void FKzRuf::Hoere()
{
	if (!Sys()) return; if (S && !bHoert) Aus(); if (!S) { S = FUdpSocketBuilder(TEXT("KzOhr")).AsNonBlocking().AsReusable().BoundToPort(RufPort); bHoert = true; } if (!S) return; uint32 N = 0; const double J = FPlatformTime::Seconds();
	for (int32 K = 0; K < 20 && S->HasPendingData(N); ++K)
	{
		uint8 B[512]; int32 G = 0; TSharedRef<FInternetAddr> A = Sys()->CreateInternetAddr(); if (!S->RecvFrom(B, 511, G, *A) || G < 5) break; B[G] = 0; TArray<FString> T; FString(UTF8_TO_TCHAR((const char*)B)).ParseIntoArray(T, TEXT("|"), false); if (T.Num() != 4 || T[0] != TEXT("BTE1")) continue;
		const FString W = A->ToString(false); FKzFund* F = Funde.FindByPredicate([&](const FKzFund& X) { return X.Adresse == W; }); if (!F) F = &Funde.AddDefaulted_GetRef(); F->Adresse = W; F->Name = T[1].Left(20); F->Leute = FCString::Atoi(*T[2]); F->Turm = FCString::Atoi(*T[3]); F->Zeit = J; if (Funde.Num() > 12) Funde.RemoveAt(0);
	}
	Funde.RemoveAll([J](const FKzFund& F) { return J - F.Zeit > 4; });
}
FString FKzRuf::EigeneAdresse() { bool b = false; return Sys() ? Sys()->GetLocalHostAddr(*GLog, b)->ToString(false) : FString(); }

// ---------------------------------------------------------------- Steuerung: hosten, beitreten, abgleichen
FString AKzSteuerung::NetzFehler;
bool AKzSteuerung::Gast() const { return GetNetMode() == NM_Client; }
bool AKzSteuerung::Offen() const { return GetNetMode() == NM_ListenServer; }
int32 AKzSteuerung::MeineId() const { return PlayerState ? PlayerState->GetPlayerId() : -1; }
AKzSteuerung* AKzSteuerung::Chef() const { return Ich(this); }
void AKzSteuerung::NetzStart()
{
	static bool bEinmal = false; if (bEinmal || !GEngine) return; bEinmal = true;
	GEngine->OnNetworkFailure().AddLambda([](UWorld*, UNetDriver*, ENetworkFailure::Type T, const FString&) { NetzFehler = T == ENetworkFailure::PendingConnectionFailure ? TEXT("Verbindung nicht möglich. Läuft das Spiel des Gastgebers und stimmt die Adresse?") : TEXT("Die Verbindung zum Gastgeber ist weg. Der Stand liegt sicher bei ihm."); });
	GEngine->OnTravelFailure().AddLambda([](UWorld*, ETravelFailure::Type, const FString&) { if (NetzFehler.IsEmpty()) NetzFehler = TEXT("Verbindung nicht möglich."); });
}
bool AKzSteuerung::Oeffnen()
{
	if (Offen()) return true; if (GetNetMode() != NM_Standalone || Platz < 0) return false; FURL U = GetWorld()->URL; U.Port = FKzRuf::Port; const bool b = GetWorld()->Listen(U); if (b) { if (!Netz) Netz = GetWorld()->SpawnActor<AKzNetz>(); Melde(TEXT("Deine Baustelle ist offen"), TEXT("Freunde im selben Netzwerk sehen sie unter „Mehrspieler“."), 6); } else Melde(TEXT("Öffnen hat nicht geklappt"), TEXT("Port 7777 ist vielleicht schon belegt."), 6);
	UE_LOG(LogTemp, Display, TEXT("KZNETZ offen %d Modus %d"), b, (int32)GetNetMode()); ++UIStand; return b;
}
void AKzSteuerung::Beitrete(const FString& A) { FString Z = A.TrimStartAndEnd(); if (Z.IsEmpty()) return; for (TCHAR X : Z) if (!FChar::IsAlnum(X) && !FString(TEXT(".:-[]")).Contains(FString::Chr(X))) { NetzFehler = TEXT("Das ist keine gültige Adresse."); ++UIStand; return; } if (!Z.Contains(TEXT(":"))) Z += TEXT(":7777"); O.Adresse = A.TrimStartAndEnd(); OptionenSichern(); Ruf.Aus(); NetzFehler.Empty(); NetzInfo = TEXT("Verbinde mit ") + Z + TEXT(" ..."); ++UIStand; ClientTravel(Z, TRAVEL_Absolute); }
static bool Gleich(const FString& A, const FString& B) { return A.Equals(B, ESearchCase::CaseSensitive); }
void AKzSteuerung::ServerOrt_Implementation(FVector_NetQuantize10 P, float D, uint8 Z, int8 H) { if (P.ContainsNaN() || P.GetAbsMax() > 1e5 || !FMath::IsFinite(D)) return; Fern.Ort = P; Fern.Dreh = D; Fern.Zeug = FMath::Min<int32>(Z, Kz::ZeugZahl + 1); Fern.Hand = (int8)FMath::Clamp<int32>(H, -1, 16); }
void AKzSteuerung::ServerName_Implementation(const FString& N)
{
	const bool bNeu = Fern.Name.IsEmpty(); Fern.Name = N.Left(16).Replace(TEXT("\n"), TEXT(" ")); if (Fern.Name.IsEmpty()) Fern.Name = TEXT("Arbeiter"); if (AKzSteuerung* C = Chef(); bNeu && C && C->Netz) C->Netz->AlleMelde(Fern.Name + TEXT(" baut jetzt mit"), FString(), 4);
}
void AKzSteuerung::ServerTu_Implementation(uint8 Art, int32 A, int32 B) { AKzSteuerung* C = Chef(); if (!C || C->Platz < 0) return; if (Art == TuGriff) { const double J = FPlatformTime::Seconds(); if (J - LetzterGriff < .05) return; LetzterGriff = J; } C->Tue((ETu)Art, A, B, this); }
void AKzSteuerung::Tue(ETu Art, int32 A, int32 B, AKzSteuerung* Wer) // laeuft nur beim Gastgeber
{
	switch (Art)
	{
	case TuGriff: if (A >= 0 && A < 7 && B >= 0 && B < Kz::ZeugZahl && (S.Zeug & (1 << B))) { S.Handgriff(A, B); if (Netz) Netz->AlleGriff(Wer->MeineId(), A); } break;
	case TuBau: { const int32 Q = A / 10000, V = A % 10000; if (A < 0 || B < 0 || B >= Kz::BX * Kz::BY || V >= Kz::BX * Kz::BY) break; if (Q < Kz::WerkZahl) S.BaueM(Q, B); else if (Q == Kz::BaBand) S.BaueBand(V, B); else if (Q == Kz::BaWeiche) S.BaueWeiche(B); else if (Q == Kz::BaSchieb) S.Schieb(V, B); else if (Q == Kz::BaWeg) S.Reiss(B); else if (Q == Kz::BaDampf) S.BaueDampf(B); StandT = 0; } break;
	case TuMasch: if (A >= 0 && A < Kz::BX * Kz::BY && B > 0 && B <= 100000) S.KaufeM(S.MaschineBei(A), B); break;
	case TuFuell: if (A >= 0 && A < Kz::BX * Kz::BY) S.Fuell(S.MaschineBei(A)); break;
	case TuPlan: S.NachPlan(); StandT = 0; break;
	case TuWerk: if (A >= 0 && A < Kz::WerkZahl && B > 0 && B <= 100000) S.Kaufe(A, B); break;
	case TuVerb: if (A >= 0 && A < Kz::VerbZahl) S.KaufeVerb(A); break;
	case TuGeraet: if (S.KaufeGeraet(A) && Netz && S.Ger[A] == 1) Netz->AlleMelde(FString(TEXT("Neues Gerät: ")) + Kz::Geraet[A].N, Kz::GeraetKurz[A], 5); break;
	case TuBaum: if (A >= 0 && A < Kz::BaumZahl) S.KaufeBaum(A); break;
	case TuKarte: if (S.Wahl.IsValidIndex(A) && S.Wahl[A].K == B) { const FKzWahl W = S.Wahl[A]; S.NimmKarte(A); if (Netz) Netz->AlleMelde(Kz::KartenName[W.K], Wer->Fern.Name + TEXT(": ") + Kz::KartenText(W.K, W.A), 4); } break;
	case TuZeug: if (S.KaufeZeug(A) && Netz) Netz->AlleMelde(FString(TEXT("Neues Werkzeug: ")) + Kz::Zeug[A].N, Kz::Zeug[A].T, 5); break;
	case TuGold: if (Welt->GoldDa()) { Welt->GoldEnde(true); const FString T = S.GoldNehmen(); if (Netz) Netz->AlleMelde(T, Wer->Fern.Name + (S.NeuDa(3) ? TEXT(" hat die Kiste geöffnet") : TEXT(" hat die goldene Niete erwischt")), 4); } break;
	case TuSchnitt: if (S.Steht() && !S.bSchnitt) { const FKzZahl X = S.FeierLohn(); S.Schneide(1); HaltT = S.Turm ? 18 : 50; StandT = 0; if (Netz) Netz->AlleMelde(TEXT("Der Turm ist eröffnet!"), Kz::Fmt(X) + TEXT(" Francs von den Gästen"), 6); } break;
	case TuLack: if (S.Ger[Kz::GLack]) { S.Lack = FMath::Clamp(A, 0, Kz::LackZahl - 1); StandT = 0; } break;
	case TuWeiter: if (S.Steht()) { S.Schneide(.5); S.bHalt = false; HaltT = 0; } break;
	case TuPolier: S.bPolier = A > 0; break;
	case TuGrab: S.Grabe(((A & 4095) - 2000) / 100.f, B / 100.f, FMath::Clamp(A >> 12, 0, Kz::GTief)); break;
	case TuHack: if (S.Knollen.IsValidIndex(A)) { const int32 W = S.Knollen[A].W; Wer->Korb[W] = Wer->Korb[W] + S.Hacke(A, S.KorbMax() - (Wer->Korb[0] + Wer->Korb[1])); S.EdelFund = FKzZahl(); } break;
	case TuLade: S.Lade(Wer->Korb); break;
	case TuAus: S.LadeAus(); break;
	case TuFahr: S.Fahre(A > 0); StandT = 0; break;
	case TuKran: S.Setze(A, B > 0); StandT = 0; break;
	case TuKranArt: S.bKranSelbst = A > 0; StandT = 0; break;
	}
}
void AKzSteuerung::Senden(ETu Art, int32 A, int32 B) { ServerTu((uint8)Art, A, B); if (Art != TuGriff) Sperre = .4f; }
void AKzSteuerung::Abgleich(float Dt)
{
	NetzT -= Dt; StandT -= Dt; Sperre -= Dt;
	if (Offen() && Netz)
	{
		if (NetzT <= 0) { NetzT = 1 / 30.f; TArray<FKzMit> L; for (FConstPlayerControllerIterator I = GetWorld()->GetPlayerControllerIterator(); I; ++I) if (AKzSteuerung* C = Cast<AKzSteuerung>(I->Get())) { FKzMit M = C->Fern; if (C == this) { M.Name = O.Name; M.Ort = Pos; M.Dreh = bFahrt ? AKzWelt::WagenG[InMine()] : Blick.Yaw; M.Zeug = ZeugBild(); M.Hand = bFahrt ? 16 : Hand; } else if (M.Name.IsEmpty()) continue; M.Id = C->MeineId(); L.Add(M); } if (L.Num() < Netz->Leute.Num()) Melde(TEXT("Ein Mitspieler ist gegangen"), FString(), 3); Netz->Leute = MoveTemp(L); }
		if (StandT <= 0) { StandT = .3f; Netz->Stand = S.Packen(); ++Netz->Nr; Netz->Rausch = S.Rausch; Netz->HandRausch = S.HandRausch; Netz->HaltT = HaltT; Netz->bGold = Welt->GoldDa(); if (Welt->GoldDa() && Netz->GoldOrt != Welt->GoldP) { Netz->GoldOrt = Welt->GoldP; ++Netz->GoldNr; } } Ruf.Rufe(O.Name, Netz->Leute.Num(), S.Turm);
	}
	if (Gast())
	{
		if (!Netz) { for (TActorIterator<AKzNetz> I(GetWorld()); I; ++I) { Netz = *I; break; } if (Netz) ServerName(O.Name); }
		if (NetzT <= 0) { NetzT = .05f; ServerOrt(Pos, bFahrt ? AKzWelt::WagenG[InMine()] : Blick.Yaw, (uint8)ZeugBild(), (int8)(bFahrt ? 16 : Hand)); }
		if (Netz && Netz->Nr != NetzNr && Sperre <= 0)
		{
			NetzNr = Netz->Nr; FKzStand N; if (N.Laden(Netz->Stand)) { N.Menge = S.Menge; N.Schwung = S.Schwung; N.bSpiegel = true; N.Rausch = Netz->Rausch; N.HandRausch = Netz->HandRausch; for (int32 I = 0; I < Kz::WerkZahl; ++I) N.Stau[I] = S.Stau[I]; N.Uebernimm(S); S = MoveTemp(N); HaltT = Netz->HaltT; if (!bVerbunden) { bVerbunden = true; Welt->Neu(S); DingStand = Kz::DingeUnter(S.Rekord); ++UIStand; Melde(TEXT("Willkommen auf der Baustelle!"), TEXT("Ihr teilt euch Lager, Francs und Turm."), 5); UE_LOG(LogTemp, Display, TEXT("KZNETZ verbunden")); } }
			if (Netz->bGold && Netz->GoldNr != GoldNr) { GoldNr = Netz->GoldNr; Welt->GoldSetze(Netz->GoldOrt); } else if (!Netz->bGold && Welt->GoldDa()) Welt->GoldEnde(false);
		}
	}
	// Figuren an die Welt geben
	if (bGestelltFig) return; const int32 Id = MeineId(); TArray<FKzMit> Leer; const TArray<FKzMit>& L = Netz ? Netz->Leute : Leer; Welt->Figuren.RemoveAll([&](const FKzFigur& F) { return F.Id != -7 && !L.ContainsByPredicate([&](const FKzMit& M) { return M.Id == F.Id; }); });
	auto Gib = [&](int32 I, const FString& N, const FVector& P, float D, int32 Z, int32 H, bool bIch) { FKzFigur* F = Welt->Figuren.FindByPredicate([I](const FKzFigur& X) { return X.Id == I; }); if (!F) { F = &Welt->Figuren.AddDefaulted_GetRef(); F->Id = I; F->Ist = P; F->Dreh = D; } F->Name = N; F->Soll = P; F->SollDreh = D; F->Zeug = Z; F->Hand = H; F->bIch = bIch; };
	Gib(-7, O.Name, Pos, bKran ? KranBl.Yaw : Blick.Yaw, ZeugBild(), Hand, true); for (const FKzMit& M : L) if (M.Id != Id) Gib(M.Id, M.Name, M.Ort, M.Dreh, M.Zeug, M.Hand, false);
}
