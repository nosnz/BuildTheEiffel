// Der Kran zum Selberfahren: schwenken, Katze fahren, heben, Grossteil anhaengen und auf dem Turm absetzen. Meter und Grad
#include "KzSprache.h"
#include "KzSpiel.h"
#include "KzHoer.h"
#include "KzWelt.h"
#include "KzTurm.h"
#include "KzKlang.h"
#include "Components/TextRenderComponent.h"
static constexpr float Kz1 = 100 / AKzWelt::W; static const FVector BettO(52, 0, .3);
FVector AKzWelt::SlotOrt(int32 Teil) { int32 N = 0; for (int32 E : ModulGrenzen()) { if (Teil < E) break; ++N; } static const float Y[3] = { 0, 19, -19 }; return BettO + FVector(0, Y[N % 3], 0); }
FVector AKzWelt::HakenP3() const { const float A = FMath::DegreesToRadians(KH.G); return FVector(FMath::Cos(A) * KH.R, FMath::Sin(A) * KH.R, KH.Z); }
FVector AKzWelt::LastP() const { if(bKranSpiegel&&KranFern.Module>=0)return KranFern.Load; return HakenP3() + FVector(KH.Pend, -2.2f - KH.M.Hoch * KH.Sk); }
void AKzWelt::KranSteuer(float Dreh, float Lauf, float Heb, float Dt)
{
	const float K = KH.bHaengt ? 1.6f : 2.6f; const FVector A = HakenP3(); KH.vG = FMath::FInterpTo(KH.vG, Dreh * 20 * FMath::Min(1.f, 46 / FMath::Max(20.f, KH.R)), Dt, K); KH.vR = FMath::FInterpTo(KH.vR, Lauf * 13, Dt, K); KH.vZ = FMath::FInterpTo(KH.vZ, Heb * (12 + KranH * .12f), Dt, K * 1.6f);
	KH.G = FRotator::NormalizeAxis(KH.G + KH.vG * Dt); KH.R = FMath::Clamp(KH.R + KH.vR * Dt, 4.f, 90.f); const float Un = KH.bHaengt ? KH.M.Hoch * KH.Sk + 2.4f : 1.6f; const float Z = KH.Z + KH.vZ * Dt; KH.Z = FMath::Clamp(Z, Un, FMath::Max(Un, KranH - 3.4f)); if (Z != KH.Z) KH.vZ = 0;
	const FVector2D V = Dt > 0 ? FVector2D(HakenP3() - A) / Dt : FVector2D::ZeroVector, Be = (V - KH.HV) * FMath::Min(1.0, 3.0 * Dt); KH.HV = V; KH.PV += -Be * .55 - (KH.Pend * 1.7 + KH.PV * 1.5) * Dt; KH.Pend += KH.PV * Dt; KH.Pend = KH.Pend.GetClampedToMaxSize(4); // die Last pendelt etwas nach
}
bool AKzWelt::KranNah(const FKzStand& S, float& Weit, float& Hoch) const // Abstand zum Ziel: erst Grossteil, dann Einbauort
{
	if (KH.bHaengt) { const FVector D = KH.M.Pv / Kz1 - LastP(); Weit = D.Size2D(); Hoch = D.Z; return Weit < 3.5f && FMath::Abs(Hoch) < 3; } if (S.KranFertig() <= S.Gesetzt) { Weit = -1; Hoch = 0; return false; } const FModul M = ModulVon(S.Gesetzt); const FVector D = SlotOrt(S.Gesetzt) + FVector(0, 0, M.Hoch * M.Gr + 2.2f) - HakenP3(); Weit = D.Size2D(); Hoch = D.Z; return Weit < 4.5f && Hoch > -4;
}
FVector AKzWelt::KranZiel(const FKzStand& S) const { return KH.bHaengt ? KH.M.Pv / Kz1 + FVector(0, 0, KH.M.Hoch + 1) : SlotOrt(S.Gesetzt) + FVector(0, 0, 9); }
int32 AKzWelt::KranGreif(const FKzStand& S, bool& bPunkt) // 0 nichts, -1 angehaengt, sonst Ende des abgesetzten Grossteils
{
	float D, H; bPunkt = false; if (!KranNah(S, D, H)) return 0; if (!KH.bHaengt) { KH.M = ModulVon(S.Gesetzt); KH.Sk = KH.M.Gr; KH.bHaengt = true; KH.Z = FMath::Max(KH.Z, KH.M.Hoch * KH.Sk + 2.5f); KH.Von = KH.Z; return -1; }
	bPunkt = D < 1; KH.bHaengt = false; KranM.B = KH.M.B; Setzort = KH.M.Pv / Kz1 + FVector(0, 0, KH.M.Hoch / 2); Staub(Setzort * Kz1, FLinearColor(1, .5f, .12f), 18, 300, .5f); Ruettel = FMath::Max(Ruettel, .3f); return KH.M.B;
}
void AKzWelt::KranHand(const FKzStand& S, float Dt)
{
	const TArray<int32>& G = ModulGrenzen(); const int32 Alle = G.Last(); const double X = S.Anteil() * Alle; const int32 N = FMath::Clamp((int32)(X + 1e-6), 0, Alle); if(!bKranSpiegel){KranM.B = FMath::Max(KranM.B, S.Gesetzt); if (KH.bHaengt && KH.M.A != KranM.B) KH.bHaengt = false; KranBild.bManual=true; KranBild.Phase=-1; KranBild.AutoNext=0;} Ziel = (BettO + FVector(0, 0, 1)) * Kz1;
	int32 A = 0, Z = 0; for (int32 E : G)
	{
		if (E > KranM.B) { const FModul M = ModulVon(A); const FVector O = SlotOrt(A); if (E <= N) { if (!(KH.bHaengt && A == KH.M.A)) ZeigModul(M, M.B, 0, O, M.Gr); if (++Z >= 3) break; } else { const int32 Bis = FMath::Clamp(N, M.A, M.B); ZeigModul(M, Bis, (float)FMath::Clamp(X - Bis, 0., 1.), O, M.Gr); const FKzTeil& Q = FKzTurm::Get().Teile[FMath::Min(Bis, M.B - 1)]; Ziel = O * Kz1 + ((Q.bPlatte ? Q.A : (Q.A + Q.B) / 2) - M.Pv) * M.Gr; break; } } A = E;
	}
	const float Oben = KranM.B > 0 ? FKzTurm::Get().Gipfel[KranM.B - 1] / Kz1 : 0, Soll = FMath::Max(50.f, Oben + 38), Vor = KranH; if(!bKranSpiegel) KranH = KranH < 1 ? Soll : FMath::FInterpConstantTo(KranH, Soll, Dt, 9); if (Vor > 1 && Fuesse.Z / 100 > Vor - 4 && FMath::Abs(Fuesse.X) < 1000 && FMath::Abs(Fuesse.Y) < 1000) { Fuesse.Z += (KranH - Vor) * 100; Augen.Z += (KranH - Vor) * 100; } /* der Kran waechst: wer oben steht, faehrt im selben Bild mit */ if (!bKranSpiegel && !bKranAn) KranSteuer(0, 0, 0, Dt);
	if (KH.bHaengt)
	{
		if(!bKranSpiegel) KH.Sk = FMath::Max(KH.Sk, FMath::Lerp(KH.M.Gr, 1.f, FMath::SmoothStep(1.f, 16.f, KH.Z - KH.Von))); const float P = .5f + .5f * FMath::Sin(Uhr * 4); float D, H; const FLinearColor F = KranNah(S, D, H) ? FLinearColor(.15f, 1, .3f, .7f + .5f * P) : FLinearColor(1, .62f, .08f, .35f + .45f * P); ZeigModul(KH.M, KH.M.B, 0, KH.M.Pv / Kz1, 1, &F);
		const FVector L = LastP(); const float Tz = KH.M.Pv.Z / Kz1; if (L.Z - Tz > .5f) Zeig(0, FTransform(FQuat::Identity, FVector(L.X, L.Y, (L.Z + Tz) / 2) * Kz1, FVector(.14f, .14f, L.Z - Tz) * Kz1 / 100), F); Zeig(0, FTransform(FRotator(0, 45, 0), FVector(L.X, L.Y, Tz + .2f) * Kz1, FVector(1.6f, 1.6f, .12f) * Kz1 / 100), F); ZeigKranLast(KH.M,L,KH.Sk);
	}
	else if (bKranAn && S.KranFertig() > S.Gesetzt) { const FVector O = SlotOrt(S.Gesetzt); Zeig(0, FTransform(FRotator(0, Uhr * 60, 0), (O + FVector(0, 0, 8.5f + .5f * FMath::Sin(Uhr * 3))) * Kz1, FVector(.9f) * Kz1 / 100), FLinearColor(1, .62f, .08f, .9f)); }
	bZielH = KH.bHaengt || S.KranFertig() > S.Gesetzt; if (KH.bHaengt) ZielH = KH.M.Pv / Kz1 + FVector(0, 0, KH.M.Hoch + 2.2f); else if (bZielH) { const FModul Mz = ModulVon(S.Gesetzt); ZielH = SlotOrt(S.Gesetzt) + FVector(0, 0, Mz.Hoch * Mz.Gr + 2.2f); }
	const FVector H = HakenP3(); KranZeig(FVector2D(H), H.Z, KH.bHaengt, LastP(), KH.M, KH.Sk, KranM.B >= Alle);
}
FVector AKzWelt::KranKamera(bool bLast, const FRotator& B) const { if (!bLast) return FVector(0, 0, KranH) + FRotator(0, KH.G, 0).RotateVector(FVector(1.2f, -5.05f, -.6f)); const FVector M = KH.bHaengt ? LastP() + FVector(0, 0, KH.M.Hoch * KH.Sk * .5f) : HakenP3(); FVector O = M - B.Vector() * (KH.bHaengt ? 30 : 24) + FVector(0, 0, 3); O.Z = FMath::Max(O.Z, 1.5); return StandZ?KameraSweep(*StandZ,M,O,.28f,false,false,true):O; }

// ---------------------------------------------------------------- Kabine: Galerie fest am Mast, Kabine dreht mit, Monitor mit kleinem Kranmodell
static const FVector MonO(2.35, -4.45, -.46);
void AKzWelt::KabineBau()
{
	auto Einzel = [this](const TCHAR* N, bool bSch) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Netz(N)); ArtOberflaechen(C); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetCastShadow(bSch); C->SetupAttachment(RootComponent); C->RegisterComponent(); return C; };
	Gal = Einzel(TEXT("SM_G_Galerie"), true); Kab = Einzel(TEXT("SM_G_Kabine"), true); for (auto& C : { Gal, Kab }) if (C) C->SetRelativeScale3D(FVector(1 / W)); if (!Kab) return;
	auto An = [&Einzel](const TCHAR* N, USceneComponent* An_, const FTransform& X) { UStaticMeshComponent* C = Einzel(N, false); if (C) { C->AttachToComponent(An_, FAttachmentTransformRules::KeepRelativeTransform); C->SetRelativeTransform(X); } return C; };
	for (int32 I = 0; I < 2; ++I) if (auto* C = An(TEXT("SM_G_KHebel"), Kab, FTransform(FVector(1.44, -5.05 + (I ? .46 : -.46), -1.22) * 100))) Hebel.Add(C);
	Schirm3 = An(TEXT("SM_G_Monitor"), Kab, FTransform(FRotationMatrix::MakeFromXZ(FVector(1.2, -5.05, -.6) - MonO, FVector::UpVector).ToQuat(), MonO * 100, FVector(.62))); if (!Schirm3) return;
	static const TCHAR* Na[11] = { TEXT("SM_G_MWWeiss"), TEXT("SM_G_MWGelb"), TEXT("SM_G_MWGelb"), TEXT("SM_G_MWWeiss"), TEXT("SM_G_MWWeiss"), TEXT("SM_G_MWRot"), TEXT("SM_G_MWBlau"), TEXT("SM_G_MWGruen"), TEXT("SM_G_MWGelb"), TEXT("SM_G_MWRot"), TEXT("SM_G_MWGruen") };
	for (int32 I = 0; I < 11; ++I) if (auto* C = An(Na[I], Schirm3, FTransform::Identity)) MonT.Add(C);
	MonText = NewObject<UTextRenderComponent>(this); MonText->SetupAttachment(Schirm3); MonText->RegisterComponent(); MonText->SetCollisionEnabled(ECollisionEnabled::NoCollision); MonText->SetCastShadow(false); MonText->SetHorizontalAlignment(EHTA_Center); MonText->SetVerticalAlignment(EVRTA_TextCenter); MonText->SetWorldSize(5.2f); MonText->SetTextRenderColor(FColor(235, 250, 245)); MonText->SetRelativeLocation(FVector(2.4, 0, -23.2));
}
void AKzWelt::KabineZeig(bool bWeg, float G)
{
	if (!Gal || !Kab) return; Gal->SetVisibility(!bWeg); Kab->SetVisibility(!bWeg); for (auto& C : Hebel) C->SetVisibility(!bWeg); Gal->SetRelativeLocation(FVector(0, 0, KranH) * Kz1); Kab->SetRelativeLocationAndRotation(FVector(0, 0, KranH) * Kz1, FRotator(0, G, 0));
	if (!Schirm3 || MonT.Num() < 11) return; const bool b = !bWeg && FVector::Dist(Augen / 100, FVector(0, 0, KranH)) < 16; Schirm3->SetVisibility(!bWeg); for (auto& C : MonT) C->SetVisibility(b); MonText->SetVisibility(b); if (!b) return;
	Hebel[0]->SetRelativeRotation(FRotator(-FMath::Clamp(KH.vR * 1.6f, -20.f, 20.f), 0, FMath::Clamp(KH.vG, -20.f, 20.f))); Hebel[1]->SetRelativeRotation(FRotator(FMath::Clamp(KH.vZ * 1.2f, -20.f, 20.f), 0, 0));
	// Schirm in Metern: Re nach rechts, Ho nach oben. Links die Seitenansicht, rechts der Blick von oben
	auto Setze = [this](int32 I, float Re, float Ho, float Br, float Hh, float Vor = 0, const FQuat& Q = FQuat::Identity) { MonT[I]->SetRelativeTransform(FTransform(Q, FVector(2.2f + Vor, -Re * 100, Ho * 100), FVector(.003f, FMath::Max(Br, .001f), FMath::Max(Hh, .001f)))); };
	auto Rx = [](float R) { return -.34f + FMath::Clamp(R, 0.f, 92.f) / 90 * .44f; }; auto Hy = [this](float Z) { return -.16f + FMath::Clamp(Z / KranH, 0.f, 1.f) * .36f; };
	const float X = Rx(KH.R), Y = Hy(KH.Z), O = Hy(KranH), U = Hy(0); Setze(0, -.12f, U, .47f, .006f); Setze(1, -.34f, (U + O) / 2 + .015f, .014f, O - U + .06f); Setze(2, -.11f, O + .012f, .49f, .012f); Setze(3, X, O, .03f, .016f, .2f); Setze(4, X, (O + Y) / 2, .004f, O - Y, .1f); Setze(5, X, Y, .018f, .018f, .3f);
	const float Lh = KH.bHaengt ? FMath::Clamp(KH.M.Hoch * KH.Sk / KranH * .36f, .012f, .16f) : 0; MonT[6]->SetVisibility(KH.bHaengt); if (KH.bHaengt) Setze(6, X, Y - .012f - Lh / 2, .04f, Lh, .2f);
	const FVector2D M(.27, .075); auto Plan = [&](int32 I, const FVector2D& P, float Gr, float Vor) { const FVector2D Q = P.GetClampedToMaxSize(92) / 90 * .11; Setze(I, M.X + Q.Y, M.Y + Q.X, Gr, Gr, Vor); }; const float A = FMath::DegreesToRadians(KH.G); const FVector Ri(0, -FMath::Sin(A), FMath::Cos(A)); MonT[8]->SetRelativeTransform(FTransform(FQuat(FVector(1, 0, 0), -FMath::Atan2(Ri.Y, Ri.Z)), FVector(2.2, -M.X * 100, M.Y * 100) + Ri * 4.6, FVector(.003, .01, .125))); Plan(9, FVector2D(HakenP3()), .018f, .3f);
	const bool bBl = bZielH && FMath::Frac(Uhr * 1.6f) < .72f; MonT[7]->SetVisibility(bBl); MonT[10]->SetVisibility(bBl); if (bBl) { Setze(7, Rx((float)ZielH.Size2D()), Hy((float)ZielH.Z), .026f, .026f, .15f); Plan(10, FVector2D(ZielH), .024f, .15f); }
	static FString Alt; const FString N = Kz::Sprich(FString::Printf(TEXT("Vor %d m    Haken %d m    Dreh %d"), FMath::RoundToInt(KH.R), FMath::RoundToInt(KH.Z), FMath::RoundToInt(KH.G))); if (N != Alt) { Alt = N; MonText->SetText(FText::FromString(N)); }
}

// ================================================================ Der Spieler am Kran
void AKzSteuerung::KranSelbst(bool b) { if ((Laeuftweiter() && !b && (Welt->KH.bHaengt || (Offen() && Netz && Netz->KranBediener>=0))) || b == S.bKranSelbst || (b && S.Ger[Kz::GKran] <= 0)) return; S.bKranSelbst = b; if (Gast()) Senden(TuKranArt, b); }
void AKzSteuerung::KranAn(bool b) // hinsetzen und aufstehen
{
	if (b == bKran) return;
 if(b && Netz && Netz->KranBediener>=0 && Netz->KranBediener!=MeineId()){Ton((int32)EKzTon::Nein);Melde(TEXT("Kran besetzt"),TEXT("Ein Mitspieler bedient den Kran."),3);return;}
 if(Gast()){bKranSitzOK=false;KranInputT=0;Senden(TuKranSitz,b?1:0);}
 else if(Offen()&&Netz){if(b)Netz->KranBediener=MeineId();else if(Netz->KranBediener==MeineId())Netz->KranBediener=-1;}
 HandAus(); bKran = b; EHalt = 0; bKranLast = false; PadHeb = 0; Welt->bKranAn = b; Ton((int32)EKzTon::Klick); if (b) { bSteg = false; KranBl = Blick; KranSelbst(true); const FVector D = Welt->HakenP3() - Welt->KranKamera(false, Blick); Blick = D.Rotation(); Blick.Pitch = FMath::Clamp(Blick.Pitch, -10.0, 0.0); }
	else { bSteg = true; StegG = Welt->KH.G; Pos = Welt->StegOrt(.1f, -5.05f); Blick = FRotator(-6, Welt->KH.G + 60, 0); }
}
void AKzSteuerung::KranTat()
{
 if(Gast()){if(bKranSitzOK)Senden(TuKran,0);else Ton((int32)EKzTon::Nein);return;}
 KranTatAutoritaet();
}
void AKzSteuerung::KranTatAutoritaet(AKzSteuerung* Remote)
{
 // The host alone decides whether the current hook can pick up or set down.
 bool bPunkt=false; const int32 E=Welt->KranGreif(S,bPunkt);
 if(!E){if(Remote)Remote->ClientKranResult(0,false,FString());else Ton((int32)EKzTon::Nein);return;}
 if(E<0){if(Remote)Remote->ClientKranResult(-1,false,FString());else Laut(EKzLaut::Haken);return;}
 const FKzZahl G0=S.Geld;
 if(!S.Setze(E,bPunkt)){if(Remote)Remote->ClientKranResult(0,false,FString());return;}
 StandT=0;
 const FString Bonus=FString::Printf(TEXT("+%s Francs fürs Einsetzen"), *Kz::Fmt(S.Geld - G0));
 if(Remote){Remote->ClientKranResult(E,bPunkt,Bonus);return;}
 Laut(EKzLaut::Grossteil);Ton((int32)EKzTon::Gold,bPunkt?1.2f:.9f,.6f);Melde(bPunkt?TEXT("Punktlandung!"):TEXT("Sitzt!"),Bonus,3);
}
void AKzSteuerung::ClientKranResult_Implementation(int32 Result,bool bPoint,const FString& Bonus)
{
 ++KranResultNr;KranResultLast=Result;
 if(!Result){Ton((int32)EKzTon::Nein);Melde(TEXT("Haken noch nicht am Ziel"),TEXT("Richte den Kran genauer aus."),2);return;}
 if(Result<0){Laut(EKzLaut::Haken);Melde(TEXT("Modul angehängt"),TEXT("Hebe das Modul zum leuchtenden Ziel."),2);return;}
 Laut(EKzLaut::Grossteil);Ton((int32)EKzTon::Gold,bPoint?1.2f:.9f,.6f);Melde(bPoint?TEXT("Punktlandung!"):TEXT("Sitzt!"),Bonus,3);
}
void AKzSteuerung::KranLauf(float Dt)
{
	if (EHalt > 0) { if (!IsInputKeyDown(O.Tasten[O.KArbeit])) { EHalt = 0; KranTat(); } else if ((EHalt += Dt) > .6f) { EHalt = 0; KranAn(false); return; } }
	auto T = [this](FKey K) { return !bLauf && IsInputKeyDown(K) ? 1.f : 0.f; }; float D = T(O.Tasten[O.KRechts]) + T(EKeys::Right) - T(O.Tasten[O.KLinks]) - T(EKeys::Left), L = T(O.Tasten[O.KVor]) + T(EKeys::Up) - T(O.Tasten[O.KZurueck]) - T(EKeys::Down), H = T(O.Tasten[O.KHoch]) - T(O.Tasten[O.KRenn]); if (bPad) { if (PadL.Size() > .2) { D += PadL.X; L += PadL.Y; } H += PadHeb - (PadLT > .2f ? PadLT : 0); }
	const float G = Welt->KH.G; if(Gast()){
  if(bKranSitzOK && (KranInputT-=Dt)<=0){KranInputT=.05f;ServerKranInput(FVector(FMath::Clamp(D,-1.f,1.f),FMath::Clamp(L,-1.f,1.f),FMath::Clamp(H,-1.f,1.f)));}
 }else Welt->KranSteuer(FMath::Clamp(D, -1.f, 1.f), FMath::Clamp(L, -1.f, 1.f), FMath::Clamp(H, -1.f, 1.f), Dt); Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + FMath::FindDeltaAngleDegrees(G, Welt->KH.G)); if (S.Turm != KranTurm) AnStart(); else if (S.Steht()) { KranAn(false); LiftAn(false); } else { Welt->LiftZ = Welt->LiftOben(); Pos = Welt->StegOrt(1.15f, -5.05f); }
}
FString AKzSteuerung::KranText(bool bZwei) const
{
	if (Nah == Pult && !bKran) return bZwei ? (S.Ger[Kz::GKran] > 0 ? FString(TEXT("Der Kranführer macht weiter, sobald du aussteigst")) : FString::Printf(TEXT("Fertige Großteile: %d"), S.KranWartet())) : FString(TEXT("[{E}]  mit dem Aufzug hoch zur Krankabine"));
	if (bZwei) return bPad ? TEXT("Linker Stick  schwenken und Katze fahren   A  heben   LT  senken   Ansicht  Kamera   X  aufstehen") : TEXT("{A} und {D}  schwenken   {W} und {S}  Katze fahren   {LEER}  heben   {UM}  senken   {V}  Kamera   {E} halten  aufstehen"); float W, H; const bool b = Welt->KranNah(S, W, H); if (W < 0) return TEXT("Kein Großteil fertig. Montier erst weiter."); if (b) return Welt->KH.bHaengt ? (W < 1 ? TEXT("[{E}]  absetzen: Punktlandung!") : TEXT("[{E}]  absetzen")) : TEXT("[{E}]  Großteil anhängen");
	return FString(Welt->KH.bHaengt ? TEXT("Zum leuchtenden Platz: ") : TEXT("Zum Großteil: ")) + FString::Printf(TEXT("noch %d m"), FMath::RoundToInt(W)) + (FMath::Abs(H) > 3 ? FString::Printf(TEXT(", %d m %s"), FMath::RoundToInt(FMath::Abs(H)), H > 0 ? TEXT("höher") : TEXT("tiefer")) : TEXT(""));
}
