// Controller: Sticks und Tasten im Spiel, in Menues ein Zeiger, der mit dem Steuerkreuz von Knopf zu Knopf springt
#include "KzSpiel.h"
#include "KzSprache.h"
#include "KzUI.h"
#include "KzWelt.h"
#include "KzKlang.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/ArrangedChildren.h"
#include "Layout/WidgetPath.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SScrollBox.h"
class FKzPad : public IInputProcessor
{
public:
	TWeakObjectPtr<AKzSteuerung> P; TWeakPtr<SWidget> Ziel; float ZielT = 0, RollT = 0; double Selbst = 0; bool bWarMenue = false;
	bool Darf(FSlateApplication& A) const { const bool bManageQA=P.IsValid()&&P->bTest&&FParse::Param(FCommandLine::Get(),TEXT("KzManagementQA")); return P.IsValid() && (!P->bTest||bManageQA) && !P->bLauf && (A.IsActive() || P->bTasten||bManageQA); }
	virtual void Tick(const float Dt, FSlateApplication& A, TSharedRef<ICursor> Cur) override
	{
		AKzSteuerung* C = P.Get(); if (!C) return; if (!A.IsActive() && !C->bTasten) { C->PadL = C->PadR = FVector2D::ZeroVector; C->PadLT = 0; C->bTrainPadA = C->bTrainPadRT = false; return; }
		const bool bMenue = !C->Laeuft() && !C->Training.Aktiv() && !C->bSkillTree; if (bMenue && !bWarMenue && C->bPad) { ZielT = .45f; Ziel.Reset(); } bWarMenue = bMenue; if (!bMenue) { ZielT = 0; return; } if (!C->bPad) return;
		if (ZielT > 0) { ZielT -= Dt; if (!Ziel.IsValid()) { if (ZielT < .3f) Spring(A, FVector2D::ZeroVector); } else Zeig(A, Mitte(*Ziel.Pin())); }
		if (const float L = C->PadL.Size(); L > .22f) { ZielT = 0; Zeig(A, A.GetCursorPos() + FVector2D(C->PadL.X, -C->PadL.Y) * L * 1100 * FMath::Min(Dt, .05f)); }
		if ((RollT -= Dt) <= 0 && FMath::Abs(C->PadR.Y) > .3f) { RollT = .05f; const FPointerEvent E(0, A.GetCursorPos(), A.GetCursorPos(), TSet<FKey>(), EKeys::Invalid, (float)C->PadR.Y * .5f, FModifierKeysState()); A.ProcessMouseWheelOrGestureEvent(E, nullptr); }
	}
	static FVector2D Mitte(const SWidget& W) { const FGeometry& G = W.GetCachedGeometry(); return FVector2D(G.LocalToAbsolute(G.GetLocalSize() * .5f)); }
	void Zeig(FSlateApplication& A, const FVector2D& O) { Selbst = FPlatformTime::Seconds(); const FVector2D V = A.GetCursorPos(); A.SetCursorPos(O); A.ProcessMouseMoveEvent(FPointerEvent(0, O, V, TSet<FKey>(), EKeys::Invalid, 0, FModifierKeysState()), true); }
	void Klick(FSlateApplication& A, const FVector2D& O) { Selbst = FPlatformTime::Seconds(); TSet<FKey> K; K.Add(EKeys::LeftMouseButton); A.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, O, O, K, EKeys::LeftMouseButton, 0, FModifierKeysState())); A.ProcessMouseButtonUpEvent(FPointerEvent(0, O, O, TSet<FKey>(), EKeys::LeftMouseButton, 0, FModifierKeysState())); }
	struct FKnopf { TSharedRef<SWidget> W; TSharedPtr<SScrollBox> Rolle; };
	static void Sammle(const TSharedRef<SWidget>& W, TSharedPtr<SScrollBox> R, TArray<FKnopf>& L)
	{
		if (!W->GetVisibility().IsVisible()) return; const FString T = W->GetTypeAsString(); if (T == TEXT("SScrollBox")) R = StaticCastSharedRef<SScrollBox>(W); if (T == TEXT("SButton") || T == TEXT("SSlider") || T == TEXT("SEditableTextBox")) { L.Add({ W, R }); return; }
		FChildren* K = W->GetChildren(); for (int32 I = 0; K && I < K->Num(); ++I) Sammle(K->GetChildAt(I), R, L);
	}
	static bool Trifft(FSlateApplication& A, const TSharedRef<SWidget>& W, const FVector2D& O) { return A.LocateWindowUnderMouse(O, A.GetInteractiveTopLevelWindows(), false).ContainsWidget(&W.Get()); }
	void Spring(FSlateApplication& A, FVector2D R) // R = Null: der erste Knopf
	{
		AKzSteuerung* C = P.Get(); if (!C || !C->UI) return; TArray<FKnopf> L; Sammle(C->UI.ToSharedRef(), nullptr, L); const FVector2D Von = ZielT > 0 && Ziel.IsValid() ? Mitte(*Ziel.Pin()) : A.GetCursorPos(); float Best = 1e9f; const FKnopf* Z = nullptr;
		if (R.X != 0) for (const FKnopf& Q : L) if (Q.W->GetTypeAsString() == TEXT("SSlider") && Q.W->GetCachedGeometry().IsUnderLocation(Von) && Trifft(A, Q.W, Von)) // Regler
		{
			const FGeometry& G = Q.W->GetCachedGeometry(); const float V = FMath::Clamp(StaticCastSharedRef<SSlider>(Q.W)->GetValue() + .05f * (float)R.X, 0.f, 1.f), Rand = FMath::Min(11.f, G.GetLocalSize().X * .1f); const FVector2D O(G.LocalToAbsolute(FVector2f(FMath::Lerp(Rand, (float)G.GetLocalSize().X - Rand, V), G.GetLocalSize().Y * .5f))); Klick(A, O); Zeig(A, O); ZielT = 0; return;
		}
		for (const FKnopf& Q : L)
		{
			const FVector2D M = Mitte(*Q.W); if (Q.W->GetCachedGeometry().GetLocalSize().X < 2) continue; bool bDa = Trifft(A, Q.W, M); if (!bDa && Q.Rolle && !Q.Rolle->GetCachedGeometry().IsUnderLocation(M)) bDa = Trifft(A, Q.Rolle.ToSharedRef(), Mitte(*Q.Rolle)); if (!bDa) continue;
			const FVector2D D = M - Von; const float Vor = R.IsZero() ? (float)(M.Y + M.X * .2) : (float)(D | R), Quer = R.IsZero() ? 0 : (float)FMath::Abs(D ^ R); if (!R.IsZero() && Vor < 6) continue; if (const float X = Vor + Quer * 2.4f; X < Best) { Best = X; Z = &Q; }
		}
		if (!Z) return; Ziel = Z->W; ZielT = .35f; if (Z->Rolle) Z->Rolle->ScrollDescendantIntoView(Z->W, false, EDescendantScrollDestination::IntoView, 12); Zeig(A, Mitte(*Z->W));
	}
	virtual bool HandleKeyDownEvent(FSlateApplication& A, const FKeyEvent& E) override
	{
		if (!P.IsValid()) return false; if (P->NeueTaste >= 0) { if (E.GetKey() == EKeys::Gamepad_FaceButton_Right) P->NeueTaste = -1; else if (!E.IsRepeat()) P->TasteSetzen(E.GetKey()); return true; } if (!E.GetKey().IsGamepadKey()) { P->PadAn(false); return false; } if (!Darf(A)) return true; P->PadAn(true); if(P->bSkillTree)return false; if (P->Laeuft() || P->Training.Aktiv()) { if (!E.IsRepeat()) P->PadTaste(E.GetKey(), true); return true; }
		const FKey K = E.GetKey(); AKzSteuerung* C = P.Get();
		if (K == EKeys::Gamepad_DPad_Up) Spring(A, { 0, -1 }); else if (K == EKeys::Gamepad_DPad_Down) Spring(A, { 0, 1 }); else if (K == EKeys::Gamepad_DPad_Left) Spring(A, { -1, 0 }); else if (K == EKeys::Gamepad_DPad_Right) Spring(A, { 1, 0 });
		else if (E.IsRepeat()) return true; else if (K == EKeys::Gamepad_FaceButton_Bottom) Klick(A, ZielT > 0 && Ziel.IsValid() ? Mitte(*Ziel.Pin()) : A.GetCursorPos()); else if (K == EKeys::Gamepad_FaceButton_Right) { if (C->Schirm != EKzSchirm::Haupt || !C->Frage.IsEmpty()) C->Taste(); }
		else if (K == EKeys::Gamepad_Special_Right) { if (C->Schirm == EKzSchirm::Pause || C->bTafel) C->Taste(); } else if (K == EKeys::Gamepad_FaceButton_Top) { if (C->bTafel) C->Tafel(); }
		else if (C->bTafel && C->UI && (K == EKeys::Gamepad_LeftShoulder || K == EKeys::Gamepad_RightShoulder)) { static const int32 F[4] = { 0, 5, 2, 3 }; int32 I = 0; while (I < 3 && F[I] != C->UI->Reiter) ++I; C->UI->Reiter = F[(I + (K == EKeys::Gamepad_RightShoulder ? 1 : 3)) % 4]; C->Ton((int32)EKzTon::Klick); }
		return true;
	}
	virtual bool HandleKeyUpEvent(FSlateApplication& A, const FKeyEvent& E) override { if (!P.IsValid() || !E.GetKey().IsGamepadKey()) return false; P->PadTaste(E.GetKey(), false); return true; }
	virtual bool HandleAnalogInputEvent(FSlateApplication& A, const FAnalogInputEvent& E) override
	{
		if (!P.IsValid() || !E.GetKey().IsGamepadKey()) return false; if (!Darf(A)) return true; const FKey K = E.GetKey(); const float V = E.GetAnalogValue(); AKzSteuerung* C = P.Get(); if (FMath::Abs(V) > .4f) C->PadAn(true);
		if (K == EKeys::Gamepad_LeftX) C->PadL.X = V; else if (K == EKeys::Gamepad_LeftY) C->PadL.Y = V; else if (K == EKeys::Gamepad_RightX) C->PadR.X = V; else if (K == EKeys::Gamepad_RightY) C->PadR.Y = V; else if (K == EKeys::Gamepad_LeftTriggerAxis) C->PadLT = V; return true;
	}
	virtual bool HandleMouseMoveEvent(FSlateApplication& A, const FPointerEvent& E) override { if (P.IsValid() && E.GetCursorDelta().SizeSquared() > 16 && FPlatformTime::Seconds() - Selbst > .3) P->PadAn(false); return false; }
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& A, const FPointerEvent& E) override { if (P.IsValid() && FPlatformTime::Seconds() - Selbst > .3) P->PadAn(false); return false; }
	virtual const TCHAR* GetDebugName() const override { return TEXT("KzPad"); }
};
void AKzSteuerung::PadStart(bool b)
{
	if (!FSlateApplication::IsInitialized()) return; FSlateApplication& A = FSlateApplication::Get(); if (b) { TSharedRef<FKzPad> N = MakeShared<FKzPad>(); N->P = this; Pad = N; A.RegisterInputPreProcessor(N); } else if (Pad) { A.UnregisterInputPreProcessor(Pad); Pad.Reset(); }
}
void AKzSteuerung::PadAn(bool b) { if (bPad != b) { bPad = b; Kz::SpracheNeu(); } }
void AKzSteuerung::PadTaste(FKey K, bool b)
{
	if(K==EKeys::Gamepad_FaceButton_Bottom && (!b||Training.Aktiv())) bTrainPadA=b;
	if(K==EKeys::Gamepad_RightTrigger && (!b||Training.Aktiv())) bTrainPadRT=b;
	if(Training.Aktiv())
	{
		if(b&&(K==EKeys::Gamepad_FaceButton_Right||K==EKeys::Gamepad_Special_Right)){bTrainPadA=bTrainPadRT=false;Taste();}
		return;
	}
	if (K == EKeys::Gamepad_FaceButton_Bottom) PadHeb = b && bKran; if (K == EKeys::Gamepad_FaceButton_Left) bPadX = b; if (!b) { if (K == EKeys::Gamepad_RightTrigger) MausLos(); return; }
	if (K == EKeys::Gamepad_RightTrigger) Maus(); else if (K == EKeys::Gamepad_FaceButton_Bottom) Sprung(); else if (K == EKeys::Gamepad_FaceButton_Left) Bauen(); else if (K == EKeys::Gamepad_FaceButton_Top) Tafel(); else if (K == EKeys::Gamepad_Special_Right) Taste(); else if (K == EKeys::Gamepad_Special_Left) Ansicht();
	else if (K == EKeys::Gamepad_LeftShoulder) Rad(-1); else if (K == EKeys::Gamepad_RightShoulder) Rad(1); else if (K == EKeys::Gamepad_LeftThumbstick) bPadRennt = !bPadRennt; else if (K == EKeys::Gamepad_FaceButton_Right) { if (BauN >= 0) Rechts(); else BauTaste(); }
	else if (BauN>=0&&K==EKeys::Gamepad_DPad_Left) Tausche(); else if (S.Wahl.Num()) { const int32 J = K == EKeys::Gamepad_DPad_Left ? 0 : K == EKeys::Gamepad_DPad_Up ? 1 : K == EKeys::Gamepad_DPad_Right ? 2 : K == EKeys::Gamepad_DPad_Down ? 3 : -1; if (J >= 0) Karte(J); } else if (K == EKeys::Gamepad_DPad_Down) Weiter(); else if (K == EKeys::Gamepad_DPad_Left) Tausche(); else if (K == EKeys::Gamepad_DPad_Right) KaufPlan();
}
FString AKzSteuerung::PadText(const FString& T) const { return T; } // die Tastennamen setzt Kz::Sprich ein
