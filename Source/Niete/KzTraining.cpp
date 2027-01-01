#include "KzTraining.h"
#include "KzSprache.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Misc/AutomationTest.h"

bool FKzTraining::Start(bool bLaufband, int32 Level)
{
	if (bAktiv || Level < 0 || Level >= MaxLevel) return false;
	const int32 Unclaimed = Pending;
	*this = FKzTraining();
	Pending = Unclaimed;
	bAktiv = true; bLauf = bLaufband; Rang = Level;
	return true;
}
void FKzTraining::Cancel()
{
	bAktiv = false; bErgebnis = false;
}
void FKzTraining::SetProgress(int32 Level, int32 XP, int32 Goal)
{
	Rang = FMath::Clamp(Level, 0, MaxLevel);
	RangXP = FMath::Max(0, XP);
	ZielXP = FMath::Max(1, Goal);
	if (Running() && Rang >= MaxLevel) EndResult();
}
void FKzTraining::EndResult()
{
	bErgebnis = true; RestAnzeige = 2.8f;
}
float FKzTraining::Marke() const
{
	const float P = FMath::Fmod(MarkerPhase, 1.f);
	return P <= .5f ? 2 * P : 2 * (1 - P);
}
float FKzTraining::LiftPose() const
{
	if (!Running() || bLauf) return 0.f; if(QALift>=0)return FMath::Clamp(QALift,0.f,1.f);
	const float U = (Zeit - LiftTime) / .55f;
	if (U < 0 || U >= 1) return 0.f;
	return FMath::Sin(U * PI);
}
void FKzTraining::Award(int32 XP)
{
	if (XP <= 0 || Rang >= MaxLevel) return;
	Pending += XP; GesamtXP += XP;
}
void FKzTraining::Miss()
{
	++Fehl; Kette = 0; Letzt = -1; FeedbackT = .75f;
 // Restore this rank's starting width immediately. Preserve the target center
 // unless widening would otherwise clip it at either end of the meter.
 const float Rand=Fenster()+.04f;
 Mittelpunkt=FMath::Clamp(Mittelpunkt,Rand,1.f-Rand);
}
void FKzTraining::ZielWechseln()
{
	// A low-discrepancy sweep through the playable range avoids repeating
	// positions, without introducing any random change during a live attempt.
	const float Rand = Fenster() + .04f;
	const float U = FMath::Frac(.5f + Punkt * .61803398875f);
	Mittelpunkt = FMath::Lerp(Rand, 1.f - Rand, U);
	bNeueMitte = false;
}
void FKzTraining::Tick(float Dt, bool W, bool S, bool Lift, bool Escape, bool bAllowed)
{
	if (!bAktiv) return;
	if (!bAllowed || Escape) { Cancel(); return; }
	if (!FMath::IsFinite(Dt) || Dt < 0) return;
	if (bErgebnis) { RestAnzeige -= Dt; if (RestAnzeige <= 0) Cancel(); return; }
	// Keep input and simulation coherent even after a stalled game frame.
	Dt = FMath::Min(Dt, .12f);
	FeedbackT -= Dt;
	const bool DruckW = W && !bAltW, DruckLift = Lift && !bAltLift;
	bAltW = W; bAltLift = Lift;
	if (!bScharf) { bScharf = !W && !S && !Lift; return; }
	Zeit += Dt;
	if (bLauf)
	{
		// Give the player time to settle on the station; W can start immediately.
		if (Anlauf > 0.f)
		{
			Anlauf = DruckW ? 0.f : FMath::Max(0.f, Anlauf - Dt);
			Zeit = 0.f;
			if (Anlauf > 0.f) return;
		}
		BSpeed = FMath::Min(5.2f, 1.4f + .085f * Zeit);
		Position -= BSpeed / 3.f * Dt;
		if (DruckW && Zeit - LetzterSchritt >= .075f)
		{
			LetzterSchritt = Zeit;
			Position = FMath::Min(.95f, Position + .23f);
			++Punkt;
		}
		if (Position <= 0.f)
		{
			Position = 0.f; Letzt = -1; FeedbackT = .75f; EndResult(); return;
		}
		// Belt travel earns XP only while actively running, not merely standing on the belt.
		if (Zeit - LetzterSchritt <= .7f)
		{
			const float D = BSpeed * Dt;
			Distanz += D; XPFrac += D * 2.f;
			const int32 XP = FMath::FloorToInt32(XPFrac);
			if (XP > 0) { XPFrac -= XP; Award(XP); }
		}
	}
	else
	{
		const int32 PreviousSweep = FMath::FloorToInt32(MarkerPhase * 2.f);
		MarkerPhase += Dt / Takt();
		const int32 Sweep = FMath::FloorToInt32(MarkerPhase * 2.f);
		if (Sweep != PreviousSweep) { if (LetzterSchwung != PreviousSweep) Miss(); if (bNeueMitte) ZielWechseln(); }
		if (DruckLift)
		{
			if (LetzterSchwung == Sweep) return; // once per sweep
			LetzterSchwung = Sweep; LiftTime = Zeit;
			const float Error = FMath::Abs(Marke() - ZielMitte());
			if (Error <= Fenster())
			{
				const bool bPerfect = Error <= Fenster() * .28f; ++Punkt; ++Kette; bNeueMitte = true;
				Letzt = bPerfect ? 2 : 1; FeedbackT = .85f;
				Award((bPerfect ? 12 : 8) + FMath::Min(10, (Kette - 1) * 2));
			}
			else Miss();
		}
	}
}

namespace
{
FString Tr(const TCHAR* De, const TCHAR* En) { return Kz::bEnglisch ? FString(En) : FString(De); }
FLinearColor HxT(const TCHAR* H, float A = 1) { FLinearColor C(FColor::FromHex(H)); C.A = A; return C; }
const FLinearColor GoldT = HxT(TEXT("F1C77B")), GreenT = HxT(TEXT("A2C99A")), InkT = HxT(TEXT("F6F0DF")), MutedT = HxT(TEXT("BFC4BD")), RedT = HxT(TEXT("EE916E")), TrackT = HxT(TEXT("11161A")), LineT = HxT(TEXT("49514F"));
const FSlateBrush* PanelBrush() { static const FSlateRoundedBoxBrush B(HxT(TEXT("20252A"), .91f), 7.f, HxT(TEXT("6E7776"), .44f), 1.f); return &B; }
FSlateFontInfo FontT(int32 N, bool bBold = false)
{
    static const TSharedRef<FStandaloneCompositeFont> F = [] {
        TSharedRef<FStandaloneCompositeFont> C = MakeShared<FStandaloneCompositeFont>();
        const FString O = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Schrift/BarlowSemiCondensed-"));
        C->DefaultTypeface.AppendFont(TEXT("Regular"), O + TEXT("Medium.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad)
            .AppendFont(TEXT("Bold"), O + TEXT("SemiBold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
        return C;
    }();
    return FSlateFontInfo(F, FMath::RoundToInt(N * 1.08f), FName(bBold ? TEXT("Bold") : TEXT("Regular")));
}
TSharedRef<STextBlock> Label(FKzTraining* T, TFunction<FString(const FKzTraining&)> F, int32 Size, FLinearColor C, bool bBold = false)
{
	return SNew(STextBlock).Text_Lambda([T, F] { return FText::FromString(F(*T)); }).Font(FontT(Size, bBold)).ColorAndOpacity(FSlateColor(C)).Justification(ETextJustify::Center).AutoWrapText(false).WrapTextAt(420.f);
}
class SKzTrainingMeter : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SKzTrainingMeter) : _TrainingState(nullptr) {}
		SLATE_ARGUMENT(FKzTraining*, TrainingState)
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { T = A._TrainingState; SetCanTick(false); ForceVolatile(true); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(440, 73); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const override
	{
		if (!T) return L;
		const float W = FMath::Max(1.f, (float)G.GetLocalSize().X), H = FMath::Max(1.f, (float)G.GetLocalSize().Y);
		const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
		auto Box = [&](int32 DL, float X, float Y, float A, float B, FLinearColor C) { if (A <= 0 || B <= 0) return; FSlateDrawElement::MakeBox(Out, L + DL, G.ToPaintGeometry(FVector2D(A, B), FSlateLayoutTransform(FVector2D(X, Y))), White, ESlateDrawEffect::None, C); };
		Box(0, 0, 20, W, H - 37, LineT); Box(1, 2, 22, W - 4, H - 41, TrackT);
		if (T->Laufband())
		{
			// Rear is red, front is green. Moving dashes convey the accelerating belt.
			Box(2, 2, 22, W * .23f - 2, H - 41, HxT(TEXT("654241")));
			Box(2, W * .65f, 22, W * .35f - 2, H - 41, HxT(TEXT("42664C")));
			const float Phase = FMath::Fmod(T->Distance() * 40.f, 25.f);
			for (int32 I = 0; I <= 20; ++I)
			{
				float X = FMath::Fmod(I * 25.f + 25.f - Phase, W - 8);
				Box(3, X + 4, H * .48f, 10, 3, LineT);
			}
			const float X = FMath::Clamp(T->BeltPosition() * W - 5, 0.f, W - 10);
			Box(4, X, 17, 10, H - 31, T->BeltPosition() < .23f ? RedT : GreenT);
			Box(0, 0, 0, W, 6, TrackT); Box(1, 0, 0, W * FMath::Clamp(T->BeltSpeed()/5.2f, 0.f, 1.f), 6, GoldT);
		}
		else
		{
			const float Left = W * (T->ZielMitte() - T->Fenster()), Right = W * (T->ZielMitte() + T->Fenster());
			Box(2, Left, 22, Right - Left, H - 41, HxT(TEXT("A37538")));
			Box(3, W * (T->ZielMitte() - T->Fenster() * .28f), 22, W * T->Fenster() * .56f, H - 41, GoldT);
			const float X = FMath::Clamp(T->Marke() * W - 4, 0.f, W - 8); Box(4, X, 17, 8, H - 31, T->Feedback() > 0 ? GreenT : InkT);
			Box(0, 0, 0, W, 6, TrackT); Box(1, 0, 0, W * FMath::Clamp(float(T->Serie()) / 6.f, 0.f, 1.f), 6, GoldT);
		}
		Box(0, 0, H - 9, W, 9, TrackT); Box(1, 0, H - 9, W * T->Anteil(), 9, GreenT);
		return L + 5;
	}
private: FKzTraining* T = nullptr;
};
}

FString FKzTraining::ComboText() const
{
 return FString::Printf(TEXT("%s  x%d"),*Tr(TEXT("KOMBO"),TEXT("COMBO")),Serie());
}
TSharedRef<SWidget> FKzTraining::Overlay()
{
	FKzTraining* T = this;
	return SNew(SBox).WidthOverride(482).Visibility_Lambda([T] { return T->Aktiv() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
	[SNew(SBorder).BorderImage(PanelBrush()).Padding(FMargin(20, 14))
		[SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Label(T, [](const FKzTraining& A) { return A.Laufband() ? Tr(TEXT("LAUFBAND  /  AUSDAUER"), TEXT("TREADMILL  /  STAMINA")) : Tr(TEXT("HANTELBANK  /  KRAFT"), TEXT("WEIGHT BENCH  /  STRENGTH")); }, 13, GoldT, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 7, 0, 2)[Label(T, [](const FKzTraining& A) { if (A.Ergebnis()) return A.Erfolg() ? Tr(TEXT("MAXIMALSTUFE ERREICHT"), TEXT("MAXIMUM RANK REACHED")) : Tr(TEXT("VOM BAND GEFALLEN"), TEXT("FELL OFF THE BELT")); return A.Laufband() ? FString::Printf(TEXT("%.1f km/h"), A.BeltSpeed()*3.6f) : Tr(TEXT("Triff den goldenen Bereich"), TEXT("Hit the golden zone")); }, 25, InkT, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[Label(T, [](const FKzTraining& A) { return FString::Printf(TEXT("%s %d / %d     %d / %d XP      +%d XP"), *Tr(TEXT("Rang"), TEXT("Rank")), A.Stufe(), FKzTraining::MaxLevel, A.LevelXP(), A.GoalXP(), A.SessionXP()); }, 14, MutedT)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 9, 0, 2)[SNew(SKzTrainingMeter).TrainingState(T)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[Label(T, [](const FKzTraining& A) { return A.Laufband() ? FString::Printf(TEXT("%s  %.1f m      %s  %d"), *Tr(TEXT("Distanz"), TEXT("Distance")), A.Distance(), *Tr(TEXT("Schritte"), TEXT("Steps")), A.Treffer()) : FString::Printf(TEXT("%s %d                     %s %d"), *Tr(TEXT("Wdh."), TEXT("Reps")), A.Treffer(), *Tr(TEXT("Fehler"), TEXT("Misses")), A.Fehler()); }, 15, InkT, true)]
        + SVerticalBox::Slot().AutoHeight().Padding(0, 2)[SNew(STextBlock).Visibility_Lambda([T]{return T->Laufband()?EVisibility::Collapsed:EVisibility::HitTestInvisible;}).Text_Lambda([T]{return FText::FromString(T->ComboText());}).Font(FontT(20,true)).ColorAndOpacity_Lambda([T]{return FSlateColor(T->Serie()>0?GoldT:MutedT);}).Justification(ETextJustify::Center)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 7)[SNew(STextBlock).Text_Lambda([T] { FString S; if (T->Ergebnis()) S = Tr(TEXT("Gesammelte XP bleiben erhalten."), TEXT("All earned XP are saved.")); else if (T->Laufband() && T->Countdown() > 0.f) S = FString::Printf(TEXT("%s %d"), *Tr(T->Controller()?TEXT("Bereit? A antippen oder Start in"):TEXT("Bereit? W antippen oder Start in"), T->Controller()?TEXT("Ready? Tap A or start in"):TEXT("Ready? Tap W or start in")), FMath::CeilToInt(T->Countdown())); else if (T->Laufband()) S = T->BeltPosition() < .23f ? Tr(TEXT("SCHNELLER! Du fällst zurück."), TEXT("FASTER! You are falling behind.")) : Tr(T->Controller()?TEXT("[ A ] wiederholt antippen"):TEXT("[ W ] wiederholt antippen"), T->Controller()?TEXT("Tap [ A ] repeatedly"):TEXT("Tap [ W ] repeatedly")); else if (T->Feedback() > 0) S = Tr(T->Feedback() == 2 ? TEXT("PERFEKT!") : TEXT("GUT!"), T->Feedback() == 2 ? TEXT("PERFECT!") : TEXT("GOOD!")); else if (T->Feedback() < 0) S = Tr(TEXT("Verfehlt - Combo zurückgesetzt"), TEXT("Missed - combo reset")); else S = Tr(T->Controller()?TEXT("[ RT / A ] Heben"):TEXT("[ LINKE MAUSTASTE / LEERTASTE ] Heben"), T->Controller()?TEXT("[ RT / A ] Lift"):TEXT("[ LEFT MOUSE / SPACE ] Lift")); return FText::FromString(S); }).Font(FontT(17, true)).ColorAndOpacity_Lambda([T] { return FSlateColor(T->Ergebnis() ? (T->Erfolg() ? GreenT : RedT) : T->Laufband() ? (T->BeltPosition() < .23f ? RedT : GoldT) : T->Feedback() > 0 ? GreenT : T->Feedback() < 0 ? RedT : GoldT); }).Justification(ETextJustify::Center)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[Label(T, [](const FKzTraining& A) { return A.Laufband() ? Tr(TEXT("Das Band wird stetig schneller. Halte dich vorne."), TEXT("The belt steadily accelerates. Keep near the front.")) : Tr(TEXT("Jede Kombo verkleinert das Ziel. Bei Fehlern wird es wieder breit."), TEXT("Each streak shrinks the target. Missing restores its width.")); }, 13, MutedT)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[Label(T, [](const FKzTraining& A) { return A.Controller()?Tr(TEXT("B / START   Training beenden"),TEXT("B / START   Leave training")):Tr(TEXT("E / ESC   Training beenden"), TEXT("E / ESC   Leave training")); }, 12, MutedT)]]];
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzTrainingTest, "Niete.Training", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FKzTrainingTest::RunTest(const FString&)
{
	FKzTraining Lauf; TestTrue(TEXT("Laufband Start"), Lauf.Start(true, 0)); Lauf.Tick(.01f, false, false, false, false);
	for (int32 I = 0; I < 600; ++I) Lauf.Tick(1.f/60, I%12 == 0, false, false, false);
	TestTrue(TEXT("Laufband weiterhin aktiv"), Lauf.Running()); TestTrue(TEXT("Distanz gesammelt"), Lauf.Distance() > 10.f); TestTrue(TEXT("Distanz XP"), Lauf.TakeXP() > 0);
	for (int32 I = 0; I < 240 && Lauf.Running(); ++I) Lauf.Tick(1.f/60, false, false, false, false);
	TestTrue(TEXT("Ohne Schritte vom Band fallen"), Lauf.Ergebnis()); TestTrue(TEXT("Vor Sturz verdiente XP bleiben"), Lauf.SessionXP() > 0);
	FKzTraining Hantel; TestTrue(TEXT("Hantelbank Start"), Hantel.Start(false, 0)); Hantel.Tick(.01f, false, false, false, false);
	const float StartFenster=Hantel.Fenster(), StartTakt=Hantel.Takt(); int32 Halbe = -1; float Zeit = 0; float VorMitte=Hantel.ZielMitte(); bool bAnderesZiel=false;
	for (int32 I = 0; I < 660; ++I)
	{
		const float D = 1.f/60, Neu = Zeit + D, P = FMath::Fmod(Neu / Hantel.Takt(), 1.f), M = P <= .5f ? 2*P : 2*(1-P); const int32 K = FMath::FloorToInt32(Neu / (Hantel.Takt()*.5f));
		const bool bHit = K != Halbe && FMath::Abs(M - Hantel.ZielMitte()) < .02f;
		if (bHit) Halbe = K;
		Hantel.Tick(D, false, false, bHit, false); Zeit = Neu; if(!FMath::IsNearlyEqual(VorMitte,Hantel.ZielMitte())) bAnderesZiel=true; VorMitte=Hantel.ZielMitte();
	}
	TestTrue(TEXT("Treffer erzeugen Combo"), Hantel.Serie() >= 7); TestTrue(TEXT("Ziel bewegt sich nach Treffer"), bAnderesZiel); TestTrue(TEXT("Mit einer Trefferkette schrumpft Ziel"),Hantel.Fenster()<StartFenster); Hantel.SetProgress(12,0,500); TestEqual(TEXT("Cursor bleibt gleich schnell"),Hantel.Takt(),StartTakt); TestTrue(TEXT("Hoeherer Rang verkleinert Ziel"),Hantel.Fenster()<StartFenster-.025f); TestTrue(TEXT("XP vor Trainingsende"), Hantel.TakeXP() > 40); TestEqual(TEXT("XP nicht doppelt"), Hantel.TakeXP(), 0);
	for (int32 I = 0; I < 200; ++I) Hantel.Tick(1.f/60,false,false,false,false);
	TestEqual(TEXT("Auslassen setzt Combo zurueck"), Hantel.Serie(), 0); TestTrue(TEXT("Hantel kein Zeitlimit"), Hantel.Running());
	Hantel.SetProgress(25, 0, 100); TestTrue(TEXT("Maximalstufe beendet Training"), Hantel.Ergebnis());
	FKzTraining Ab; Ab.Start(false, 0); Ab.Tick(.1f,false,false,false,true); TestFalse(TEXT("Escape bricht ab"), Ab.Aktiv()); TestFalse(TEXT("Maximalstufe"), Ab.Start(false, FKzTraining::MaxLevel));
	return true;
}
#endif