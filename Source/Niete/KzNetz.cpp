#include "KzNetz.h"
#include "KzNetSnapshot.h"
#include "KzOnline.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzKlang.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "NetDriverEOS.h"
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
	Super::GetLifetimeReplicatedProps(OutLifetimeProps); DOREPLIFETIME(AKzNetz, Bus); DOREPLIFETIME(AKzNetz, Stand); DOREPLIFETIME(AKzNetz, Nr); DOREPLIFETIME(AKzNetz, Leute); DOREPLIFETIME(AKzNetz, Rausch); DOREPLIFETIME(AKzNetz, HandRausch); DOREPLIFETIME(AKzNetz, HaltT); DOREPLIFETIME(AKzNetz, GoldNr); DOREPLIFETIME(AKzNetz, bGold); DOREPLIFETIME(AKzNetz, GoldOrt); DOREPLIFETIME(AKzNetz,KranPose); DOREPLIFETIME(AKzNetz,KranBediener);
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
	const FTCHARToUTF8 U(*FString::Printf(TEXT("BTE190|%s|%d|%d|%s"), *Name.Replace(TEXT("|"), TEXT(" ")), L, T, FKzOnline::Get().MeinCode().IsEmpty() ? TEXT("") : *FKzOnline::Get().Adresse())); TSharedRef<FInternetAddr> A = Sys()->CreateInternetAddr(); A->SetBroadcastAddress(); A->SetPort(RufPort); int32 G = 0; S->SendTo((const uint8*)U.Get(), U.Length(), G, *A);
}
void FKzRuf::Hoere()
{
	if (!Sys()) return; if (S && !bHoert) Aus(); if (!S) { S = FUdpSocketBuilder(TEXT("KzOhr")).AsNonBlocking().AsReusable().BoundToPort(RufPort); bHoert = true; } if (!S) return; uint32 N = 0; const double J = FPlatformTime::Seconds();
	for (int32 K = 0; K < 20 && S->HasPendingData(N); ++K)
	{
		uint8 B[512]; int32 G = 0; TSharedRef<FInternetAddr> A = Sys()->CreateInternetAddr(); if (!S->RecvFrom(B, 511, G, *A) || G < 5) break; B[G] = 0; TArray<FString> T; FString(UTF8_TO_TCHAR((const char*)B)).ParseIntoArray(T, TEXT("|"), false); if (T.Num() < 4 || T[0] != TEXT("BTE190")) continue;
		const FString W = T.Num() > 4 && T[4].StartsWith(TEXT("EOS:")) ? T[4] : A->ToString(false); FKzFund* F = Funde.FindByPredicate([&](const FKzFund& X) { return X.Adresse == W; }); if (!F) F = &Funde.AddDefaulted_GetRef(); F->Adresse = W; F->Name = T[1].Left(20); F->Leute = FCString::Atoi(*T[2]); F->Turm = FCString::Atoi(*T[3]); F->Zeit = J; if (Funde.Num() > 12) Funde.RemoveAt(0);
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
	// Exercise the real Unreal URL parser without EOS credentials or a network call.
	const FURL Probe(nullptr, TEXT("[EOS:0123456789abcdef0123456789abcdef]"), TRAVEL_Absolute);
	UE_LOG(LogTemp, Display, TEXT("KZONLINE URL-PARSE %d"), Probe.Valid && Probe.Host == TEXT("EOS:0123456789abcdef0123456789abcdef"));

	GEngine->OnNetworkFailure().AddLambda([](UWorld*, UNetDriver*, ENetworkFailure::Type T, const FString&) { NetzFehler = T == ENetworkFailure::PendingConnectionFailure ? TEXT("Verbindung nicht möglich. Läuft das Spiel des Gastgebers und stimmt die Adresse?") : TEXT("Die Verbindung zum Gastgeber ist weg. Der Stand liegt sicher bei ihm."); });
	GEngine->OnTravelFailure().AddLambda([](UWorld*, ETravelFailure::Type, const FString&) { if (NetzFehler.IsEmpty()) NetzFehler = TEXT("Verbindung nicht möglich."); });
}
bool AKzSteuerung::Oeffnen()
{
	if (Offen()) return true; if (GetNetMode() != NM_Standalone || Platz < 0 || bOeffnet) return false; FKzOnline& X = FKzOnline::Get(); if (!X.Kann()) return Horche(FString());
	bOeffnet = true; Melde(TEXT("Deine Baustelle wird geöffnet"), TEXT("Dein Code kommt gleich ..."), 20); TWeakObjectPtr<AKzSteuerung> Ich0(this); X.Code([Ich0](const FString& C) { if (AKzSteuerung* A = Ich0.Get()) { A->bOeffnet = false; A->Horche(C); } else FKzOnline::Get().Schliesse(); }); return true;
}
bool AKzSteuerung::Horche(const FString& C)
{
	if (GetNetMode() != NM_Standalone || Platz < 0) { FKzOnline::Get().Schliesse(); return false; }
	FString Code = C;
	FURL U = GetWorld()->URL; U.Port = FKzRuf::Port;
	if (Code.IsEmpty()) U.AddOption(TEXT("bUseIPSockets"));
	const bool b = GetWorld()->Listen(U);
	if (!b && !Code.IsEmpty()) { FKzOnline::Get().Schliesse(); return Horche(FString()); }
	// Unreal can fall back to an IP driver even if Listen succeeded. In that case
	// discard the EOS lobby rather than advertise a code that cannot be joined.
	if (b && !Code.IsEmpty())
	{
		const UNetDriverEOS* Fahrer = Cast<UNetDriverEOS>(GetWorld()->GetNetDriver());
		if (!Fahrer || Fahrer->bIsPassthrough)
		{
			UE_LOG(LogTemp, Warning, TEXT("KZONLINE EOS-NetDriver nicht aktiv; IP-Fallback"));
			FKzOnline::Get().Schliesse(); Code.Empty();
		}
	}
	if (b)
	{
		if (!Netz) Netz = GetWorld()->SpawnActor<AKzNetz>();
        BusInit();
		if (!Code.IsEmpty())
		{
			Melde(TEXT("Dein Code: ") + FKzOnline::Schoen(Code), TEXT("Schick ihn deinen Freunden. Er steht auch in der Pause."), 20);
			if (FParse::Param(FCommandLine::Get(), TEXT("KzOnline"))) FFileHelper::SaveStringToFile(Code, *(FPaths::ProjectSavedDir() / TEXT("code.txt")));
		}
		else Melde(TEXT("Deine Baustelle ist offen"), FKzOnline::Get().Kann() ? TEXT("Online-Code gerade nicht verfügbar. Freunde können per IP oder im selben Netzwerk mitbauen.") : TEXT("Freunde im selben Netzwerk sehen sie unter Mehrspieler."), 8);
	}
	else Melde(TEXT("Öffnen hat nicht geklappt"), TEXT("Port 7777 ist vielleicht schon belegt."), 6);
	UE_LOG(LogTemp, Display, TEXT("KZNETZ offen %d Modus %d online %d"), b, (int32)GetNetMode(), !Code.IsEmpty()); ++UIStand; return b;
}
void AKzSteuerung::Reise(const FString& Z)
{
	const bool bEOS = Z.StartsWith(TEXT("EOS:"));
	// UE 5.9 parses a bare EOS:PUID as a protocol, not the host. Mirror
	// FOnlineSessionEOS::GetResolvedConnectString: the brackets preserve Host.
	const FString Ziel = bEOS ? FString::Printf(TEXT("[%s]"), *Z) : Z;
	if (bEOS)
	{
		const FURL Probe(nullptr, *Ziel, TRAVEL_Absolute);
		if (!Probe.Valid || Probe.Host != Z)
		{
			NetzInfo.Empty(); NetzFehler = TEXT("Ungültige Online-Adresse."); ++UIStand;
			UE_LOG(LogTemp, Warning, TEXT("KZONLINE EOS-URL konnte nicht geparst werden"));
			return;
		}
	}
	Ruf.Aus(); NetzFehler.Empty(); NetzInfo = bEOS ? FString(TEXT("Baustelle gefunden, verbinde ...")) : TEXT("Verbinde mit ") + Z + TEXT(" ...");
	++UIStand; ClientTravel(Ziel, TRAVEL_Absolute);
}
void AKzSteuerung::BeitreteCode(const FString& T)
{
	if (!NetzInfo.IsEmpty() && NetzFehler.IsEmpty()) return; // one pending lookup or travel at a time
	const FString C = FKzOnline::Lies(T); if (C.IsEmpty()) { NetzFehler = TEXT("Der Code hat sechs Zeichen, zum Beispiel ABC 234."); ++UIStand; return; } if (!FKzOnline::Get().Kann()) { NetzFehler = TEXT("Online spielen ist in dieser Fassung nicht eingerichtet."); ++UIStand; return; }
	NetzFehler.Empty(); NetzInfo = TEXT("Suche die Baustelle ..."); ++UIStand; TWeakObjectPtr<AKzSteuerung> Ich0(this); FKzOnline::Get().Suche(C, [Ich0](const FString& Z) { AKzSteuerung* A = Ich0.Get(); if (!A || A->Schirm != EKzSchirm::Mehr) return; if (!Z.IsEmpty()) { A->Reise(Z); return; } A->NetzInfo.Empty(); NetzFehler = FKzOnline::Get().Lage() == FKzOnline::ELage::Bereit ? TEXT("Zu diesem Code gibt es keine offene Baustelle. Stimmt er, und habt ihr dieselbe Version?") : TEXT("Online ist gerade nicht erreichbar. Prüfe deine Internetverbindung."); ++A->UIStand; });
}
void AKzSteuerung::Beitrete(const FString& A)
{
	if (!NetzInfo.IsEmpty() && NetzFehler.IsEmpty()) return;
	FString Z = A.TrimStartAndEnd(); if (Z.IsEmpty()) return;
	// Also accept the bracketed connect string copied from an EOS session.
	if (Z.StartsWith(TEXT("[EOS:")) && Z.EndsWith(TEXT("]"))) Z = Z.Mid(1, Z.Len() - 2);
	if (Z.StartsWith(TEXT("EOS:"))) Z = TEXT("EOS:") + Z.Mid(4);
	 for (TCHAR X : Z) if (!FChar::IsAlnum(X) && !FString(TEXT(".:-[]")).Contains(FString::Chr(X))) { NetzFehler = TEXT("Das ist keine gültige Adresse."); ++UIStand; return; }
	if (Z.StartsWith(TEXT("EOS:"))) { TWeakObjectPtr<AKzSteuerung> Ich0(this); NetzFehler.Empty(); NetzInfo = TEXT("Suche die Baustelle ..."); ++UIStand; FKzOnline::Get().Anmelden([Ich0, Z](bool b) { AKzSteuerung* S0 = Ich0.Get(); if (!S0 || S0->Schirm != EKzSchirm::Mehr) return; if (b) { S0->Reise(Z); return; } S0->NetzInfo.Empty(); NetzFehler = TEXT("Online ist gerade nicht erreichbar. Prüfe deine Internetverbindung."); ++S0->UIStand; }); return; }
	if (!Z.Contains(TEXT(":"))) Z += TEXT(":7777"); O.Adresse = A.TrimStartAndEnd(); OptionenSichern(); Reise(Z);
}
static bool Gleich(const FString& A, const FString& B) { return A.Equals(B, ESearchCase::CaseSensitive); }
// Do not accept arbitrary world-sized ropes, NaNs, or a rig outside the mine.
static FKzWinchNet SichereWinde(const FKzWinchNet& W,const FVector& P,int32 Saat)
{
	if(!W.Sichtbar()||W.Saat!=Saat||P.X<4000||W.Basis.ContainsNaN()||W.Kopf.ContainsNaN()||W.Haken.ContainsNaN()||!FMath::IsFinite(W.Winkel))return FKzWinchNet();
	const FVector M=AKzWelt::MineO(),B=W.Basis-M,K=W.Kopf-M,H=W.Haken-M;
	auto Garten=[](const FVector& Q){return Q.X>=-14.5&&Q.X<=8.6&&FMath::Abs(Q.Y)<=11.3;};
	if(!Garten(B)||!Garten(K)||!Garten(H)||FMath::Abs(B.Z)>.05||FMath::Abs(K.Z-2.55)>.05||H.Z<-500.1||H.Z>K.Z+.03||FVector::Dist2D(B,K)>28||FVector::Dist2D(K,H)>.06)return FKzWinchNet();
	if(W.Fahrt()&&(FVector::Dist2D(W.Haken,P)>.6||(W.Phase>0&&FMath::Abs(W.Haken.Z-P.Z-.78)>.18)))return FKzWinchNet();
	FKzWinchNet Out=W;Out.Winkel=FRotator::NormalizeAxis(W.Winkel);return Out;
}
FKzWinchNet AKzSteuerung::WindenNetzPose() const
{
	FKzWinchNet W;if(!Welt||!InMine()||!Welt->bWindeSicht)return W;W.Phase=bSeil?(uint8)FMath::Clamp(SeilPhase,0,3):4;W.Saat=S.GSaat;W.Basis=Welt->WindeBasis;W.Kopf=Welt->WindeKopf;W.Haken=Welt->WindeHaken;W.Winkel=Welt->WindeWinkel;return SichereWinde(W,Pos,S.GSaat);
}
void AKzSteuerung::ServerOrt_Implementation(FVector_NetQuantize10 P, float D, uint8 Z, int8 H, const FKzWinchNet& W) { if (P.ContainsNaN() || P.GetAbsMax() > 1e5 || !FMath::IsFinite(D)) return; if(const AKzSteuerung* C=Chef();C&&C->BusAktiv()){if(KzBusSeats::Find(C->Netz->Bus.Sitze,MeineId())>=0){P=FVector_NetQuantize10(C->Netz->Bus.Ort);D=C->Netz->Bus.Dreh;H=16;}else if(H==16)return;} Fern.Ort=P; Fern.Dreh=D; Fern.Zeug=FMath::Min<int32>(Z,Kz::ZeugAlle-1); Fern.Hand=(int8)FMath::Clamp<int32>(H,-1,16); if(const AKzSteuerung* C=Chef())Fern.Winde=SichereWinde(W,P,C->S.GSaat);else Fern.Winde=FKzWinchNet(); }
void AKzSteuerung::ServerName_Implementation(const FString& N)
{
	const bool bNeu = Fern.Name.IsEmpty(); Fern.Name = N.Left(16).Replace(TEXT("\n"), TEXT(" ")); if (Fern.Name.IsEmpty()) Fern.Name = TEXT("Arbeiter"); if (AKzSteuerung* C = Chef(); bNeu && C && C->Netz) C->Netz->AlleMelde(Fern.Name + TEXT(" baut jetzt mit"), FString(), 4);
}
void AKzSteuerung::ServerTu_Implementation(uint8 Art, int32 A, int32 B) { AKzSteuerung* C = Chef(); if (!C || C->Platz < 0) return; if (Art == TuGriff) { const double J = FPlatformTime::Seconds(); if (J - LetzterGriff < .05) return; LetzterGriff = J; } C->Tue((ETu)Art, A, B, this); }
void AKzSteuerung::Tue(ETu Art, int32 A, int32 B, AKzSteuerung* Wer) // laeuft nur beim Gastgeber
{
	switch (Art)
	{
	case TuGriff: {
        int32 Job=A,H=-1;if(A>=7&&A<7+FKzStand::HandWerkMax*4){H=(A-7)/4;Job=(A-7)%4;if(!S.HatHandWerk(H)||FKzStand::HandStaffStation(Job)!=(H&1))break;}
        else if(A>=7)break;
        if (Job>=0&&Job<7&&B>=0&&B<Kz::ZeugZahl&&(S.Zeug&(1<<B))) {S.Handgriff(Job,B);if(Netz)Netz->AlleGriff(Wer->MeineId(),Job);} } break;
	case TuBau: { int32 Q,V,Dreh; if(!Kz::BauNetzLesen(A,B,Q,V,Dreh))break; if (Q < Kz::WerkZahl) S.BaueM(Q, B, FMath::Max(0,Dreh)); else if(Kz::IstHandBau(Q))S.BaueHandWerk(Q==Kz::BaHandBank?1:0,B,FMath::Max(0,Dreh)); else if (Q == Kz::BaBand) S.BaueBand(V, B); else if (Q == Kz::BaWeiche) S.BaueWeiche(B); else if (Q == Kz::BaSchieb) S.Schieb(V, B, Dreh); else if (Q == Kz::BaWeg) S.Reiss(B); else if (Q == Kz::BaDampf) S.BaueDampf(B); StandT = 0; } break;
	case TuMasch: if (A >= 0 && A < Kz::BX * Kz::BY && B > 0 && B <= 100000) S.KaufeM(S.MaschineBei(A), B); break;
	case TuFuell: if (A >= 0 && A < Kz::BX * Kz::BY) S.Fuell(S.MaschineBei(A)); break;
	case TuPlan: S.NachPlan(); StandT = 0; break;
	case TuWerk: if (A >= 0 && A < Kz::WerkZahl && B > 0 && B <= 100000) S.Kaufe(A, B); break;
	case TuVerb: if (A >= 0 && A < Kz::VerbZahl) S.KaufeVerb(A); break;
	case TuGeraet: if (S.KaufeGeraet(A) && Netz && (S.Ger[A] == 1 || A >= Kz::GSchaufel)) Netz->AlleMelde(GeraetNeu(A), Kz::GeraetKurz[A], 5); break;
	case TuBaum: if (A >= 0 && A < Kz::BaumZahl) S.KaufeBaum(A); break;
	case TuKarte: if (S.Wahl.IsValidIndex(A) && S.Wahl[A].K == B) { const FKzWahl W = S.Wahl[A]; S.NimmKarte(A); if (Netz) Netz->AlleMelde(Kz::KartenName[W.K], Wer->Fern.Name + TEXT(": ") + Kz::KartenText(W.K, W.A), 4); } break;
	case TuZeug: if (S.KaufeZeug(A) && Netz) Netz->AlleMelde(FString(TEXT("Neues Werkzeug: ")) + Kz::Zeug[A].N, Kz::Zeug[A].T, 5); break;
	case TuGold: if (Welt->GoldDa()) { Welt->GoldEnde(true); const FString T = S.GoldNehmen(); if (Netz) Netz->AlleMelde(T, Wer->Fern.Name + (S.NeuDa(3) ? TEXT(" hat die Kiste geöffnet") : TEXT(" hat die goldene Niete erwischt")), 4); } break;
	case TuSchnitt: if (S.Steht() && !S.bSchnitt) { const FKzZahl X = S.FeierLohn(); S.Schneide(1); HaltT = S.Turm ? 18 : 50; StandT = 0; if (Netz) Netz->AlleMelde(TEXT("Der Turm ist eröffnet!"), Kz::Fmt(X) + TEXT(" Francs von den Gästen"), 6); } break;
	case TuLack: if (S.Ger[Kz::GLack]) { S.Lack = FMath::Clamp(A, 0, Kz::LackZahl - 1); StandT = 0; } break;
	case TuMineWorkerMode: if(S.MineWorkerSet(A,B)){StandT=0;} break;
	case TuSkill: if(S.SkillKaufen(A)){StandT=0;if(Netz)Netz->AlleMelde(TEXT("Skill freigeschaltet"),Kz::Skills[A].Name,3);} break;
 case TuTrainStart: break; // old amount-based protocol disabled; use authoritative input replay
 case TuTrain: break; // do not accept XP amounts from any guest
 case TuLampe: if(S.LampeSetzen(Wer->Fern.Ort)){StandT=0;} break;
 case TuFracht: {const FVector P=Wer->Fern.Ort;if(P.X>4000&&FMath::Abs(P.Y-AKzWelt::MineO().Y)<75){bool Changed=false;if(P.Z< -1.8){if(S.FrachtPhase==FKzStand::FrachtOben&&(Wer->Korb[0]+Wer->Korb[1]).M>0)Changed=S.FrachtRufen(P);else if(S.FrachtPhase==FKzStand::FrachtUnten)Changed=S.FrachtLaden(Wer->Korb,P).M>0;}else if(S.FrachtNahOben(P)){Changed=S.FrachtRueckruf(P);if(!Changed)Changed=S.FrachtEntladen().M>0;}if(Changed){StandT=0;Wer->ClientKorb(Wer->Korb[0].M,Wer->Korb[0].E,Wer->Korb[1].M,Wer->Korb[1].E);}}} break;
 case TuWeiter: if (S.Steht()) { S.Schneide(.5); S.bHalt = false; HaltT = 0; } break;
	case TuPolier: S.bPolier = A > 0; break;
	case TuGrab: {const float X=((A&4095)-2000)/100.f,Y=B/100.f;const int32 Be=FMath::Clamp(A>>12,0,Kz::GTief);const FVector P=AKzWelt::MineO()+FVector(X,Y,-.05f*Be);if(Wer->Fern.Ort.X>4000&&FVector::Dist(P,Wer->Fern.Ort+FVector(0,0,1.12))<4.f&&S.Grabe(X,Y,Be))StandT=0;} break;
	case TuHack: { // The host owns both the shared deposit and each player's basket.
		if(S.Knollen.IsValidIndex(A)&&Wer->Fern.Ort.X>4000){const FKzKnolle& K=S.Knollen[A];const FVector Q=AKzWelt::MineO()+FVector(K.X,K.Y,K.Z);
			if(FVector::Dist(Q,Wer->Fern.Ort+FVector(0,0,1.12))<4.f){const int32 W=K.W;const FKzZahl X=S.Hacke(A,S.KorbMax()-(Wer->Korb[0]+Wer->Korb[1]));Wer->Korb[W]=Wer->Korb[W]+X;if(X.M>0)StandT=0;S.EdelFund=FKzZahl();}}
		Wer->ClientKorb(Wer->Korb[0].M,Wer->Korb[0].E,Wer->Korb[1].M,Wer->Korb[1].E);break;}
	case TuLade: if(BusAktiv()&&(Netz->Bus.Zone!=1||FMath::Abs(Netz->Bus.Tempo)>3||KzBusSeats::Find(Netz->Bus.Sitze,Wer->MeineId())>=0||FVector::Dist2D(Wer->Fern.Ort,AKzWelt::AutoOrt(true,1))>3))break; S.Lade(Wer->Korb);StandT=0;Wer->ClientKorb(Wer->Korb[0].M,Wer->Korb[0].E,Wer->Korb[1].M,Wer->Korb[1].E);break;
	case TuAus: if(BusAktiv()&&(Netz->Bus.Zone!=0||FMath::Abs(Netz->Bus.Tempo)>3||KzBusSeats::Find(Netz->Bus.Sitze,Wer->MeineId())>=0||FVector::Dist2D(Wer->Fern.Ort,AKzWelt::AutoOrt(false,1))>3||Netz->Bus.Ort.X<58||Netz->Bus.Ort.X>136||FMath::Abs(Netz->Bus.Ort.Y)>48))break; S.LadeAus(); break;
	case TuHandStaffHire: if(S.HandStaffHire(A)){StandT=0;if(Netz)Netz->AlleMelde(TEXT("Werkstattmitarbeiter eingestellt"),Wer->Fern.Name,3);}break;
	case TuHandStaffAssign: if(S.HandStaffAssign(A,B))StandT=0;break;
	case TuMineTravelBegin: if(BusAktiv())break; if(A==S.MinePlotActive&&Wer->Fern.Ort.X<=4000){Wer->MinePlotReservation=A;Wer->ClientMineTravel(A);}else Wer->ClientMineTravel(-1);break;
	case TuMineTravelCancel: if(Wer->Fern.Ort.X<=4000)Wer->MinePlotReservation=0;break;
	case TuFahr: if(BusAktiv())break; if(A>0){if(Wer->MinePlotReservation!=S.MinePlotActive){Wer->ClientMineTravel(-1);break;}}else Wer->MinePlotReservation=0; S.Fahre(A>0);StandT=0; break;
	case TuKran: if(Netz&&Netz->KranBediener==Wer->MeineId()&&Welt->KranBild.bManual)KranTatAutoritaet(Wer);else Wer->ClientKranResult(0,false,FString());break;
 case TuKranSitz: {
  const bool bOwn=Netz&&Netz->KranBediener==Wer->MeineId();
  if(!A){if(bOwn){Netz->KranBediener=-1;Wer->KranNetAxes=FVector::ZeroVector;}break;}
  const bool bNear=FVector::Dist2D(Wer->Fern.Ort,FVector::ZeroVector)<16&&FMath::Abs(Wer->Fern.Ort.Z-Welt->LiftOben())<8;
  const bool bAccepted=Netz&&Wer->MeineId()>=0&&!S.Steht()&&bNear&&(bOwn||(!bKran&&Netz->KranBediener<0));
  if(bAccepted){Netz->KranBediener=Wer->MeineId();Wer->KranNetAxes=FVector::ZeroVector;Wer->KranNetInputTime=FPlatformTime::Seconds();if(S.Ger[Kz::GKran]>0)S.bKranSelbst=true;StandT=0;}
  Wer->ClientKranSitz(bAccepted);break;}
 case TuKranArt: if(Netz&&Netz->KranBediener<0&&!bKran&&(!Welt->KH.bHaengt||A>0)&&FVector::Dist2D(Wer->Fern.Ort,FVector::ZeroVector)<16){S.bKranSelbst=A>0;StandT=0;}break;
	}
}
void AKzSteuerung::ClientKorb_Implementation(double M0,double E0,double M1,double E1){Korb[0]=FKzZahl(M0,E0);Korb[1]=FKzZahl(M1,E1);}
void AKzSteuerung::HandStaffHireUI(int32 Slot){if(Gast()){Senden(TuHandStaffHire,Slot);return;}if(S.HandStaffHire(Slot)){StandT=0;++UIStand;Ton((int32)EKzTon::Kauf);Sichern();}else Ton((int32)EKzTon::Nein);}
void AKzSteuerung::HandStaffAssignUI(int32 Slot,int32 Job){if(Gast()){Senden(TuHandStaffAssign,Slot,Job);return;}if(S.HandStaffAssign(Slot,Job)){StandT=0;Ton((int32)EKzTon::Klick);Sichern();}else Ton((int32)EKzTon::Nein);}
void AKzSteuerung::ClientMineTravel_Implementation(int32 Plot){if(bMineTravelPending)MineTravelPermit=Plot;}
bool AKzSteuerung::MinePlotsCanChange() const
{
	if(Gast()||InMine()||AutoT>=0||bSeil||bFahrt||!GetWorld()||(BusAktiv()&&Netz->Bus.Zone==1))return false;
	if(Offen())for(FConstPlayerControllerIterator I=GetWorld()->GetPlayerControllerIterator();I;++I)if(const AKzSteuerung* C=Cast<AKzSteuerung>(I->Get());C&&C!=this){if(C->MinePlotReservation>0||C->Fern.Ort.X>4000)return false;}
	return true;
}
void AKzSteuerung::MinePlotPick(int32 Id,bool bPurchase)
{
	if(!MinePlotsCanChange()){Ton((int32)EKzTon::Nein);Melde(TEXT("Grundstück wechseln"),TEXT("Alle Spieler müssen auf der Baustelle sein. Nur der Gastgeber wählt."),4);return;}
	if(!S.MinePlotSelect(Id,bPurchase)){Ton((int32)EKzTon::Nein);Melde(TEXT("Grundstück nicht gewählt"),TEXT("Nicht genug Francs oder ungültiges Grundstück."),3);return;}
	GrabK=-1;bSeil=false;SeilV=0;if(Welt){Welt->MineZielK=-1;Welt->bWindeSicht=false;Welt->FernWinden.Reset();}StandT=0;++UIStand;Ton((int32)EKzTon::Kauf);Melde(FString::Printf(TEXT("Grundstück %d gewählt"),Id),TEXT("Die nächste Fahrt zur Mine führt dorthin. Alte Grundstücke bleiben erhalten."),4);Sichern();
}
void AKzSteuerung::MineWorkerMode(int32 Slot,int32 Mode) { if(S.MineWorkerSet(Slot,Mode)){if(Gast())Senden(TuMineWorkerMode,Slot,Mode);StandT=0;} }
void AKzSteuerung::Senden(ETu Art, int32 A, int32 B) { ServerTu((uint8)Art, A, B); if (Art != TuGriff) Sperre = .4f; }
void AKzSteuerung::Abgleich(float Dt)
{
	NetzT -= Dt; StandT -= Dt; Sperre -= Dt;
	if (Offen() && Netz)
	{
        BusTick(Dt);
  KranNetHost(FMath::Min(Dt,.1f));
		if (NetzT <= 0) { NetzT = 1 / 30.f; Netz->KranPose=Welt->KranBild; TArray<FKzMit> L; for (FConstPlayerControllerIterator I = GetWorld()->GetPlayerControllerIterator(); I; ++I) if (AKzSteuerung* C = Cast<AKzSteuerung>(I->Get())) { FKzMit M = C->Fern; if (C == this) { M.Name = O.Name; M.Ort = Pos; M.Dreh = bFahrt ? AKzWelt::WagenG[InMine()] : Blick.Yaw; M.Zeug = ZeugBild(); M.Hand = bFahrt ? 16 : Hand; M.Winde=WindenNetzPose(); } else if (M.Name.IsEmpty()) continue; if(BusAktiv()){const int32 Sitz=KzBusSeats::Find(Netz->Bus.Sitze,C->MeineId());if(Sitz>=0){M.Ort=Netz->Bus.Ort;M.Dreh=Netz->Bus.Dreh;M.Hand=16;}else if(M.Hand==16)M.Hand=-1;} M.Winde=SichereWinde(M.Winde,M.Ort,S.GSaat); M.Id=C->MeineId(); L.Add(M); } if (L.Num() < Netz->Leute.Num()) Melde(TEXT("Ein Mitspieler ist gegangen"), FString(), 3); Netz->Leute = MoveTemp(L); }
		if (StandT <= 0) { StandT = .3f; FString Wire; if (KzNetSnapshot::Encode(S.Packen(nullptr,true),Wire)) { Netz->Stand=MoveTemp(Wire); ++Netz->Nr; Netz->Rausch = S.Rausch; Netz->HandRausch = S.HandRausch; Netz->HaltT = HaltT; Netz->bGold = Welt->GoldDa(); if (Welt->GoldDa() && Netz->GoldOrt != Welt->GoldP) { Netz->GoldOrt = Welt->GoldP; ++Netz->GoldNr; } } else { StandT=2.f; UE_LOG(LogTemp, Warning,TEXT("KZNETZ snapshot exceeds safe wire size")); } } Ruf.Rufe(O.Name, Netz->Leute.Num(), S.Turm);
	}
	if (Gast())
	{
		if (!Netz) { for (TActorIterator<AKzNetz> I(GetWorld()); I; ++I) { Netz = *I; break; } if (Netz) { ServerName(O.Name); const UNetDriverEOS* Driver=Cast<UNetDriverEOS>(GetWorld()->GetNetDriver());ServerTrainingIdentity(Driver&&!Driver->bIsPassthrough?FString():TrainingToken()); } }
		if(BusAktiv())BusAnwenden();
		if (NetzT <= 0) { NetzT = .05f; ServerOrt(Pos, bFahrt ? AKzWelt::WagenG[InMine()] : Blick.Yaw, (uint8)ZeugBild(), (int8)(bFahrt ? 16 : Hand), WindenNetzPose()); }
		if (Netz && Netz->Nr != NetzNr && Sperre <= 0)
		{
			NetzNr = Netz->Nr; FString Snapshot; FKzStand N; if (KzNetSnapshot::Decode(Netz->Stand,Snapshot) && N.Laden(Snapshot,true)) { N.Menge = S.Menge; N.Schwung = S.Schwung; N.bSpiegel = true; N.Rausch = Netz->Rausch; N.HandRausch = Netz->HandRausch; for (int32 I = 0; I < Kz::WerkZahl; ++I) N.Stau[I] = S.Stau[I]; N.Uebernimm(S);for(int32 I=0;I<2;++I){N.Train[I]=S.Train[I];N.TrainXP[I]=S.TrainXP[I];} N.GuestTrain.Reset();if(N.GSaat!=S.GSaat||N.MinePlotActive!=S.MinePlotActive){bSeil=false;SeilV=0;GrabK=-1;if(Welt){Welt->MineZielK=-1;Welt->bWindeSicht=false;}} S = MoveTemp(N); HaltT = Netz->HaltT; if (!bVerbunden) { bVerbunden = true; if(BusAktiv()&&Netz->Bus.Zone==1&&BusSitz<0){Pos=AKzWelt::MineO()+FVector(9.75,-5.6,0);Blick=FRotator(-6,178,0);} Welt->Neu(S); DingStand = Kz::DingeUnter(S.Rekord); ++UIStand; Melde(TEXT("Willkommen auf der Baustelle!"), TEXT("Ihr teilt euch Lager, Francs und Turm."), 5); UE_LOG(LogTemp, Display, TEXT("KZNETZ verbunden")); } }
			if (Netz->bGold && Netz->GoldNr != GoldNr) { GoldNr = Netz->GoldNr; Welt->GoldSetze(Netz->GoldOrt); } else if (!Netz->bGold && Welt->GoldDa()) Welt->GoldEnde(false);
		}
	}
 if(Gast()&&Netz&&bVerbunden&&Netz->KranPose.Turm==S.Turm){
  const float Old=Welt->KH.G;Welt->KranFernSetzen(Netz->KranPose);
  if(bKran)Blick.Yaw=FRotator::NormalizeAxis(Blick.Yaw+FMath::FindDeltaAngleDegrees(Old,Welt->KH.G));
 }
	// Figuren an die Welt geben
	if (bGestelltFig) return; const int32 Id = MeineId(); TArray<FKzMit> Leer; const TArray<FKzMit>& L = Netz ? Netz->Leute : Leer; Welt->Figuren.RemoveAll([&](const FKzFigur& F) { return F.Id != -7 && !L.ContainsByPredicate([&](const FKzMit& M) { return M.Id == F.Id; }); });
	auto Gib = [&](int32 I, const FString& N, const FVector& P, float D, int32 Z, int32 H, bool bIch, bool bWindeRide) { FKzFigur* F = Welt->Figuren.FindByPredicate([I](const FKzFigur& X) { return X.Id == I; }); if (!F) { F = &Welt->Figuren.AddDefaulted_GetRef(); F->Id = I; F->Ist = P; F->Dreh = D; } F->Name = N; F->Soll = P; F->SollDreh = D; F->Zeug = Z; F->Hand=H;F->bIch=bIch;F->bWindeRide=bWindeRide; };
	Gib(-7,O.Name,Pos,bKran?KranBl.Yaw:Blick.Yaw,ZeugBild(),Hand,true,bSeil);
	Welt->FernWinden.Reset();
	for(const FKzMit& M:L)if(M.Id!=Id){Gib(M.Id,M.Name,M.Ort,M.Dreh,M.Zeug,M.Hand,false,M.Winde.Fahrt());if(M.Winde.Sichtbar()){const FKzWinchNet& W=M.Winde;Welt->FernWinden.Add({M.Id,W.Phase,W.Basis,W.Kopf,W.Haken,W.Winkel});}}
	Welt->FernWinden.Sort([](const FKzFernWinde& A,const FKzFernWinde& B){return A.Id<B.Id;});
}
