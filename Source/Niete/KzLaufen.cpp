// Herumlaufen auf der Baustelle: Bewegung, Aufzug, Arbeiten an den Werken. Alles in Metern
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzFabrikPorts.h"
#include "KzParis.h"
#include "KzTurm.h"
#include "KzNetz.h"
#include "KzUI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Components/InputComponent.h"
#include "KzKlang.h"
#include "KzHoer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
struct FEtage { float Z, Halb; FVector2D Halt; };
static const FEtage Et[3] = { { 58, 37.5f, { 32, -25 } }, { 116, 21, { 16, -12 } }, { 277, 8.4f, { 5.5, -4.5 } } };
static constexpr float Auge = 1.12f, Koerper = .4f;
void AKzSteuerung::AnStart() { if (bKran) KranAn(false); if (bSteg || LiftT >= 0) KranSelbst(false); bSteg = false; Aussteigen(true); bSeil=false;SeilPhase=0;SeilV=0;if(Welt)Welt->bWindeSicht=false; LiftT = -1; if (Welt) Welt->LiftZ = AKzWelt::LiftOrt().Z; if(!Laeuftweiter())AKzWelt::WagenZurueck(); AutoT = -1; Pos = FVector(120, 0, 0); Blick = FRotator(8, 180, 0); VZ = 0; FahrtT = -1; Nah = -1; bTafel = false; bSkillTree=false; Training.Cancel();TrainArt=-1; Hand = -1; BauN = -1; if (Welt) Welt->KabineOrt = FVector(FKzParis::AufzugX, FKzParis::AufzugY, .1f) * 100; }
bool AKzSteuerung::EtageDa(int32 E) const { return E >= 0 && E < 3 && Welt && Welt->TurmRuht() && FKzTurm::Get().HoeheBei(S.Anteil()) * 330 > Et[E].Z + (E < 2 ? 4 : 8); }
int32 AKzSteuerung::Etage() const { for (int32 E = 2; E >= 0; --E) if (Pos.Z > Et[E].Z - 1) return E; return -1; }
void AKzSteuerung::Tafel() { if(Training.Aktiv())return; if(bSkillTree){SkillTreeAn(false);return;} if (Schirm != EKzSchirm::Spiel || !Frage.IsEmpty()) return; bTafel = !bTafel; HandAus(); Ton((int32)EKzTon::Klick); }
void AKzSteuerung::Ansicht() { if (Laeuft() && bFahrt) { bHaube = !bHaube; Ton((int32)EKzTon::Klick); return; } if (Laeuft() && bKran) { bKranLast = !bKranLast; Ton((int32)EKzTon::Klick); return; } if (Laeuft()) { bAussen = !bAussen; Ton((int32)EKzTon::Klick); } }
void AKzSteuerung::BandSchnitt()
{
	if (!S.Steht() || S.bSchnitt) return; Laut(EKzLaut::Schnitt, 1); Laut(EKzLaut::Jubel, .9f); if (Gast()) { S.bSchnitt = true; Senden(TuSchnitt); return; } const FKzZahl X = S.FeierLohn(); S.Schneide(1); HaltT = S.Turm ? 18 : 50; StandT = 0; const FString T = TEXT("Der Turm ist eröffnet!"), K = Kz::Fmt(X) + TEXT(" Francs von den Gästen"); if (Netz) Netz->AlleMelde(T, K, 6); else Melde(T, K, 6); Sichern();
}
void AKzSteuerung::Lackiere() { if (!S.Ger[Kz::GLack]) return; S.Lack = (S.Lack + 1) % Kz::LackZahl; Laut(EKzLaut::Sand, .8f, 1.6f); if (Gast()) Senden(TuLack, S.Lack); }
void AKzSteuerung::Weiter() { if (Laeuft() && !Faehrt() && S.Steht()) { if (Gast()) Senden(TuWeiter); else { S.Schneide(.5); S.bHalt = false; HaltT = 0; } if (Pos.Z > 40) AnStart(); } }
void AKzSteuerung::Sprung() { if (Laeuft() && bBoden && !Faehrt() && !bKran && AutoT < 0) { VZ = 5.6f; bBoden = false; } }
void AKzSteuerung::MausLos() { HandAus(); }
void AKzSteuerung::Maus() { if (Laeuft() && bFahrt) { if(!BusAktiv()||BusSitz==0)LautBei(EKzLaut::Hupe, Pos, .8f); return; } if (Laeuft() && !GoldGriff(true)) Arbeit(); }
// ---------------------------------------------------------------- Bauen: Maschinen stellen, Baender ziehen
void AKzSteuerung::BauTaste() { if (Laeuft() && !Faehrt() && Pos.Z < 4 && !bKran && !InMine() && AutoT < 0) BauAn(BauN < 0 ? 0 : -1); }
void AKzSteuerung::BauAn(int32 N) { if (N != BauN) Ton((int32)EKzTon::Klick); BauN = N; BauA = -1; BauZiel = -1; BauDreh = 0; bBauOk = false; HandAus(); if (N >= 0) bAussen = false; else if (Welt) { Welt->GeistB = Welt->GeistA = Welt->GeistC = -1; Welt->GeistWeg.Reset(); } }
void AKzSteuerung::Rechts() { if (!Laeuft() || BauN < 0) return; if (BauA >= 0) { BauA = -1; Ton((int32)EKzTon::Klick); } else BauAn(-1); }
void AKzSteuerung::Tausche() { if (!Laeuft()) return; if(BauN>=0){const int32 Art=Kz::BauArt[BauN].B;bool bKann=(Art>=0&&Art<Kz::WMontage)||Kz::IstHandBau(Art);if(Art==Kz::BaSchieb&&BauA>=0){const int32 M=S.MaschineBei(BauA);bKann=S.HandWerkBei(BauA)>=0||(M>0&&S.Masch[M].T<Kz::WMontage);}if(bKann){BauDreh=(BauDreh+1)%4;BauBild();Ton((int32)EKzTon::Klick);}else Ton((int32)EKzTon::Nein);return;} if (Nah == AutoTuer) { Lackiere(); return; } if (Nah != 1) return; BankW = (BankW + 1) % 4; Ton((int32)EKzTon::Klick); }
int32 AKzSteuerung::BankWare() const
{
	if (BankW) return BankW; const int32 V = S.Vorschlag(); if (V > 0 && V < 4) return V; auto Da = [this](int32 I) { return S.Lager[I] + (S.Masch.Num() ? S.Masch[0].Ein[I] : FKzZahl()); }; int32 K = -1; for (int32 I = 1; I < 4; ++I) if (S.Geht(I) && (K < 0 || !(Da(I) >= Da(K)))) K = I; return K < 0 ? 1 : K;
}
void AKzSteuerung::KaufM(int32 I)
{
	if (!S.Masch.IsValidIndex(I)) return; const int32 T = S.Masch[I].T, Alt = S.Masch[I].L, K = KaufZahlM(I), C = S.Masch[I].Y * Kz::BX + S.Masch[I].X; if (!S.KaufeM(I, K)) { Ton((int32)EKzTon::Nein); return; } if (Gast()) Senden(TuMasch, C, K); Ton((int32)EKzTon::Kauf, .85f + .09f * T); const int32 L = S.Masch[I].L;
	if (Alt / 25 != L / 25) Melde(TEXT("Neue Technik: ") + Kz::WerkName(T, L), TEXT("Mehr als doppelte Leistung")); else if (Alt / 10 != L / 10) Melde(FString::Printf(TEXT("%s, Stufe %d"), *Kz::WerkName(T, L), L), TEXT("Meilenstein: mehr als doppelte Leistung"));
}
void AKzSteuerung::KaufPlan()
{
	if (Schirm != EKzSchirm::Spiel || !Frage.IsEmpty()) return; FKzZahl P; const int32 I = S.PlanNaechstes(P); if (I == -1) { Melde(TEXT("Der Bauplan ist fertig"), TEXT("Jetzt kannst du frei weiterbauen.")); return; } if (I < 0) { Ton((int32)EKzTon::Nein); Melde(TEXT("Kein Platz für den Bauplan"), TEXT("Dort steht schon etwas. Bau von Hand weiter oder reiß es ab.")); return; }
	if (!S.PlanFrei(I)) { Ton((int32)EKzTon::Nein); Melde(S.PlanName(I) + TEXT(" ist noch gesperrt"), TEXT("Montier erst mehr Bauteile.")); return; } const FString N = S.PlanName(I); if (!S.NachPlan()) { Ton((int32)EKzTon::Nein); Melde(N, FString::Printf(TEXT("Dafür brauchst du %s Francs."), *Kz::Fmt(P))); return; } if (Gast()) Senden(TuPlan); Ton((int32)EKzTon::Kauf); Melde(N + TEXT(" steht"), TEXT("nach Bauplan aufgestellt"));
}
void AKzSteuerung::BauBild() // was gerade unter dem Fadenkreuz entstehen wuerde
{
	if (BauN < 0) return; const int32 A = Kz::BauArt[BauN].B; const FVector D = Blick.Vector(); BauZiel = -1; bBauOk = false; BauGrund.Empty(); FKzZahl P; Welt->GeistWeg.Reset(); Welt->GeistB = A; Welt->GeistDreh = BauDreh; auto Pfad = [this] { static FIntVector Key(-9, 0, 0); static TArray<int32> Z; static bool b = false; const FIntVector K(BauA, BauZiel, (int32)S.NetzNr); if (K != Key) { Key = K; b = S.Weg(BauA, BauZiel, Z); } Welt->GeistWeg = Z; return b; }; // Wegsuche nur, wenn sich etwas geaendert hat
	 if (D.Z < -.015f) { const float T = (Pos.Z + Auge) / -D.Z; if (T < 48) BauZiel = Kz::ZellBei(FVector2D(Pos + D * T)); }
	// The marked warehouse mouths lie just outside the original construction grid.
 if(A==Kz::BaBand&&BauA<0)for(float t=.4f;t<48;t+=.15f){const FVector Pkt=Pos+FVector(0,0,Auge)+D*t;if(Pkt.Z<0)break;if(Pkt.Z>1.75f)continue;for(int32 Art=0;Art<2;++Art){const int32 C=Kz::RohEinlass(Art);const FVector2D Q=Kz::ZellOrt(C)+FVector2D(1.55,0);if(FMath::Abs(Pkt.X-Q.X)>.65||FMath::Abs(Pkt.Y-Q.Y)>1.05)continue;BauZiel=Kz::RohQuelle0+Art;const bool bFrei=S.MaschineBei(C)<0&&!S.Dampf.Contains(C)&&!S.Gesperrt(C%Kz::BX,C/Kz::BX)&&(!S.Band[C]||S.RohAus[Art]);bBauOk=S.Frei(A)&&bFrei;BauGrund=!S.Frei(A)?TEXT("Band noch gesperrt"):!bFrei?TEXT("Lagerausgang blockiert - Band oder Hindernis entfernen"):Art?TEXT("Kohleausgang - anklicken, dann Hochofen wählen"):TEXT("Erzausgang - anklicken, dann Hochofen wählen");Welt->GeistA=-1;Welt->GeistC=C;Welt->bGeistOk=bBauOk;return;}}
 // Pick the visible station/machine body or belt, not a distant ground cell behind it.
 if(A==Kz::BaBand||A==Kz::BaWeg||(A==Kz::BaSchieb&&BauA<0))for(float Tt=.4f;Tt<48;Tt+=.2f){const FVector TrefferP=Pos+FVector(0,0,Auge)+D*Tt;if(TrefferP.Z<0)break;const int32 Q=Kz::ZellBei(FVector2D(TrefferP));if(Q<0)continue;const int32 Mi=S.MaschineBei(Q),Hi=S.HandWerkBei(Q);if(((Mi>0||(A==Kz::BaBand&&BauA>=0&&Mi==0))&&TrefferP.Z<4)||((A==Kz::BaSchieb||A==Kz::BaWeg)&&Hi>=0&&TrefferP.Z<3.8)||(A==Kz::BaBand&&S.Band[Q]&&TrefferP.Z<.65f)){BauZiel=Mi>=0?S.Masch[Mi].Y*Kz::BX+S.Masch[Mi].X:Hi>=0&&(A==Kz::BaSchieb||A==Kz::BaWeg)?S.WerkZelle[Hi]:Q;break;}}
 const int32 T = A < Kz::WerkZahl ? A : -1; if (BauZiel >= 0 && T >= Kz::WErz) for (int32 I = 0; I < 4; ++I) if (FMath::Max(FMath::Abs(BauZiel % Kz::BX - Kz::AderX), FMath::Abs(BauZiel / Kz::BX - Kz::AderY[I])) < 4 && (I < 2) == (T == Kz::WErz)) BauZiel = Kz::AderY[I] * Kz::BX + Kz::AderX;
	if (T >= 0 && T < Kz::WErz && BauZiel >= 0) BauZiel = FMath::Clamp(BauZiel / Kz::BX, 1, Kz::BY - 2) * Kz::BX + FMath::Clamp(BauZiel % Kz::BX, 1, Kz::BX - 2); const int32 M = BauZiel >= 0 ? S.MaschineBei(BauZiel) : -1; const TCHAR* Klick = BauA >= 0 ? TEXT("Ziel anklicken") : TEXT("");
	if (!S.Frei(A)) { if (A == Kz::BaDampf) BauGrund = TEXT("Kommt mit dem zweiten Turm"); else for (const Kz::FBauArt& Q : Kz::BauArt) if (Q.B == A) BauGrund = FString::Printf(TEXT("Frei ab %d montierten Bauteilen"), Q.Ab); } else if (BauZiel < 0) BauGrund = TEXT("Schau auf den Boden der Baustelle");
	else if(Kz::IstHandBau(A)){const int32 Art=A==Kz::BaHandBank?1:0,H=S.HandWerkFrei(Art);Welt->GeistB=20+Art;
        if(H<0)BauGrund=TEXT("Maximal vier Stationen dieser Art");
        else {P=S.HandWerkPreis(H);bBauOk=S.PasstHandWerk(H,BauZiel)&&FVector2D::Distance(FVector2D(Pos),Kz::ZellOrt(BauZiel))>1.8&&S.Geld>=P;
            BauGrund=bBauOk?(P.M>0?TEXT("Klick stellt Handwerkstation auf"):TEXT("Kostenloser Ersatz - anklicken")):TEXT("6 x 6 Meter freier Platz und genug Francs erforderlich");}}
	else if (T >= 0) { P = S.PreisNeu(T); if (!S.PasstM(T, BauZiel)) BauGrund = T >= Kz::WErz ? TEXT("Passt nur auf eine freie Rampe") : TEXT("Hier ist kein Platz"); else if (!(S.Geld >= P)) BauGrund = TEXT("Zu wenig Francs"); else bBauOk = true; }
	else if (A == Kz::BaBand) { if (BauA < 0) { bBauOk = M > 0 || S.Band[BauZiel] || (M < 0 && !S.Gesperrt(BauZiel % Kz::BX, BauZiel / Kz::BX)); BauGrund = bBauOk ? TEXT("Anfang anklicken, am besten eine Maschine") : TEXT("Hier kann kein Band anfangen");
        if(M>0)
        {
            // In band building mode an unused machine selects exactly the
            // marked face rather than an arbitrary hidden perimeter point.
            const auto Ports=KzPorts::MaschinenAuslaesse(S,M);
            if(Ports.Num()&&!Ports[0].bVerbunden&&Ports[0].bFrei){BauZiel=Ports[0].Innen;BauGrund=TEXT("Maschinenausgang - anklicken, dann Ziel");}
        }
        else if(S.Band[BauZiel]==5)BauGrund=TEXT("Weiche - anklicken, dann Ziel am freien Anschluss"); } else if (!Pfad()) BauGrund = TEXT("Dorthin führt kein Weg"); else { P = S.PreisWeg(Welt->GeistWeg); bBauOk = S.Geld >= P; BauGrund = bBauOk ? Klick : TEXT("Zu wenig Francs"); } }
	else if (A == Kz::BaWeiche) { P = FKzZahl(Kz::WeichenPreis - (S.Band[BauZiel] ? Kz::BandPreis : 0)); if (!S.PasstWeiche(BauZiel)) BauGrund = TEXT("Hier passt keine Weiche"); else if (!(S.Geld >= P)) BauGrund = TEXT("Zu wenig Francs"); else bBauOk = true; }
	else if (A == Kz::BaSchieb) { if (BauA < 0) { bBauOk = M > 0 || S.HandWerkBei(BauZiel)>=0; BauGrund = bBauOk ? TEXT("Klick nimmt die Maschine / Werkbank auf") : TEXT("Schau auf Werkbank, Schmiede oder Maschine"); } else if(const int32 H=S.HandWerkBei(BauA);H>=0){bBauOk=S.PasstHandWerk(H,BauZiel)&&FVector2D::Distance(FVector2D(Pos),Kz::ZellOrt(BauZiel))>1.8;BauGrund=bBauOk?TEXT("Hier abstellen - kostenlos"):TEXT("6 x 6 Meter freier Platz erforderlich");Welt->GeistB=20+(H&1);} else if (const int32 I = S.MaschineBei(BauA); I > 0) { const int32 Mt = S.Masch[I].T; if (Mt >= Kz::WErz) for (int32 J = 0; J < 4; ++J) if (FMath::Max(FMath::Abs(BauZiel % Kz::BX - Kz::AderX), FMath::Abs(BauZiel / Kz::BX - Kz::AderY[J])) < 4) BauZiel = Kz::AderY[J] * Kz::BX + Kz::AderX; bBauOk = S.PasstM(Mt, BauZiel, I); BauGrund = bBauOk ? TEXT("Klick stellt sie hier ab") : TEXT("Hier ist kein Platz"); Welt->GeistB = Mt; } else BauA = -1; }
	else if (A == Kz::BaDampf) { P = S.PreisDampf(); if (!S.PasstDampf(BauZiel)) BauGrund = TEXT("Hier ist kein Platz"); else if (!(S.Geld >= P)) BauGrund = TEXT("Zu wenig Francs"); else { bBauOk = true; int32 Z = 0; for (int32 I = 1; I < S.Masch.Num(); ++I) Z += FMath::Max(FMath::Abs(BauZiel % Kz::BX - S.Masch[I].X), FMath::Abs(BauZiel / Kz::BX - S.Masch[I].Y)) <= FKzStand::DampfWeit; BauGrund = Z ? FString::Printf(TEXT("hilft %d Maschinen"), Z) : FString(TEXT("hier hilft sie keiner Maschine")); } }
	else { bBauOk = M > 0 || S.HandWerkBei(BauZiel)>=0 || S.Band[BauZiel] || S.Dampf.Contains(BauZiel); BauGrund = bBauOk ? FString(TEXT("Klick reißt ab, alles Bezahlte kommt zurück")) : FString(TEXT("Schau auf eine Maschine oder ein Band")); }
	if(Kz::IstHandBau(A)||(T>=0&&T<Kz::WMontage)||(A==Kz::BaSchieb&&BauA>=0&&(Welt->GeistB>=20||(Welt->GeistB>=0&&Welt->GeistB<Kz::WMontage)))) BauGrund = BauGrund + (BauGrund.IsEmpty() ? FString() : FString(TEXT("  ·  "))) + FString::Printf(TEXT("[{R}] Drehen: %d Grad"),BauDreh*90); else if(T>=Kz::WErz||(A==Kz::BaSchieb&&BauA>=0&&Welt->GeistB>=Kz::WErz&&Welt->GeistB<Kz::WerkZahl))BauGrund = BauGrund + (BauGrund.IsEmpty() ? FString() : FString(TEXT("  ·  "))) + TEXT("Feste Rampenausrichtung"); if (P.M > 0) BauGrund = FString::Printf(TEXT("%s Francs"), *Kz::Fmt(P)) + (BauGrund.IsEmpty() ? FString() : TEXT("  ·  ") + BauGrund); Welt->GeistA = Kz::IstRohQuelle(BauA)?Kz::RohEinlass(BauA-Kz::RohQuelle0):BauA; Welt->GeistC = BauZiel; Welt->bGeistOk = bBauOk;
}
void AKzSteuerung::XHalten(float Dt) // X halten baut im Baumodus ab, egal welches Bauteil gewaehlt ist
{
	if (BauN < 0 || !Laeuft() || bLauf || !(bPadX || IsInputKeyDown(O.Tasten[O.KAbbau]))) { XT = 0; XId = -1; return; } const FVector D = Blick.Vector(), A = Pos + FVector(0, 0, Auge); int32 C = -1, M = -1, H = -1;
	for (float T = .6f; T < 48; T += .25f) { const FVector P = A + D * T; const int32 Q = Kz::ZellBei(FVector2D(P)); if (Q >= 0 && P.Z < 4) { M = S.MaschineBei(Q);H=S.HandWerkBei(Q); if (M > 0 || H>=0 || (P.Z < .6f && S.Band[Q]) || (P.Z < 2 && S.Dampf.Contains(Q))) { C = Q; break; } } if (P.Z < 0) break; } // der Blick trifft auch die Maschine selbst, nicht nur den Boden dahinter
	BauA = -1; bBauOk = false; Welt->GeistWeg.Reset(); Welt->GeistA = -1; Welt->GeistB = Kz::BaWeg; Welt->GeistC = C; Welt->bGeistOk = false; if (C < 0) { XT = 0; XId = -1; BauGrund = TEXT("Abbauen: schau auf eine Maschine oder ein Band"); return; }
	const int32 Id = H>=0 ? 200000+H : M > 0 ? 100000 + M : C; if (Id != XId) { XId = Id; XT = 0; } XT += Dt; const float Ganz = (M>0||H>=0) ? 2.2f : 1.f; BauGrund = FString::Printf(TEXT("%s abbauen: %d %%"), H>=0?((H&1)?TEXT("Werkbank"):TEXT("Feldschmiede")):M > 0 ? *FString(Kz::Werk[S.Masch[M].T].N) : S.Dampf.Contains(C) ? TEXT("Dampfmaschine") : S.Band[C] == 5 ? TEXT("Weiche") : TEXT("Förderband"), FMath::Min(100, FMath::RoundToInt(XT / Ganz * 100)));
	if (XT < Ganz) return; XT = 0; XId = -1; const FVector2D O_ = Kz::ZellOrt(C); if (!S.Reiss(C)) { Ton((int32)EKzTon::Nein); return; } if (Gast()) Senden(TuBau, Kz::BaWeg * 10000, C); Laut(EKzLaut::Abriss); Welt->Bauknall(O_);
}
void AKzSteuerung::BauKlick()
{
	if (BauN < 0) return; const int32 A = Kz::BauArt[BauN].B, Z = BauZiel; if (!bBauOk || Z < 0) { Ton((int32)EKzTon::Nein); return; } if ((A == Kz::BaBand || A == Kz::BaSchieb) && BauA < 0) { const int32 H=S.HandWerkBei(Z); BauA=A==Kz::BaSchieb&&H>=0?S.WerkZelle[H]:Z; if(A==Kz::BaSchieb){const int32 M=S.MaschineBei(BauA);BauDreh=H>=0?S.WerkDreh[H]:M>0?S.Masch[M].Dreh:0;} Ton((int32)EKzTon::Klick); return; }
	const bool bErste = A < Kz::WerkZahl && !S.Zahl(A); const bool b = Kz::IstHandBau(A)?S.BaueHandWerk(A==Kz::BaHandBank?1:0,Z,BauDreh):A < Kz::WerkZahl ? S.BaueM(A, Z, BauDreh) : A == Kz::BaBand ? S.BaueBand(BauA, Z) : A == Kz::BaWeiche ? S.BaueWeiche(Z) : A == Kz::BaDampf ? S.BaueDampf(Z) : A == Kz::BaSchieb ? S.Schieb(BauA, Z, BauDreh) : S.Reiss(Z); if (!b) { Ton((int32)EKzTon::Nein); return; }
	if (Gast()) Senden(TuBau, Kz::BauNetzKodieren(A,BauA,(A<Kz::WMontage||A==Kz::BaSchieb||Kz::IstHandBau(A))?BauDreh:-1), Z); Laut(A == Kz::BaWeg ? EKzLaut::Abriss : EKzLaut::Bauen); if (A != Kz::BaWeg) Welt->Bauknall(Kz::ZellOrt(Z)); if (bErste) Melde(Kz::Werk[A].N + FString(TEXT(" steht")), Kz::Werk[A].T); BauA = -1; bBauOk = false;
}
void AKzSteuerung::Arbeit()
{
	if(Training.Aktiv()){if(int32 XP=Training.TakeXP();XP>0)TrainingReward(Training.Laufband()?1:0,XP);Training.Cancel();TrainArt=-1;return;}
	if (Laeuft() && Nah == Schere && !bKran && !bSteg && !bFahrt) { BandSchnitt(); return; } if (Laeuft() && bFahrt) { if (!bPad) Aussteigen(false); return; } if (Laeuft() && bSteg && LiftT < 0) { StegTat(false); return; } if (!Laeuft() || Faehrt() || AutoT >= 0) return; if (bKran) { if (IsInputKeyDown(O.Tasten[O.KArbeit])) EHalt = .001f; else KranTat(); return; } if (Nah == Pult) { LiftAn(true); return; } if (Nah == AutoTuer) { Einsteigen(); return; } if (BauN >= 0) { BauKlick(); return; } if (Nah == Aufzug) { const int32 E = Etage(); if (EtageDa(E + 1)) Fahr(E + 1); else if (E >= 0) Fahr(-1); else Ton((int32)EKzTon::Nein); } else if (Nah == Hantel || Nah == Laufband) TrainingStart(Nah); else if (Nah >= 0) HandAn(Nah);
}
void AKzSteuerung::Bauen() { if (Laeuft() && !bFahrt && Winde()) return; if (Laeuft() && bFahrt) { Aussteigen(false); return; } if (Laeuft() && bKran) { KranAn(false); return; } if (Laeuft() && bSteg && LiftT < 0) { StegTat(true); return; } if (!Laeuft() || Faehrt() || BauN >= 0) return; if (Nah == Maschine) { KaufM(NahM); return; } if (Nah == Aufzug) { if (Etage() >= 0) Fahr(-1); } else if (Nah == Hantel || Nah == Laufband) Arbeit(); else if (Nah == 4) KaufW(4); }
void AKzSteuerung::Fahr(int32 N)
{
	FahrtA = Pos; FahrtB = N < 0 ? FVector(FKzParis::AufzugX, FKzParis::AufzugY, .3f) : FVector(Et[N].Halt, Et[N].Z + .2f); FahrtA = Welt->KabineOrt / 100 + FVector(0, 0, .2f); FahrtT = 0; FahrtD = FMath::Clamp(FVector::Dist(FahrtA, FahrtB) / 22, 2.5f, 8.f);
}
bool AKzSteuerung::GoldGriff(bool bZielen)
{
	if (!Welt->GoldDa() || !Welt->GoldFest()) return false; const FVector D = Welt->GoldOrt() / 100 - (Pos + FVector(0, 0, Auge)); const float L = D.Size(); if (!(L < 2.4f || (bZielen && L < 45 && (Blick.Vector() | D / L) > .994f))) return false;
	Welt->GoldEnde(true); Ton((int32)EKzTon::Gold); if (Gast()) Senden(TuGold); else { const FString T = S.GoldNehmen(); if (Netz) Netz->AlleMelde(T, O.Name + (S.NeuDa(3) ? TEXT(" hat die Kiste geöffnet") : TEXT(" hat die goldene Niete erwischt")), 4); else Melde(T, FString(), 4); } return true;
}
FString AKzSteuerung::Einladung() const
{
	if (bFahrt) return Laeuft() && AutoT < 0 ? FahrText(false) : FString(); if (LiftT >= 0) return FString(); if (bSteg) return Laeuft() ? StegText(false) : FString(); if (Laeuft() && Nah == Schere) return TEXT("[{E}]  das rote Band durchschneiden"); if (Laeuft() && AutoT < 0 && (bKran || Nah == Pult)) return KranText(false); if (Laeuft() && AutoT < 0 && Nah >= Graben) return MineText(false); if (Laeuft() && BauN >= 0) return Kz::BauName(Kz::BauArt[BauN].B); if (!Laeuft() || Faehrt() || Nah < 0) return FString(); if (Nah == Aufzug) { const int32 E = Etage(); if (EtageDa(E + 1)) return FString::Printf(TEXT("[{E}]  Aufzug hinauf: %s"), E + 1 == 2 ? TEXT("Spitze") : E + 1 == 1 ? TEXT("2. Etage") : TEXT("1. Etage")); return E >= 0 ? TEXT("[{E}]  Aufzug hinunter") : TEXT("Der Aufzug fährt, sobald die erste Etage steht"); }
	if (Nah == Hantel || Nah == Laufband) { const int32 I=Nah==Laufband?1:0; if(S.Train[I]>=25)return TEXT("Maximale Trainingsstufe erreicht"); return FString::Printf(TEXT("[{E}]  %s trainieren  ·  Level %d/25"),I?TEXT("Ausdauer"):TEXT("Kraft"),S.Train[I]); }
	if (Nah == Maschine) { if (!S.Masch.IsValidIndex(NahM)) return FString(); const FKzMaschine& M = S.Masch[NahM]; FString T = FString::Printf(TEXT("%s, Stufe %d"), *Kz::WerkName(M.T, M.L), M.L); if (M.Fehlt >= 0) T += FString(TEXT("  ·  es fehlt ")) + Kz::WarenName[M.Fehlt]; else if (M.Stau == 3) T += TEXT("  ·  Band zu langsam, unter Geräte ausbauen"); else if (M.Stau == 2) T += TEXT("  ·  Ausgang voll"); return T + (M.T > 4 ? TEXT("\n[{E}]  mitnehmen") : TEXT("\n[{E}]  einfüllen und mitnehmen")); }
	const int32 I = Nah == 1 ? BankWare() : Nah; FString T = FString::Printf(TEXT("[{E}]  halten: %s"), Kz::Werk[I].Tat);
 if(!S.Geht(I)){
  if(I==Kz::WMontage) T=!S.KranAuto()&&S.KranWartet()>=3?TEXT("Montageplatz voll - Kran einsetzen"):TEXT("Es fehlen Nieten, Platten oder Träger");
  else{const int32 W=Kz::WareVon(I);const double Grenze=W==0||W>3?1.99:.995;
   T=S.Lager[W]>=S.Platz()*Grenze?TEXT("Vorrat ist voll"):I==Kz::WOfen?TEXT("Es fehlt Erz oder Kohle"):TEXT("Es fehlt Eisen aus der Feldschmiede");}
 }
 return T;
}
FString AKzSteuerung::Ausbau() const
{
	if (bFahrt) return Laeuft() && AutoT < 0 ? FahrText(true) : FString(); if (LiftT >= 0) return FString(); if (bSteg) return Laeuft() ? StegText(true) : FString(); if (Laeuft() && Nah == Schere) return TEXT("Die Gäste zahlen ") + Kz::Fmt(S.FeierLohn()) + TEXT(" Francs"); if (Laeuft() && AutoT < 0 && (bKran || Nah == Pult)) return KranText(true); if (Laeuft() && AutoT < 0 && Nah >= Graben) return MineText(true); if (Laeuft() && BauN >= 0) return BauGrund; if (!Laeuft() || Faehrt() || Nah < 0) return FString(); if (Nah == Aufzug) return Etage() >= 0 && EtageDa(Etage() + 1) ? FString(TEXT("[{F}]  Aufzug hinunter")) : FString(); if (Nah == Hantel || Nah == Laufband) return Nah==Hantel?TEXT("Maustaste im Zielbereich drücken: XP und Trefferketten."):TEXT("W wiederholt tippen, wenn das Band schneller wird."); if (Nah == 1) return FString::Printf(TEXT("[{R}]  Werkstück: %s"), BankW ? Kz::Werk[BankW].Ware : TEXT("automatisch")); if (Nah != 4 && Nah != Maschine) return FString();
	const int32 M = Nah == 4 ? 0 : NahM; if (!S.Masch.IsValidIndex(M)) return FString(); const int32 K = KaufZahlM(M); return FString::Printf(TEXT("[{F}]  %s: %s Francs"), S.Masch[M].L ? *FString::Printf(TEXT("ausbauen auf Stufe %d"), S.Masch[M].L + K) : TEXT("Montagetrupp einstellen"), *Kz::Fmt(S.PreisM(M, K)));
}
bool AKzSteuerung::AusbauGeht() const { return BauN >= 0 ? bBauOk : Nah == Aufzug || Nah >= Graben || bKran || bSteg || bFahrt || Nah == 1 || (Nah == Maschine && S.Masch.IsValidIndex(NahM) && S.Geld >= S.PreisM(NahM, KaufZahlM(NahM))) || (Nah == Hantel && S.Train[0]<25) || (Nah == Laufband && S.Train[1]<25) || (Nah == 4 && S.Geld >= S.Preis(4, KaufZahl(4))); }
void AKzSteuerung::Zeiger() // Mauszeiger nur in Menues und bei offener Tafel
{
	const bool b = !Laeuft() && !Training.Aktiv(); if (b == bZeiger) return; bZeiger = b; bShowMouseCursor = b; if (bTest || bLauf) return;
	if (b) { FInputModeGameAndUI M; M.SetHideCursorDuringCapture(false); M.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); SetInputMode(M); int32 X, Y; GetViewportSize(X, Y); SetMouseLocation(X / 2, Y / 2); } else { FInputModeGameOnly M; M.SetConsumeCaptureMouseDown(false); SetInputMode(M); } FlushPressedKeys();
}
void AKzSteuerung::Laufen(float Dt)
{
	KZMESS(12, "Laufen"); if (Dt > 0)
	{
		if (!bTest && !bLauf) { float X = 0, Y = 0; GetInputMouseDelta(X, Y); if (FMath::Abs(X) + FMath::Abs(Y) > .1f || (bPad && PadR.Size() > .2)) MausRuhe = 0; Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + X * 1.8f * O.Maus); if (bPad) { auto Kurve = [](double A) { const double B = FMath::Max(0., FMath::Abs(A) - .16) / .84; return FMath::Sign(A) * B * B; }; Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + Kurve(PadR.X) * 210 * O.Maus * Dt); Y += (float)(Kurve(PadR.Y) * 135 * Dt / 1.8); } Blick.Pitch = FMath::Clamp(Blick.Pitch + Y * 1.8f * O.Maus, -88.f, 88.f); }
		if (AutoT >= 0 && !(bFahrt&&BusAktiv())) AutoFahrt(Dt); if (bFahrt) FahrLauf(Dt); else if (AutoT >= 0) {} else if (LiftT >= 0) LiftLauf(Dt); else if (bKran) KranLauf(Dt); else if (bSteg) StegLauf(Dt); else if (Faehrt())
		{
			FahrtT += Dt / FahrtD; const float U = FMath::Clamp(FahrtT, 0.f, 1.f), W = U * U * (3 - 2 * U); Pos = FMath::Lerp(FahrtA, FahrtB, W); VZ = 0; Welt->KabineOrt = (Pos - FVector(0, 0, .2f)) * 100; if (FahrtT >= 1) { FahrtT = -1; Pos.X += Pos.Z > 5 ? -2.4f : 2.4f; }
		}
		else
		{
			auto T = [this](FKey K) { return !bLauf && IsInputKeyDown(K) ? 1.f : 0.f; }; const FRotator G(0, Blick.Yaw, 0); FVector R = G.Vector() * (T(O.Tasten[O.KVor]) + T(EKeys::Up) - T(O.Tasten[O.KZurueck]) - T(EKeys::Down)) + FRotationMatrix(G).GetScaledAxis(EAxis::Y) * (T(O.Tasten[O.KRechts]) + T(EKeys::Right) - T(O.Tasten[O.KLinks]) - T(EKeys::Left)); const bool bStick = bPad && PadL.Size() > .2; if (bStick) R += G.Vector() * PadL.Y + FRotationMatrix(G).GetScaledAxis(EAxis::Y) * PadL.X; else bPadRennt = false; if (bLauf) R = Geh2; if(bSeil)R=FVector::ZeroVector; R = R.GetClampedToMaxSize(1);
			const float V = (T(O.Tasten[O.KRenn]) > 0 || (bPad && (PadLT > .4f || bPadRennt)) ? 14 : 6.5f) * (float)S.GehTempo(); FVector2D P(Pos.X, Pos.Y); P += FVector2D(R.X, R.Y) * V * Dt; const bool bM = InMine(); float Bm = 0; if (bM) MineSchritt(P, Bm); const FVector2D MineValid=P; const int32 K = Welt->StadtStufe(); FVector2D Zug; const bool bAufBand = Pos.Z < 1.2f && Welt->BandBei(FVector2D(Pos), Zug); if (bAufBand && bBoden) P += Zug * Dt; // Foerderbaender nehmen einen mit
			auto Kiste = [&](float X, float Y, float H, float Hoch) { const double Dx = P.X - X, Dy = P.Y - Y, L = H + Koerper; if (Pos.Z > Hoch || FMath::Abs(Dx) >= L || FMath::Abs(Dy) >= L) return; if (L - FMath::Abs(Dx) < L - FMath::Abs(Dy)) P.X = X + (Dx < 0 ? -L : L); else P.Y = Y + (Dy < 0 ? -L : L); };
			if (Pos.Z < 2.2) AKzWelt::LagerSchieb(P, Koerper);
			if (!bM) { Kiste(0, 0, 1.2f, 3); } for (const FKzMaschine& Ma : S.Masch) if (Ma.T != Kz::WMontage) { const FVector2D O_ = Kz::ZellOrt(Ma.Y * Kz::BX + Ma.X); Kiste(O_.X, O_.Y, 2.55f, 6); } if (!bM) for (int32 C : S.Dampf) { const FVector2D O_ = Kz::ZellOrt(C); Kiste(O_.X, O_.Y, .9f, 2.4f); } for(int32 I=0;I<FKzStand::HandWerkMax;++I)if(S.HatHandWerk(I)){const FVector O_=S.HandWerkOrt(I);Kiste(O_.X,O_.Y,1.35f,3);} if (S.Turm || S.Anteil() > .001) for (int32 I = 0; I < 4; ++I) Kiste(I & 1 ? 47.07f : -47.07f, I & 2 ? 47.07f : -47.07f, 17, 4.8f);
			for (int32 Nr = 0; Nr <= (int32)AKzWelt::bHaenger; ++Nr) { const FVector Wo = Nr ? AKzWelt::HaengO[bM] : AKzWelt::WagenO[bM]; const FRotator Wd(0, Nr ? AKzWelt::HaengG[bM] : AKzWelt::WagenG[bM], 0); FVector L = Wd.UnrotateVector(FVector(P.X - Wo.X, P.Y - Wo.Y, 0)); const bool Zuk=!Nr&&AKzWelt::bZuk; if(Zuk)L.X+=.20; const double A = (Nr ? 1.05 : Zuk?2.05:1.95) + Koerper - FMath::Abs(L.X), C = (Zuk?.80:.85) + Koerper - FMath::Abs(L.Y); if (A > 0 && C > 0 && Pos.Z < Wo.Z + 2.4) { if (A < C) L.X += L.X < 0 ? -A : A; else L.Y += L.Y < 0 ? -C : C; if(Zuk)L.X-=.20; const FVector Q = Wd.RotateVector(L); P = FVector2D(Wo.X + Q.X, Wo.Y + Q.Y); } }
			if(!bM)Welt->ModulSchieb(P,Pos,Koerper,1.35f); if (bM) {} else if (K == 0) { const FVector2D Von(Pos.X, Pos.Y); const FVector2D Zi = P; const int32 N = FMath::Max(1, FMath::CeilToInt32(FVector2D::Distance(Von, Zi) / .3)); P = Von; for (int32 I = 0; I < N; ++I) { P += (Zi - Von) / N; FKzParis::Get().Schieb(P, Pos.Z, Koerper); } } else if (P.Size() > (K < 9 ? 260 : 150)) P = P.GetSafeNormal() * (K < 9 ? 260 : 150);
			if(bM&&S.MineVoxelMode()) { // Other static props may push a point after terrain collision; revalidate before gravity.
				const FVector2D M=FVector2D(AKzWelt::MineO()),Q=P-M;
				if(!S.MineFits(Q.X,Q.Y,Pos.Z))P=MineValid;
				const FVector2D L=P-M;Bm=L.X<8.f?S.MineBodyFloor(L.X,L.Y,Pos.Z):(L.X>14&&L.X<16?.14f:0.f);
			}
			// Boden: Erde, Bruecke oder Turmetage
			float B = bM ? Bm : K == 0 ? FKzParis::Get().Boden(P) : .1f; for (int32 E = 0; E < 3; ++E) if (EtageDa(E) && Pos.Z > Et[E].Z - .8f && FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) < Et[E].Halb + .3f) B = Et[E].Z;
			if (Pos.Z > 40 && bBoden && B > 40) { P.X = FMath::Clamp(P.X, (double)-(B == Et[2].Z ? Et[2].Halb : B == Et[1].Z ? Et[1].Halb : Et[0].Halb) + .3, (double)(B == Et[2].Z ? Et[2].Halb : B == Et[1].Z ? Et[1].Halb : Et[0].Halb) - .3); P.Y = FMath::Clamp(P.Y, (double)-(B == Et[2].Z ? Et[2].Halb : B == Et[1].Z ? Et[1].Halb : Et[0].Halb) + .3, (double)(B == Et[2].Z ? Et[2].Halb : B == Et[1].Z ? Et[1].Halb : Et[0].Halb) - .3); }
			if (Pos.Z < 1.2f && Welt->BandBei(P, Zug)) B += .42f; if(!bM){Welt->ModulSchieb(P,Pos,Koerper,1.35f); B=Welt->ModulBoden(P,Pos.Z,B);}
			const FVector VorSeil=Pos;VZ=FMath::Max(VZ-15*Dt,-45.f);float Z=Pos.Z+VZ*Dt;const bool bVorher=bBoden;
			if(bM&&S.MineVoxelMode()) {
				const FVector2D L=P-FVector2D(AKzWelt::MineO());
				// No downward snap to the centre of a narrower hole. Land on the highest
				// supporting voxel under the WHOLE body and sweep both axes of gravity.
				if(VZ<=0)Z=FMath::Max(Z,B);
				const float Safe=S.MineSweepHeight(L.X,L.Y,Pos.Z,Z);if(!FMath::IsNearlyEqual(Safe,Z,.005f))VZ=0;Z=Safe;
				bBoden=VZ<=0&&Z<=B+.006f;if(bBoden){Z=B;if(!bVorher&&VZ< -6)SchrittTon(1.2f);VZ=0;}
			} else {if(!bM&&VZ>0&&Welt->ModulBlockiert(FVector(P,Z),Koerper,1.35f)){Z=Pos.Z;VZ=0;}if(bVorher&&VZ<=0&&Z-B<.45f)Z=B;bBoden=Z<=B;if(bBoden){Z=B;if(!bVorher&&VZ< -6)SchrittTon(1.2f);VZ=0;}}
			Pos=FVector(P.X,P.Y,Z);if(bSeil&&!bM)bSeil=false;if(bSeil)SeilLauf(VorSeil,Dt);
			const float Weg = R.Size() * V * Dt; Welt->Gang += Weg * .55f; if (bBoden && (Schritt += Weg) > (V > 8 ? 3.f : 1.9f)) { Schritt = 0; SchrittTon(.45f); }
			if (Pos.Z < 5 && EtageDa(0) == false) Welt->KabineOrt = FVector(FKzParis::AufzugX, FKzParis::AufzugY, .1f) * 100; else if (Pos.Z < 5 && bBoden && Welt->KabineOrt.Z > 500) Welt->KabineOrt = FVector(FKzParis::AufzugX, FKzParis::AufzugY, .1f) * 100; // Kabine kommt von allein zurueck
		}
		GoldGriff(false);
	}
	Nah = NahM = NahHandWerk = -1; if (!Faehrt() && BauN < 0)
	{
		float Best = 99; auto Pr = [&](int32 N, const FVector2D& O_, float R) { const float L = FVector2D::Distance(FVector2D(Pos), O_) / R; if (L < 1 && L < Best && Pos.Z < 4) { Best = L; Nah = N; return true; } return false; };
		for(int32 H=0;H<FKzStand::HandWerkMax;++H)if(S.HatHandWerk(H)&&Pr(H&1,FVector2D(S.HandWerkOrt(H)),3.8f))NahHandWerk=H; Pr(4, FVector2D(S.AktOrt(4)), 8); Pr(Pult, FVector2D(AKzWelt::PultOrt()), 2.9f);
		for (int32 I = 1; I < S.Masch.Num(); ++I) if (Pr(Maschine, Kz::ZellOrt(S.Masch[I].Y * Kz::BX + S.Masch[I].X), 5)) NahM = I; for (int32 I = 0; I < 2; ++I) Pr(Hantel + I, FVector2D(AKzWelt::TrainOrt(I)), 3.4f); if (bKran || AutoT >= 0) Nah = -1; else if (InMine() || FVector::Dist2D(Pos, AKzWelt::AutoOrt(false, 0)) < 6) MineNah(); if (FVector::Dist(Pos, Welt->KabineOrt / 100) < 5 && Best > .5f) Nah = Aufzug; if (S.Steht() && !S.bSchnitt && !bKran && !bSteg && !bFahrt && AutoT < 0 && LiftT < 0 && FVector::Dist2D(Pos, AKzWelt::FeierOrt()) < 4.6 && Pos.Z < 4) Nah = Schere;
	}
	if (BauN >= 0 && (Pos.Z > 6 || Faehrt()) && !bTest) BauAn(-1); BauBild(); XHalten(Dt);
	if ((Hand == Graben || Hand == Hacken) && (Nah == Graben || Nah == Hacken)) Hand = Nah; else if (Hand == Graben || Hand == Hacken) { if (!InMine()) HandAus(); } else if (Hand >= 0 && !HandZielPasst() && !bTest) HandAbbruch();
	Welt->MeinZeug = bSeil ? -1 : ZeugBild(); Welt->bVonAussen = bAussen; Welt->bImAuto = bFahrt; Welt->Fuesse = Pos * 100; Welt->Blick = Blick; Welt->Augen = (Pos + FVector(0, 0, Auge + (bBoden && !bAussen ? .035f * FMath::Sin(Welt->Gang * 2.4f) : 0))) * 100; if (bKran) Welt->Augen = Welt->KranKamera(bKranLast, Blick) * 100; if (bFahrt) Welt->Augen = FahrKamera() * 100;
}

// -KzTasten: drueckt echte Tasten ueber die Fensterverwaltung und prueft, ob das Spiel richtig reagiert
void AKzSteuerung::Tasten(float Dt)
{
	static int32 N = 0; static float T = 0; static FVector P0; static double G0 = 0; static int32 Fehler = 0; static bool bAn = false; T += Dt;
	auto Taste1 = [](FKey K, bool b) { FSlateApplication& A = FSlateApplication::Get(); const FKeyEvent E(K, FModifierKeysState(), A.GetUserIndexForKeyboard(), false, 0, 0); if (b) A.ProcessKeyDownEvent(E); else A.ProcessKeyUpEvent(E); };
	auto Pr = [&](const TCHAR* W, bool b) { UE_LOG(LogTemp, Display, TEXT("KZTASTEN %s %s Ort %s"), b ? TEXT("ok    ") : TEXT("FEHLER"), W, *Pos.ToCompactString()); if (!b) ++Fehler; ++N; T = 0; bAn = false; };
	auto Halte = [&](FKey K, float D) { if (!bAn) { bAn = true; T = 0; P0 = Pos; G0 = S.Griffe; Taste1(K, true); return false; } if (T < D) return false; Taste1(K, false); return true; };
	auto Tipp = [&](FKey K) { static bool bLos = false; if (!bAn) { bLos = false; return Halte(K, .2f); } if (T >= .2f && !bLos) { bLos = true; Taste1(K, false); } return T >= .5f; };
	switch (N)
	{
	case 0: if (T > 2) {
		// Destructive corruption simulation is allowed only in an empty slot of a dedicated QA UserDir.
		FString QA=FPaths::ConvertRelativePathToFull(Ordner()); FPaths::NormalizeDirectoryName(QA);
		const FString Probe=QA/TEXT("Turm3.txt");
		IFileManager& Dateien=IFileManager::Get();
		if (QA.Contains(TEXT("/LumenQA/")) && QA.EndsWith(TEXT("/Pruefung")) && !Dateien.FileExists(*Probe) && !Dateien.FileExists(*(Probe+TEXT(".alt"))) && !Dateien.FileExists(*(Probe+TEXT(".neu")))) {
			Dateien.MakeDirectory(*QA,true);
			FKzStand Alt,Neu,Pruef; Alt.Geld=FKzZahl(111); Neu.Geld=FKzZahl(222);
			const FString Reserve=Probe+TEXT(".alt");
			bool Gut=FFileHelper::SaveStringToFile(Alt.Packen(),*Reserve,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			Gut &= FFileHelper::SaveStringToFile(TEXT("kaputt"),*Probe,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			PlaetzeLesen(); Gut &= Plaetze[2].bDa && FMath::IsNearlyEqual(Plaetze[2].S.Geld.Num(),111.);
			Gut &= SchreibStand(2,Neu); FString Txt; Gut &= FFileHelper::LoadFileToString(Txt,*Reserve) && Pruef.Laden(Txt) && FMath::IsNearlyEqual(Pruef.Geld.Num(),111.);
			PlaetzeLesen(); Gut &= Plaetze[2].bDa && FMath::IsNearlyEqual(Plaetze[2].S.Geld.Num(),222.);
			Dateien.Delete(*Probe); Gut &= FFileHelper::SaveStringToFile(TEXT("kaputt"),*Reserve,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			PlaetzeLesen(); Gut &= Plaetze[2].bKaputt && !Plaetze[2].bDa;
			Loesche(2); Gut &= !Dateien.FileExists(*Probe) && !Dateien.FileExists(*Reserve);
			UE_LOG(LogTemp,Display,TEXT("KZTASTEN %s Spielstand Backup-Rettung, erneuter Save, kaputtes Einzelbackup, Loeschen (QA Slot 3)"),Gut?TEXT("ok    "):TEXT("FEHLER")); if(!Gut) ++Fehler;
		} else UE_LOG(LogTemp,Display,TEXT("KZTASTEN SKIP Backup-Pruefung (requires unused slot 3 in dedicated LumenQA/Pruefung)"));
        // Personal basket, lamp and slot continuity. Never touch other slots outside an empty QA userdir.
        const FString Zweit=QA/TEXT("Turm2.txt");
        if(QA.Contains(TEXT("/LumenQA/"))&&QA.EndsWith(TEXT("/Pruefung"))&&!Dateien.FileExists(*Zweit)&&!Dateien.FileExists(*(Zweit+TEXT(".alt")))&&!Dateien.FileExists(*(Zweit+TEXT(".neu")))&&!Dateien.FileExists(*Probe)&&!Dateien.FileExists(*(Probe+TEXT(".alt")))&&!Dateien.FileExists(*(Probe+TEXT(".neu")))){
          FKzStand Slot;Slot.Spielzeit=60;Slot.Ger[Kz::GHelm]=1;Slot.Netz();bool Gut=SchreibStand(1,Slot)&&SchreibStand(2,Slot);
          Starte(1); Gut&=!bHelmAn&&!Welt->bHelmAn; Korb[0]=FKzZahl(.023456789123);Korb[1]=FKzZahl(.034567891234);const FKzZahl Erst0=Korb[0],Erst1=Korb[1];bHelmAn=true;Welt->bHelmAn=true;Gut&=Sichern();
          Starte(2);Gut&=Korb[0].M==0&&Korb[1].M==0&&!bHelmAn&&!Welt->bHelmAn;Korb[0]=FKzZahl(.045678912345);const FKzZahl Zweit0=Korb[0];Gut&=Sichern();
          Starte(1);Gut&=Korb[0].M==Erst0.M&&Korb[0].E==Erst0.E&&Korb[1].M==Erst1.M&&Korb[1].E==Erst1.E;Gut&=S.KorbSicherung[0].M==0&&S.KorbSicherung[1].M==0&&!bHelmAn&&!Welt->bHelmAn;
          Starte(2);Gut&=Korb[0].M==Zweit0.M&&Korb[0].E==Zweit0.E&&Korb[1].M==0;ZumHaupt();Loesche(1);Loesche(2);
          UE_LOG(LogTemp,Display,TEXT("KZTASTEN %s Personal basket per-slot, exact cargo, headlamp off on load"),Gut?TEXT("ok    "):TEXT("FEHLER"));if(!Gut)++Fehler;
        }else UE_LOG(LogTemp,Display,TEXT("KZTASTEN SKIP personal basket slot QA (requires empty slots 2/3 in dedicated LumenQA)"));
		Loesche(0); Starte(0); { FVector Wo; FString Wt; auto Q = [&](const TCHAR* W, bool b) { UE_LOG(LogTemp, Display, TEXT("KZTASTEN %s %s Ziel %s"), b ? TEXT("ok    ") : TEXT("FEHLER"), W, *Wt); if (!b) ++Fehler; }; Q(TEXT("Neues Spiel fragt nach dem Tutorial"), !Frage.IsEmpty() && !Laeuft()); Antwort(false); Q(TEXT("Ohne Tutorial kein Wegpunkt"), Laeuft() && S.Tut == 0 && !TutWeg(Wo, Wt) && Hinweis().IsEmpty()); TutFrage(); Antwort(true); Q(TEXT("Mit Tutorial ein Wegpunkt"), S.Tut == 1 && TutWeg(Wo, Wt) && Hinweis().Contains(TEXT("1 von 15"))); FKzStand A; Q(TEXT("Tutorial wird gespeichert"), A.Laden(S.Packen()) && A.Tut == 1); } FSlateApplication::Get().SetAllUserFocusToGameViewport(); ++N; T = 0;  TSharedPtr<SWidget> Fk = FSlateApplication::Get().GetUserFocusedWidget(0); FVector2D Gr(0, 0); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Gr); UE_LOG(LogTemp, Display, TEXT("KZTASTEN Fokus %s Groesse %s Eingabe %s"), Fk ? *Fk->GetTypeAsString() : TEXT("keiner"), *Gr.ToString(), InputComponent ? *InputComponent->GetClass()->GetName() : TEXT("keine")); } break;
	case 1: if ((bAn || T > 1.5f) && Halte(EKeys::W, 1)) Pr(TEXT("W laeuft vorwaerts"), Pos.X < P0.X - 5); break;
	case 2: if (Halte(EKeys::D, .6f)) Pr(TEXT("D laeuft nach rechts"), Pos.Y < P0.Y - 3); break;
	case 3: if (Halte(EKeys::SpaceBar, .25f)) Pr(TEXT("Leertaste springt"), Pos.Z > .5f); break;
	case 4: // Mine: fahren, graben, hacken, laden, zurueck, ausladen
	{
		static int32 M = 0; static FVector2D K0; auto Ok = [&](const TCHAR* W, bool b) { UE_LOG(LogTemp, Display, TEXT("KZTASTEN %s %s Ort %s Nah %d"), b ? TEXT("ok    ") : TEXT("FEHLER"), W, *Pos.ToCompactString(), Nah); if (!b) ++Fehler; ++M; T = 0; bAn = false; };
		switch (M)
		{
		case 0: if (T > 1.2f) { Pos = AKzWelt::AutoOrt(false, 2) + FVector(0, -.3, .1); ++M; T = 0; } break;
		case 1: if ((bAn || T > .3f) && Halte(EKeys::E, .2f)) ++M; break;
		case 2: { static int32 U = 0; if (U == 0) { U = 1; Ok(TEXT("E steigt in die Ente ein"), bFahrt); --M; } else if (U == 1) { if (Halte(EKeys::W, 2)) { Ok(TEXT("W faehrt los"), Pos.X > P0.X + 6 && FahrV > 5); --M; U = 2; } } else if (U == 2) { if (Halte(EKeys::D, .7f)) { Ok(TEXT("D lenkt nach rechts"), AKzWelt::WagenG[0] > 12); --M; U = 3; AKzWelt::WagenO[0] = FVector(160, -24.6, .1); AKzWelt::WagenG[0] = 0; FahrL=0; FahrIn=FVector2D::ZeroVector; } }
			else if (U == 3) { if (Halte(EKeys::W, InMine() && AutoT<0 ? 0.f : 14.f)) { Ok(TEXT("Strasse fuehrt in den Vorort"), InMine() && AutoT < 0 && bFahrt); --M; U = 4; } } else if (U == 4) { if (Halte(EKeys::SpaceBar, 1.5f)) { Ok(TEXT("Leertaste bremst"), FMath::Abs(FahrV) < .5f); --M; U = 5; AKzWelt::WagenO[1] = AKzWelt::MineO() + FVector(11.5, -4, .02); AKzWelt::WagenG[1] = 90; } } else if (T > .3f || bAn) { if (Halte(EKeys::F, .2f)) Ok(TEXT("F steigt neben der Mine aus"), !bFahrt && InMine()); } } break;
		case 3: Blick = FRotator(0, 180, 0); if (!bAn) Pos = AKzWelt::MineO() + FVector(9.9, -6, 0); if ((bAn || T > .2f) && Halte(EKeys::W, 1.f)) Ok(TEXT("W laeuft durchs Gartentor"), Pos.X < AKzWelt::MineO().X + 6); break;
		case 4: { static int32 Kn = -1; if (Kn < 0) for (int32 I = 0; I < S.Knollen.Num() && Kn < 0; ++I) if (!S.Frei(S.Knollen[I]) && S.Knollen[I].Z > -.7f) Kn = I; const FKzKnolle& K = S.Knollen[FMath::Max(0, Kn)]; const FVector Zo = AKzWelt::MineO() + FVector(K.X + 1.6, K.Y, 0); if (!bAn) { Pos = FVector(Zo.X, Zo.Y, S.GartenZ(K.X + 1.6f, K.Y)); } Blick = (AKzWelt::MineO() + FVector(K.X, K.Y, K.Z) - Pos - FVector(0, 0, 1.12)).Rotation(); if ((bAn || T > .3f) && Halte(EKeys::E, 14)) Ok(TEXT("E graebt und hackt Erz"), S.GartenZ(K.X, K.Y) < -.05f && (Korb[0].M > 0 || Korb[1].M > 0)); } break;
		case 5: { static int32 Se = 0; if (Se < 2) { if (!Se) { Se = 1; Korb[0] = Korb[1] = FKzZahl(); for (int32 I = 0; I < 460; ++I) S.Grabe(0, 0); Pos = AKzWelt::MineO() + FVector(0, 0, S.GartenZ(0, 0)); UE_LOG(LogTemp, Display, TEXT("KZTASTEN Schacht %.1f m"), Pos.Z); T = 0; } else if ((bAn || T > .5f) && Halte(EKeys::F, 20)) { Se = 2; Ok(TEXT("F zieht am Seil aus dem Schacht"), !bSeil && Pos.Z > -.5 && S.GartenZ(0, 0) < -80); --M; } break; } } if (!bAn) { Korb[0] = FKzZahl(.02); Korb[1] = FKzZahl(.03); } Pos = AKzWelt::AutoOrt(true, 1) + FVector(0, -.6, 0); if ((bAn || T > .3f) && Halte(EKeys::E, .5f)) Ok(TEXT("E laedt den Korb ein"), S.Fuhre[1][0].M > 0 && S.Fuhre[1][1].M > 0 && Korb[0].M <= 0); break;
		case 6: if (!bAn) Pos = AKzWelt::AutoOrt(true, 2) + FVector(-.2, 0, 0); if ((bAn || T > .3f) && Halte(EKeys::E, .2f)) { ++M; T = 0; bAn = false; } break;
		case 7: if (!bAn && T < .1f) { AKzWelt::WagenO[1] = AKzWelt::MineO() + FVector(18.6, 40, .02); } if ((bAn || T > .3f) && Halte(EKeys::W, !InMine() && AutoT<0 ? 0.f : 14.f)) { Ok(TEXT("Strasse fuehrt zurueck zur Baustelle"), !InMine() && bFahrt && S.Fuhre[0][0].M > 0); Aussteigen(true); AKzWelt::WagenZurueck(); Pos = AKzWelt::AutoOrt(false, 1) + FVector(-.6, 0, .1); Blick = FRotator(-12, 0, 0); } break;
		case 8: if ((bAn || T > .2f) && Halte(EKeys::E, 1)) { Ok(TEXT("E laedt die Ente aus"), S.Lager[4].M > 0 && S.Lager[5].M > 0); FKzStand A; Ok(TEXT("Garten wird gespeichert"), A.Laden(S.Packen()) && !FMemory::Memcmp(A.Tief, S.Tief, sizeof(S.Tief)) && A.Knollen[0].N == S.Knollen[0].N); } break;
		default: ++N; T = 0; bAn = false; M = 0; break;
		}
	} break;
	case 5: // Kran von Hand
	{
		static int32 M = 0; static float V0 = 0; auto Ok = [&](const TCHAR* W, bool b) { UE_LOG(LogTemp, Display, TEXT("KZTASTEN %s %s Kran %.1f Grad %.1f m Hoehe %.1f"), b ? TEXT("ok    ") : TEXT("FEHLER"), W, Welt->KH.G, Welt->KH.R, Welt->KH.Z); if (!b) ++Fehler; ++M; T = 0; bAn = false; }; float D0, H0;
		switch (M)
		{
		case 0: S.Teile = S.TeileBei((AKzWelt::ModulGrenzen()[0] + .5) / AKzWelt::ModulGrenzen().Last()); Pos = AKzWelt::PultOrt() + FVector(.8, 0, 0); if (T > .4f) { ++M; T = 0; } break;
		case 1: { static int32 U = 0; if (U == 0) { if (Halte(EKeys::E, 5)) { Ok(TEXT("E faehrt mit dem Aufzug zur Galerie"), bSteg && !bKran && Pos.Z > 20); --M; U = 1; Blick = FRotator(0, 0, 0); } } else if (U == 1) { if (Halte(EKeys::W, 1)) { Ok(TEXT("W laeuft auf der Galerie, Reling haelt"), Pos.X > 3.1 && FVector2D(Pos).Size() < 3.6 && Pos.Z > 20); --M; U = 2; Pos = Welt->StegOrt(0, -2.9f); Blick = FRotator(0, Welt->KH.G - 90, 0); } }
			else if (U == 2) { if (Halte(EKeys::W, .6f)) { const FVector L = FRotator(0, -Welt->KH.G, 0).RotateVector(FVector(Pos.X, Pos.Y, 0)); Ok(TEXT("W geht durch die Tuer in die Kabine"), L.Y < -4.3); --M; U = 3; } } else if (Halte(EKeys::E, .3f)) Ok(TEXT("E setzt ans Pult"), bKran); } break;
		case 2: if (!bAn) V0 = Welt->KH.G; if (Halte(EKeys::D, 1.2f)) Ok(TEXT("D schwenkt"), Welt->KH.G > V0 + 5); break;
		case 3: if (!bAn) V0 = Welt->KH.R; if (Halte(EKeys::S, 1)) Ok(TEXT("S holt die Katze ein"), Welt->KH.R < V0 - 3); break;
		case 4: if (!bAn) V0 = Welt->KH.Z; if (Halte(EKeys::SpaceBar, 1)) Ok(TEXT("Leertaste hebt"), Welt->KH.Z > V0 + 3); break;
		case 5: { const FVector Zo = AKzWelt::SlotOrt(0); Welt->KH.G = 0; Welt->KH.R = Zo.X; Welt->KH.Z = 6; Welt->KH.vG = Welt->KH.vR = Welt->KH.vZ = 0; Welt->KH.Pend = FVector2D::ZeroVector; if ((bAn || T > .2f) && Tipp(EKeys::E)) Ok(TEXT("E haengt das Grossteil an"), Welt->KH.bHaengt); } break;
		case 6: if (Halte(EKeys::SpaceBar, 1.5f)) Ok(TEXT("Last haengt am Haken"), Welt->KH.bHaengt && Welt->LastP().Z > 3); break;
		case 7: { const FVector Zo = Welt->KH.M.Pv * AKzWelt::W / 100; if (!bAn) { Welt->KH.Sk = 1; Welt->KH.G = FMath::RadiansToDegrees(FMath::Atan2(Zo.Y, Zo.X)); Welt->KH.R = Zo.Size2D(); Welt->KH.Z = Zo.Z + 2.4f + Welt->KH.M.Hoch; Welt->KH.vG = Welt->KH.vR = Welt->KH.vZ = 0; Welt->KH.Pend = Welt->KH.PV = Welt->KH.HV = FVector2D::ZeroVector; } G0 = 0; const bool b = Welt->KranNah(S, D0, H0); if (!bAn && !b && T > .5f) { UE_LOG(LogTemp, Display, TEXT("KZTASTEN Ziel %s Abstand %.1f %.1f"), *Zo.ToCompactString(), D0, H0); } if ((bAn || T > .6f) && Tipp(EKeys::E)) { UE_LOG(LogTemp, Display, TEXT("KZTASTEN Gesetzt %d Geld %s Teile %s Fertig %d Haengt %d"), S.Gesetzt, *Kz::Fmt(S.Geld, true), *Kz::Fmt(S.Teile, true), S.KranFertig(), (int32)Welt->KH.bHaengt); Ok(TEXT("E setzt es ab und gibt Francs"), S.Gesetzt == AKzWelt::ModulGrenzen()[0] && S.Geld.M > 0); } } break;
		case 8: { static int32 U = 0; if (U == 0) { if (!bAn) { FVector Wo; FString Wt; const bool b = S.Tut == 2 && !TutWeg(Wo, Wt); UE_LOG(LogTemp, Display, TEXT("KZTASTEN %s Nach dem Kreis endet das Tutorial"), b ? TEXT("ok    ") : TEXT("FEHLER")); if (!b) ++Fehler; } if (Halte(EKeys::E, 1)) { Ok(TEXT("E halten steht auf"), bSteg && !bKran && Pos.Z > 20); --M; U = 1; } } else { if (!bAn) Pos = FVector(2.6, 0, Pos.Z); if ((bAn || T > .3f) && Halte(EKeys::E, 5)) Ok(TEXT("E faehrt wieder hinunter"), !bKran && !bSteg && LiftT < 0 && Pos.Z < 1); } } break;
		default: S.Teile = FKzZahl(); S.Gesetzt = 0; S.Abschnitt = 0; S.Wahl.Reset(); S.Offen = 0; Welt->Neu(S); S.Ger[Kz::GKran] = 1; ++N; T = 0; bAn = false; M = 0; break;
		}
	} break;
	case 6: S.Geld = FKzZahl(1000); Pos = FVector(80, 0, .1); if ((bAn || T > .3f) && Halte(EKeys::F, .1f)) Pr(TEXT("F stellt Montagetrupp ein"), S.L[4] == 1); break;
	case 7: if (Halte(EKeys::V, .1f)) Pr(TEXT("V Ansicht"), bAussen); break;
	case 8: if (Halte(EKeys::Tab, .2f)) Pr(TEXT("Tab oeffnet die Tafel"), bTafel && bShowMouseCursor); break;
	case 9: if (Halte(EKeys::Tab, .2f)) Pr(TEXT("Tab schliesst die Tafel"), !bTafel && !bShowMouseCursor); break;
	case 10: if (Halte(EKeys::Escape, .2f)) Pr(TEXT("Esc Pause"), Schirm == EKzSchirm::Pause); break;
	case 11: if (Halte(EKeys::Escape, .2f)) Pr(TEXT("Esc weiter"), Schirm == EKzSchirm::Spiel); break;
	case 12: S.Offen = 1; S.Mischen(); S.Teile = S.Soll() * .997; for (int32 I = 0; I < 9; ++I) S.Abschnitt = 9; if (Halte(EKeys::Two, .2f)) Pr(TEXT("2 nimmt eine Karte"), true); break;
	case 13: S.Offen = 0; S.Wahl.Reset(); bAussen = false; Pos = Welt->KabineOrt / 100 + FVector(1, 0, 0); if (T > .3f) { ++N; T = 0; } break;
	case 14: if (Halte(EKeys::E, 4.5f)) Pr(TEXT("Aufzug zur 1. Etage"), FMath::Abs(Pos.Z - 58) < .5f); break;
	case 15: if (Halte(EKeys::E, 4.5f)) Pr(TEXT("Aufzug zur 2. Etage"), FMath::Abs(Pos.Z - 116) < .5f); break;
	case 16: if (Halte(EKeys::E, 9.f)) Pr(TEXT("Aufzug zur Spitze"), FMath::Abs(Pos.Z - 277) < .5f); break;
	case 17: S.Teile = S.Soll(); if (T > 3) Pr(TEXT("fertiger Turm bleibt stehen"), S.Fertig() && S.Turm == 0 && Pos.Z > 270); break;
	case 18: if (Halte(EKeys::Enter, 1)) Pr(TEXT("Eingabe beginnt Turm 2"), S.Turm == 1 && Pos.Z < 5); break;
	case 19: { auto Achse = [](FKey K, float V) { FSlateApplication& A = FSlateApplication::Get(); A.ProcessAnalogInputEvent(FAnalogInputEvent(K, FModifierKeysState(), 0, false, 0, 0, V)); }; if (!bAn) { bAn = true; P0 = Pos; Achse(EKeys::Gamepad_LeftY, 1); T = 0; } else if (T > 1) { Achse(EKeys::Gamepad_LeftY, 0); Pr(TEXT("Pad: Stick laeuft"), Pos.X < P0.X - 4 && bPad); } } break;
	case 20: Pos = S.AktOrt(0) + FVector(0, 3, .1); if (!bAn) S.Lager[4] = S.Lager[5] = FKzZahl(20); S.Wahl.Reset(); S.Offen = 0; if ((bAn || T > .3f) && Halte(EKeys::Gamepad_RightTrigger, 3)) Pr(TEXT("Pad: RT arbeitet"), S.Griffe > G0 + 2 && Hand < 0); break;
	case 21: if (Halte(EKeys::Gamepad_FaceButton_Top, .7f)) Pr(TEXT("Pad: Y oeffnet Tafel"), bTafel); break;
	case 22: if (Halte(EKeys::Gamepad_RightShoulder, .5f)) Pr(TEXT("Pad: RB Reiter Geraete"), UI->Reiter == 5); break;
	case 23: S.Geld = FKzZahl(1e9); if (Halte(EKeys::Gamepad_DPad_Down, .6f)) Pr(TEXT("Pad: Steuerkreuz"), true); break;
	case 24: {
		// The Skilltree shortcut is now between the tab and the first shop row.
		// Verify its real gamepad route before moving to an actual equipment row.
		static int32 U=0, V0=0, Auswahl=-1, Rang0=0, Schritte=0;
		auto PruefSchritt=[&](const TCHAR* Name,bool b){UE_LOG(LogTemp,Display,TEXT("KZTASTEN %s %s"),b?TEXT("ok    "):TEXT("FEHLER"),Name);if(!b)++Fehler;++U;T=0;bAn=false;};
		if(U==0) { if(Halte(EKeys::Gamepad_FaceButton_Bottom,.4f)) PruefSchritt(TEXT("Pad: A oeffnet Skilltree in der Tafel"),bSkillTree); break; }
		if(U==1) { if(Halte(EKeys::Gamepad_RightShoulder,.35f)) PruefSchritt(TEXT("Pad: RB wechselt zum Minenzweig"),bSkillTree&&UI->SkillIsMine()); break; }
		if(U==2) { if(!bAn) {Auswahl=UI->SkillSelection();Rang0=Kz::Skills.IsValidIndex(Auswahl)?S.SkillLevel(Auswahl):-1;} if(Halte(EKeys::Gamepad_FaceButton_Bottom,.35f)) PruefSchritt(TEXT("Pad: A kauft den gewaehlten Minenskill"),bSkillTree&&Kz::Skills.IsValidIndex(Auswahl)&&S.SkillLevel(Auswahl)>Rang0); break; }
		if(U==3) { if(!bAn)Auswahl=UI->SkillSelection(); if(Halte(EKeys::Gamepad_DPad_Down,.35f)) PruefSchritt(TEXT("Pad: Steuerkreuz wechselt Skillknoten"),bSkillTree&&UI->SkillSelection()!=Auswahl); break; }
		if(U==4) { if(Halte(EKeys::Gamepad_FaceButton_Right,.35f)) PruefSchritt(TEXT("Pad: B schliesst Skilltree und laesst Tafel offen"),!bSkillTree&&bTafel); break; }
		if(U==5) {
			if(!bAn&&T>.5f&&UI->ShopRowsHit(FSlateApplication::Get().GetCursorPos())) {PruefSchritt(TEXT("Pad: Steuerkreuz erreicht Geraetezeile"),true);break;}
			if(Schritte>=6) {PruefSchritt(TEXT("Pad: Steuerkreuz erreicht Geraetezeile"),false);break;}
			if((bAn||T>.5f)&&Halte(EKeys::Gamepad_DPad_Down,.35f)){++Schritte;bAn=false;T=0;}
			break;
		}
		if(!bAn){V0=0;for(int32 G:S.Ger)V0+=G;}
		if(Halte(EKeys::Gamepad_FaceButton_Bottom,.4f)){int32 V1=0;for(int32 G:S.Ger)V1+=G;Pr(TEXT("Pad: A kauft in der Tafel"),V1>V0&&!bSkillTree&&UI->Reiter==5);}
		break;
	}
	case 25: if (Halte(EKeys::Gamepad_FaceButton_Right, .3f)) Pr(TEXT("Pad: B schliesst"), !bTafel); break;
	case 26: if (Halte(EKeys::Gamepad_Special_Right, .6f)) Pr(TEXT("Pad: Start Pause"), Schirm == EKzSchirm::Pause); break;
	case 27: if (Halte(EKeys::Gamepad_FaceButton_Bottom, .4f)) Pr(TEXT("Pad: A auf dem ersten Knopf spielt weiter"), Schirm == EKzSchirm::Spiel); break;
	case 28: Pos = AKzWelt::TrainOrt(0) + FVector(1, 0, .1f); { static int32 V0 = 0; if (!bAn) V0 = S.Train[0]; if ((bAn || T > .3f) && Halte(EKeys::E, .2f)) {const bool OK=Training.Aktiv()&&S.Train[0]==V0;Training.Cancel();TrainArt=-1;Pr(TEXT("E startet Krafttraining ohne Kauf"),OK);} } break;
	case 29: { static bool b = false; if (!b) { b = true; const int32 Q[7] = { 5, 5, 5, 5, 5, 5, 5 }; S.MusterAus(Q); T = 0; } if (T < 6) { Pos = FVector(Kz::ZellOrt(21 * Kz::BX + 9), .5); P0 = Pos; } if (T > 7) Pr(TEXT("Foerderband traegt einen"), Pos.X < P0.X - 1 && Pos.Z > .4f); } break;
	case 30: Pr(TEXT("Musterfabrik montiert von allein"), S.Fluss().M > 0); S.Masch.Reset(); FMemory::Memzero(S.Band); S.Netz(); S.Geld = FKzZahl(1e6); break;
	case 31: Pos = FVector(108, 0, .1); Blick = FRotator(-7, 180, 0); if ((bAn || T > .3f) && Halte(EKeys::B, .2f)) Pr(TEXT("B oeffnet Baumodus"), BauN == 0); break;
	case 32: Pos = FVector(108, 0, .1); if (Halte(EKeys::E, .3f)) Pr(TEXT("Nietenpresse steht"), S.Zahl(Kz::WNiete) == 1 && !S.Linien.Num()); break;
	case 33: if (Halte(EKeys::Four, .2f)) Pr(TEXT("4 waehlt Hochofen"), BauN == 3); break;
	case 34: Pos = FVector(108, 0, .1); Blick = FRotator(-5, 125, 0); if ((bAn || T > .3f) && Halte(EKeys::E, .3f)) Pr(TEXT("Hochofen steht"), S.Zahl(Kz::WOfen) == 1); break;
	case 35: if (Halte(EKeys::Five, .2f)) Pr(TEXT("5 waehlt Band"), BauN == 4); break;
	case 36: Pos = FVector(108, 0, .1); if ((bAn || T > .3f) && Halte(EKeys::E, .3f)) Pr(TEXT("Band faengt am Hochofen an"), BauA >= 0); break;
	case 37: Pos = FVector(108, 0, .1); Blick = FRotator(-7, 180, 0); if ((bAn || T > .4f) && Halte(EKeys::E, .3f)) Pr(TEXT("Band verbindet"), S.Linien.Num() == 1 && S.Linien[0].Nach.Num() == 1); break;
	case 38: S.Masch[2].Ein[4] = S.Masch[2].Ein[5] = FKzZahl(6); if (T > 8) Pr(TEXT("Eisen wird zu Nieten"), S.Masch[1].Ein[0].M > 0 && S.Masch[1].Aus.M > 0); break;
	case 39: if (Halte(EKeys::Nine, .2f)) Pr(TEXT("9 waehlt Verschieben"), BauN == 8); break;
	case 40: if (Halte(EKeys::Zero, .2f)) Pr(TEXT("0 waehlt Abreissen"), BauN == 9); break;
	case 41: Pos = FVector(108, 0, .1); if ((bAn || T > .3f) && Halte(EKeys::E, .3f)) Pr(TEXT("Abreissen"), S.Zahl(Kz::WNiete) == 0); break;
	case 42: { static int32 U = 0; static int32 V0 = 0; if (U == 0) { Pos = FVector(108, 0, .1); Blick = FRotator(-5, 125, 0); if (!bAn) V0 = S.Zahl(Kz::WOfen); if ((bAn || T > .3f) && Halte(EKeys::X, .4f)) { Pr(TEXT("X kurz baut nichts ab"), V0 == 1 && S.Zahl(Kz::WOfen) == 1); --N; U = 1; } break; } if (U == 1) { if ((bAn || T > .3f) && Halte(EKeys::X, 2.7f)) { Pr(TEXT("X halten baut den Hochofen ab"), S.Zahl(Kz::WOfen) == 0); --N; U = 2; S.BaueM(Kz::WOfen, 21 * Kz::BX + 18); } break; } } if (Halte(EKeys::Escape, .2f)) Pr(TEXT("Esc verlaesst Baumodus"), BauN < 0 && Schirm == EKzSchirm::Spiel); break;
	case 43: if (Halte(EKeys::Gamepad_FaceButton_Right, .3f)) Pr(TEXT("Pad: B baut"), BauN == 0); break;
	case 44: if (Halte(EKeys::Gamepad_RightShoulder, .3f)) Pr(TEXT("Pad: RB waehlt"), BauN == 1); break;
	case 45: Pos = FVector(108, 0, .1); if ((bAn || T > .3f) && Halte(EKeys::Gamepad_RightTrigger, .3f)) Pr(TEXT("Pad: RT stellt Walzwerk"), S.Zahl(Kz::WPlatte) == 1); break;
	case 46: BauAn(-1); if (S.Masch.Num() == 3) Pos = FVector(Kz::ZellOrt(S.Masch[2].Y * Kz::BX + S.Masch[2].X) + FVector2D(3.6, 0), .1); { static int32 L0 = 0; if (!bAn) L0 = S.L[Kz::WPlatte]; if ((bAn || T > .4f) && Halte(EKeys::F, .2f)) Pr(TEXT("F baut Maschine aus"), S.L[Kz::WPlatte] == L0 + 1); } break;
	case 47: { static int32 M0 = 0; if (!bAn) { S.Masch.Reset(); FMemory::Memzero(S.Band); S.Netz(); M0 = S.Masch.Num(); } if (Halte(EKeys::P, .3f)) Pr(TEXT("P baut nach Plan"), S.Masch.Num() == M0 + 1); } break;
	case 48: if (!bAn) { NeueTaste = O.KTafel; TasteSetzen(EKeys::G); } if (Halte(EKeys::G, .2f)) Pr(TEXT("Umbelegte Taste oeffnet die Tafel"), bTafel && KeyName(O.Tasten[O.KTafel]) == TEXT("G")); break;
	case 49: if (!bAn) { NeueTaste = O.KVor; TasteSetzen(EKeys::G); } if (Halte(EKeys::G, .2f)) { const bool b = bTafel && O.Tasten[O.KVor] == EKeys::G && O.Tasten[O.KTafel] == EKeys::W; bTafel = false; for (int32 I = 0; I < O.KZahl; ++I) O.Tasten[I] = O.Standard()[I]; TastenBinden(); OptionenSichern();
		bool bFix=true;
		for (const FKey& K : {EKeys::K,EKeys::L,EKeys::J,EKeys::H}) {
			NeueTaste=O.KVor; const FKey Alt=O.Tasten[O.KVor]; TasteSetzen(K);
			bFix &= O.Tasten[O.KVor]==Alt && NeueTaste==O.KVor;
			TasteSetzen(EKeys::Escape); bFix &= NeueTaste==-1 && O.Tasten[O.KVor]==Alt;
		}
		UE_LOG(LogTemp, Display, TEXT("KZTASTEN %s K/L/J/H fest belegt; Esc bricht Tastenbelegung ab"), bFix?TEXT("ok    "):TEXT("FEHLER"));
		if(!bFix) ++Fehler; Pr(TEXT("Belegte Tasten tauschen"), b); } break;
	case 50: { static int32 L0 = 0; if (!bAn) { S.Ger[Kz::GLack] = 1; L0 = S.Lack; bTafel = false; BauAn(-1); AKzWelt::WagenZurueck(); } Pos = AKzWelt::AutoOrt(false, 2); if ((bAn || T > .3f) && Halte(EKeys::R, .2f)) Pr(TEXT("R lackiert die Ente"), S.Lack == (L0 + 1) % Kz::LackZahl); } break;
	case 51: { static bool bNeu = false; static FKzZahl G; if (!bNeu) { bNeu = true; S.Teile = S.Soll(); S.Abschnitt = 10; S.Gesetzt = FKzTurm::Get().Teile.Num(); S.bSchnitt = false; S.bHalt = true; S.Offen = 0; S.Wahl.Reset(); HaltT = 45; } Pos = AKzWelt::FeierOrt() + FVector(1.5, 0, .05); if (!bAn) G = S.Geld; if ((bAn || T > 1) && Halte(EKeys::E, .3f)) Pr(TEXT("E schneidet das Band durch"), S.bSchnitt && S.Geld >= G + S.FeierLohn() * .9); } break;
	case 52: { static int32 Tu = 0; if (!bAn) Tu = S.Turm; if (Halte(EKeys::Enter, 1)) Pr(TEXT("Nach der Feier beginnt der naechste Turm"), S.Turm == Tu + 1 && !S.bSchnitt); } break;
	case 53: { UE_LOG(LogTemp, Display, TEXT("KZTASTEN FERTIG Fehler %d"), Fehler); const FString Ergebnis=FString::Printf(TEXT("KZTASTEN FERTIG Fehler %d\nRESULT=%s\n"),Fehler,Fehler?TEXT("FAIL"):TEXT("PASS")); const bool bQAFile=FFileHelper::SaveStringToFile(Ergebnis,*(FPaths::ProjectSavedDir()/TEXT("InputQA.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); ++N; FPlatformMisc::RequestExitWithStatus(false, Fehler || !bQAFile ? 1 : 0); } break;
	}
}
