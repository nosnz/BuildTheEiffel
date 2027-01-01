#include "KzUI.h"
#include "KzSkillTreeUI.h"
#include "KzSkillTree.h"
#include "KzTraining.h"
#include "KzOnline.h"
#include "HAL/PlatformApplicationMisc.h"
#include "KzSprache.h"
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzTurm.h"
#include "KzNetz.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "KzKlang.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "Rendering/SlateResourceHandle.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Text/STextBlock.h"
#include <initializer_list>

static FLinearColor Hx(const TCHAR* H, float A = 1) { FLinearColor C(FColor::FromHex(H)); C.A = A; return C; }
// Pariser Strassenschild: tiefes Emailblau, gruener Rand, weisse Schrift
static const FLinearColor Email = Hx(TEXT("14243D"), .93f), EmailH = Hx(TEXT("1E3454"), .96f), EmailHell = Hx(TEXT("2B4A74")), EmailT = Hx(TEXT("0E1A2E")), Kante = Hx(TEXT("3F7A5E")), Mohn = Hx(TEXT("B23A22")), MohnH = Hx(TEXT("C94A2E")), MohnT = Hx(TEXT("8A2A17")), Moos = Hx(TEXT("3E8A63")), Messing = Hx(TEXT("C9993A"));
static const FLinearColor Hell = Hx(TEXT("FBF7EC")), Tinte = Hx(TEXT("EDE9DD")), Leise = Hx(TEXT("9FB0C4")), Rost = Hx(TEXT("F08A5A")), Gruen = Hx(TEXT("7CCB9C")), Gold = Hx(TEXT("EBC063"));
// Gameplay HUD: compact warm charcoal and brass; menus keep Parisian enamel.
static const FLinearColor HudIvory = Hx(TEXT("F6F0DF")), HudMuted = Hx(TEXT("BFC4BD")), HudBrass = Hx(TEXT("F1C77B")), HudGreen = Hx(TEXT("A2C99A")), HudRust = Hx(TEXT("EE916E"));
static FSlateFontInfo Schrift(const TCHAR* Art, float G) { static const TSharedRef<FStandaloneCompositeFont> F = [] { TSharedRef<FStandaloneCompositeFont> C = MakeShared<FStandaloneCompositeFont>(); const FString O = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Schrift/BarlowSemiCondensed-")); C->DefaultTypeface.AppendFont(TEXT("Regular"), O + TEXT("Medium.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad).AppendFont(TEXT("Bold"), O + TEXT("SemiBold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad).AppendFont(TEXT("Black"), O + TEXT("ExtraBold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad); return C; }(); return FSlateFontInfo(F, FMath::RoundToInt(G * 1.08f), FName(Art)); }
struct FKzStil
{
	FSlateRoundedBoxBrush Blatt{ Email, 4.f, Kante, 2.f }, Karte{ EmailH, 3.f, EmailHell, 1.f }, Leer{ FLinearColor(0, 0, 0, 0), 1.f }, Dunkel{ Hx(TEXT("0D1420"), .66f), 3.f }, Schleier{ Hx(TEXT("0D1420"), .50f), 0.f }, Marke{ Mohn, 3.f }, Rinne{ EmailT, 1.f }, Fuell{ MohnH, 1.f }, FuellG{ Moos, 1.f }, FuellGo{ Messing, 1.f }, Punkt{ MohnH, 11.f }, Fadenkreuz{ FLinearColor::White, 3.5f, FLinearColor(0, 0, 0, .6f), 1.f };
	FSlateRoundedBoxBrush Hud{ Hx(TEXT("20252A"), .91f), 7.f, Hx(TEXT("6E7776"), .44f), 1.f },
        HudHint{ Hx(TEXT("20252A"), .85f), 6.f }, HudLine{ Hx(TEXT("A2ADA8"), .31f), 1.f },
        HudTrack{ Hx(TEXT("0D1014"), .85f), 3.f }, HudMeter{ HudBrass, 3.f }, HudVolume{ HudGreen, 3.f };
    FButtonStyle Zeile, Voll, Ruhig, Reiter, ReiterAn, Durch, Karten, Griff, HudKarte, MenuPrimaer, MenuSekundaer, MenuLeise; FProgressBarStyle Balken, BalkenG, BalkenGo, HudBalken, HudBalkenG; FSliderStyle Schieber; FScrollBarStyle Leiste;
	static FButtonStyle B(FLinearColor N, FLinearColor H, FLinearColor D, FLinearColor A, float R, FLinearColor Rand, float W) { FButtonStyle S; S.SetNormal(FSlateRoundedBoxBrush(N, R, Rand, W)); S.SetHovered(FSlateRoundedBoxBrush(H, R, Rand, W)); S.SetPressed(FSlateRoundedBoxBrush(D, R, Rand, W)); S.SetDisabled(FSlateRoundedBoxBrush(A, R, Rand * FLinearColor(1, 1, 1, .6f), W)); S.SetNormalPadding(FMargin(0)); S.SetPressedPadding(FMargin(0, 2, 0, -2)); return S; }
	static FProgressBarStyle Pb(const FSlateBrush& A, const FSlateBrush& F) { FProgressBarStyle S; S.SetBackgroundImage(A); S.SetFillImage(F); S.SetMarqueeImage(F); return S; }
	FKzStil()
	{
		const FLinearColor Nix(0, 0, 0, 0); Zeile = B(EmailH, EmailHell, EmailT, Email, 3, EmailHell, 1); Voll = B(Mohn, MohnH, MohnT, Hx(TEXT("4A5160")), 3, Nix, 0); Ruhig = B(EmailH, EmailHell, EmailT, Email, 3, EmailHell, 1); Reiter = B(Nix, EmailHell, EmailT, Nix, 3, Nix, 0); ReiterAn = B(Moos, Moos, Moos, Moos, 3, Nix, 0); Durch = B(Nix, Nix, Nix, Nix, 3, Nix, 0); Karten = B(Email, EmailHell, EmailT, Email, 4, Messing, 2); Griff = B(Email, EmailHell, EmailT, Email, 3, EmailHell, 1);
		MenuPrimaer = B(Hx(TEXT("EAC27A")), Hx(TEXT("F6D598")), Hx(TEXT("C99D54")), Hx(TEXT("9A855C")), 6, Nix, 0);
        MenuSekundaer = B(Hx(TEXT("282D31"), .93f), Hx(TEXT("393E3D")), Hx(TEXT("191D21")), Hx(TEXT("2D3132")), 6, Hx(TEXT("8E9792"), .35f), 1);
        MenuSekundaer.SetHovered(FSlateRoundedBoxBrush(Hx(TEXT("3B3D39")), 6.f, HudBrass, 1.f));
        MenuLeise = B(Nix, Hx(TEXT("393E3D"), .67f), Hx(TEXT("191D21"), .8f), Nix, 6, Nix, 0);
        HudKarte = B(Hx(TEXT("282D31"), .95f), Hx(TEXT("393E3D")), Hx(TEXT("191D21")), Hx(TEXT("2D3132")), 6, Hx(TEXT("C7A363"), .70f), 1); HudBalken = Pb(HudTrack, HudMeter); HudBalkenG = Pb(HudTrack, HudVolume); Balken = Pb(Rinne, Fuell); BalkenG = Pb(Rinne, FuellG); BalkenGo = Pb(Rinne, FuellGo); FSlateRoundedBoxBrush Kn(Messing, 11.f); Kn.ImageSize = FVector2D(22, 22); FSlateRoundedBoxBrush Ba(EmailT, 2.f); Ba.ImageSize = FVector2D(8, 8); Schieber.SetNormalBarImage(Ba); Schieber.SetHoveredBarImage(Ba); Schieber.SetDisabledBarImage(Ba); Schieber.SetNormalThumbImage(Kn); Schieber.SetHoveredThumbImage(Kn); Schieber.SetDisabledThumbImage(Kn); Schieber.SetBarThickness(8);
		FSlateRoundedBoxBrush Da(EmailHell, 2.f), Hi(Nix, 4.f); Leiste.SetNormalThumbImage(Da); Leiste.SetHoveredThumbImage(Da); Leiste.SetDraggedThumbImage(Da); Leiste.SetVerticalBackgroundImage(Hi); Leiste.SetVerticalTopSlotImage(Hi); Leiste.SetVerticalBottomSlotImage(Hi); Leiste.SetThickness(7);
	}
};
static FKzStil& St() { static FKzStil S; return S; }
static TAttribute<FText> Dyn(TFunction<FString()> F) // uebersetzt und merkt sich den letzten Stand
{
	struct FMerk { FString A; FText T; int32 N = -1; }; const TSharedRef<FMerk> M = MakeShared<FMerk>(); return TAttribute<FText>::CreateLambda([F, M] { const FString S = F(); if (M->N != Kz::SpracheNr || !S.Equals(M->A, ESearchCase::CaseSensitive)) { M->A = S; M->N = Kz::SpracheNr; M->T = FText::FromString(Kz::Sprich(S)); } return M->T; });
}
static TAttribute<FText> Fix(const FString& T) { return Dyn([T] { return T; }); }
static TSharedRef<STextBlock> Txt(TAttribute<FText> T, float G, const TCHAR* Art = TEXT("Regular"), TAttribute<FSlateColor> F = FSlateColor(Tinte), bool bUmbruch = false) { return SNew(STextBlock).Text(T).Font(Schrift(Art, G)).ColorAndOpacity(F).AutoWrapText(bUmbruch); }
static TSharedRef<STextBlock> Txt(const FString& T, float G, const TCHAR* Art = TEXT("Regular"), FLinearColor F = Tinte, bool bUmbruch = false) { return Txt(Fix(T), G, Art, FSlateColor(F), bUmbruch); }
static TSharedRef<STextBlock> Txt(const TCHAR* T, float G, const TCHAR* Art = TEXT("Regular"), FLinearColor F = Tinte, bool bUmbruch = false) { return Txt(FString(T), G, Art, F, bUmbruch); }

// Keep the complete value and its unit. Only the text shrinks when the available
// logical width really is smaller; normal values retain their original type size.
static TSharedRef<SWidget> HudFit(TSharedRef<SWidget> W, EHorizontalAlignment H=HAlign_Left)
{
    return SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly).HAlign(H).VAlign(VAlign_Center)[W];
}
// Inventory cells have a strict maximum width. Measure again against the actual
// allotted geometry, rather than trusting a nested SScaleBox's cached desired size.
class SKzExactText final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SKzExactText) : _PointSize(16.f), _Weight(TEXT("Bold")), _Center(false) {} SLATE_ATTRIBUTE(FText, Value) SLATE_ATTRIBUTE(FSlateColor, Tint) SLATE_ARGUMENT(float, PointSize) SLATE_ARGUMENT(const TCHAR*, Weight) SLATE_ARGUMENT(bool, Center) SLATE_END_ARGS()
    void Construct(const FArguments& A) { Value=A._Value; Tint=A._Tint; PointSize=A._PointSize; Weight=A._Weight; bCenter=A._Center; SetCanTick(false); ForceVolatile(true); SetVisibility(EVisibility::HitTestInvisible); }
    virtual FVector2D ComputeDesiredSize(float) const override
    {
        const auto M=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        return FVector2D(0,M->GetMaxCharacterHeight(Schrift(Weight,PointSize)));
    }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool) const override
    {
        const auto M=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const FSlateFontInfo F=Schrift(Weight,PointSize); const FString T=Value.Get().ToString();
        const FVector2D Sz(M->Measure(T,F)); const FVector2D Local=G.GetLocalSize();
        if(T.IsEmpty()||Local.X<=2||Local.Y<=0)return Layer;
        const float Scale=FMath::Min(1.f, static_cast<float>((Local.X-2)/FMath::Max(1.,Sz.X)));
        const FVector2D O(bCenter?FMath::Max(0.,(Local.X-Sz.X*Scale)*.5):0.,FMath::Max(0.,(Local.Y-Sz.Y*Scale)*.5));
        FSlateDrawElement::MakeText(Out,Layer,G.ToPaintGeometry(Sz,FSlateLayoutTransform(Scale,O)),T,F,ESlateDrawEffect::None,Tint.Get().GetColor(Style)*Style.GetColorAndOpacityTint());
        return Layer+1;
    }
private:
    TAttribute<FText> Value;
    TAttribute<FSlateColor> Tint;
    float PointSize=16.f; const TCHAR* Weight=TEXT("Bold"); bool bCenter=false;
};
static TAttribute<FText> HudLabel(const TCHAR* Deutsch, const TCHAR* English)
{
    return TAttribute<FText>::CreateLambda([Deutsch, English] { return FText::FromString(Kz::bEnglisch ? English : Deutsch); });
}
static TAttribute<FText> HudLive(TFunction<FString()> F)
{
    return TAttribute<FText>::CreateLambda([F] { return FText::FromString(F()); });
}
static float HudAnteil(const FKzZahl& Menge, const FKzZahl& Kapazitaet)
{
    return Menge.M > 0 && Kapazitaet.M > 0 ? (float)FMath::Clamp(FMath::Pow(10.0, Menge.Log() - Kapazitaet.Log()), 0.0, 1.0) : 0.f;
}
static FString HudKg(const FKzZahl& Menge) { return Menge.M > 0 ? Kz::Sprich(Kz::WareText(5, Menge)) : FString(TEXT("0 kg")); }
// An unobtrusive editorial scrim leaves the construction site on the right fully
// visible while giving the wordmark and navigation a calm, readable left side.
class SKzMenuShade final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SKzMenuShade) {} SLATE_END_ARGS()
    void Construct(const FArguments&) { SetCanTick(false); SetVisibility(EVisibility::HitTestInvisible); }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1,1); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const FVector2D S(G.GetLocalSize());
        const float X[] = {0.f, .20f, .34f, .48f, .63f, .79f, 1.f};
        const float A[] = {.96f, .92f, .83f, .61f, .29f, .04f, 0.f};
        TArray<FSlateVertex> V; V.Reserve(14); TArray<SlateIndex> Indices;
        for (int32 I=0; I<7; ++I)
        {
            const FLinearColor C = Hx(TEXT("151C20"), A[I]);
            V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(), FVector2f(S.X * X[I], 0), FVector2f(.5f,.5f), C.ToFColor(true)));
            V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(), FVector2f(S.X * X[I], S.Y), FVector2f(.5f,.5f), C.ToFColor(true)));
            if (I > 0) { const SlateIndex K = (I-1)*2; Indices.Add(K); Indices.Add(K+2); Indices.Add(K+3); Indices.Add(K); Indices.Add(K+3); Indices.Add(K+1); }
        }
        const auto Brush=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")));
        FSlateDrawElement::MakeCustomVerts(Out, Layer, Brush, V, Indices, nullptr, 0, 0);
        return Layer;
    }
};
// An original miniature Eiffel Tower doubles as the final l in the wordmark.
// Native Slate polygons keep the mark crisp at every screen resolution.
// The strong, right-extending pedestal reads as the horizontal foot of an L.
class SKzEiffelLetter final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SKzEiffelLetter) {} SLATE_END_ARGS()
    void Construct(const FArguments&) { SetCanTick(false); SetVisibility(EVisibility::HitTestInvisible); }
    virtual FVector2D ComputeDesiredSize(float) const override
    {
        const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const float Height = Measure->GetMaxCharacterHeight(Schrift(TEXT("Black"), 104));
        return FVector2D(59.f, Height);
    }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const FSlateFontInfo Font = Schrift(TEXT("Black"), 104);
        const float Height = FMath::Max(1.f, (float)Measure->GetMaxCharacterHeight(Font));
        const float Baseline = Height - FMath::Abs((float)Measure->GetBaseline(Font));
        const float TowerH = Height * .675f;
        const float TowerTop = Baseline - TowerH;
        const FVector2D Size(G.GetLocalSize());
        const float TowerW = FMath::Min(59.f, (float)Size.X);
        const auto Brush = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")));
        auto Pass = [&](const FVector2D& Offset, const FLinearColor& Color, int32 Z)
        {
            auto Shape = [&](std::initializer_list<FVector2D> Poly)
            {
                TArray<FSlateVertex> V; V.Reserve((int32)Poly.size()); TArray<SlateIndex> Indices;
                for (const FVector2D& Q : Poly)
                {
                    const FVector2D P = Offset + FVector2D(Q.X * TowerW / 100.f, TowerTop + Q.Y * TowerH / 96.f);
                    V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(), FVector2f(P), FVector2f(.5f,.5f), Color.ToFColor(true)));
                }
                for (int32 J = 1; J + 1 < V.Num(); ++J) { Indices.Add(0); Indices.Add((SlateIndex)J); Indices.Add((SlateIndex)(J + 1)); }
                FSlateDrawElement::MakeCustomVerts(Out, Z, Brush, V, Indices, nullptr, 0, 0);
            };
            // Upper mast, tapering shaft and two flaring iron piers.
            Shape({{47,2},{53,2},{53,14},{47,14}});
            Shape({{45,14},{55,14},{60,55},{40,55}});
            Shape({{40,51},{50,51},{47,67},{31,67}});
            Shape({{31,67},{47,67},{34,89},{12,89}});
            Shape({{50,51},{60,51},{69,67},{53,67}});
            Shape({{53,67},{69,67},{88,89},{66,89}});
            // Characteristic observation platforms above the open arch.
            Shape({{40,36},{60,36},{60,40},{40,40}});
            Shape({{32,52},{68,52},{68,57},{32,57}});
            Shape({{27,65},{73,65},{73,69},{27,69}});
            // Deliberate horizontal foot: the tower takes the place of the l.
            Shape({{10,89},{98,89},{98,96},{10,96}});
        };
        Pass(FVector2D(3,4), FLinearColor(.05f,.02f,.01f,.65f), Layer);
        Pass(FVector2D::ZeroVector, Hell, Layer + 1);
        return Layer + 1;
    }
};
/** Schwebende Zahlen und Schilder der Vergleichsobjekte */
class SKzSchweber : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SKzSchweber) {} SLATE_END_ARGS() TWeakObjectPtr<AKzSteuerung> P; void Construct(const FArguments&) { SetCanTick(false); ForceVolatile(true); } virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(10, 10); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const override
	{
		KZMESS(13, "Schilder"); AKzSteuerung* C = P.Get(); if (!C || !C->Welt) return L; const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService(); const float Sk = FMath::Max(.01f, G.Scale); int32 Vx, Vy; C->GetViewportSize(Vx, Vy);
		auto Schreib = [&](const FString& T0, FVector2D O, const FSlateFontInfo& F, FLinearColor Fa, float Schatten) { const FString T = Kz::Sprich(T0); const FVector2D S(M->Measure(T, F)); O -= S / 2; FSlateDrawElement::MakeText(Out, L + 1, G.ToPaintGeometry(S, FSlateLayoutTransform(O + FVector2D(1.5, 2))), T, F, ESlateDrawEffect::None, FLinearColor(.02f, .015f, .01f, Schatten * Fa.A)); FSlateDrawElement::MakeText(Out, L + 2, G.ToPaintGeometry(S, FSlateLayoutTransform(O)), T, F, ESlateDrawEffect::None, Fa); };
		if (C->Schirm == EKzSchirm::Spiel) { const FSlateFontInfo F = Schrift(TEXT("Bold"), 13); for (const FKzSchild& S : C->Welt->Schilder) { FVector2D O; if (S.Staerke > .3f && C->ProjectWorldLocationToScreen(S.Ort, O) && O.X > 0 && O.Y > 0 && O.X < Vx && O.Y < Vy) Schreib(S.Text, O / Sk, F, FLinearColor(1, 1, 1, S.Staerke), .75f); } }
		if (C->Laeuft())
		{
			auto Marke = [&](const FVector& Wo, const FString& T, bool bZiel) { FVector2D Q; if (!C->ProjectWorldLocationToScreen(Wo, Q)) return; const float D = FVector::Dist(Wo, C->Welt->Augen) / 100; if (D > 400) return; const FLinearColor Fa = bZiel ? FLinearColor(1, .74f, .12f) : FLinearColor(1, 1, 1, .85f); if (bZiel) Schreib(TEXT("\u25BC"), Q / Sk + FVector2D(0, 22 + 5 * FMath::Sin(FPlatformTime::Seconds() * 5)), Schrift(TEXT("Bold"), 18), Fa, .7f); Schreib(D > 12 ? FString::Printf(TEXT("%s  %d m"), *T, FMath::RoundToInt(D)) : T, Q / Sk, Schrift(TEXT("Bold"), bZiel ? 15 : 13), Fa, .8f); };
			if (FVector Mo; C->S.Tut == 1) { FString Mt; if (C->TutWeg(Mo, Mt)) Marke(Mo * 100, Mt, true); } // Wegpunkte nur im Tutorial
			for (const FKzFigur& F : C->Welt->Figuren) if (!F.bIch) { FVector2D Q; const FVector Wo = F.Ist * 100 + FVector(0, 0, 155); if (FVector::Dist(Wo, C->Welt->Augen) < 25000 && C->ProjectWorldLocationToScreen(Wo, Q)) { FLinearColor Fa = AKzWelt::Tuch(F.Id) * .6f + FLinearColor(.4f, .4f, .4f); Fa.A = 1; Schreib(F.Name, Q / Sk, Schrift(TEXT("Black"), 15), Fa, .85f); } }
			if (!C->bAussen && !C->bKran && !C->bFahrt) { const FVector2D Mi(Vx * .5f / Sk, Vy * .5f / Sk); FSlateDrawElement::MakeBox(Out, L + 2, G.ToPaintGeometry(FVector2D(5, 5), FSlateLayoutTransform(Mi - FVector2D(2.5, 2.5))), &St().Fadenkreuz, ESlateDrawEffect::None, FLinearColor(1, 1, 1, .85f)); }
		}
		const bool bKorbWarnung=C->KorbVollHinweis();
        if(bKorbWarnung){
            const FString Wort=Kz::Sprich(TEXT("Korb ist voll"));
            const FSlateFontInfo Font=Schrift(TEXT("Black"),25);
            const FVector2D TextSize(M->Measure(Wort,Font)), Mitte(Vx*.5f/Sk,Vy*.405f/Sk);
            const FVector2D Size(FMath::Max(210.,TextSize.X+48.),TextSize.Y+23.), Ecke=Mitte-Size/2;
            const FSlateBrush* White=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
            FSlateDrawElement::MakeBox(Out,L+1,G.ToPaintGeometry(Size,FSlateLayoutTransform(Ecke)),White,ESlateDrawEffect::None,FLinearColor(.07f,.035f,.023f,.96f));
            FSlateDrawElement::MakeBox(Out,L+1,G.ToPaintGeometry(FVector2D(Size.X,3),FSlateLayoutTransform(Ecke)),White,ESlateDrawEffect::None,FLinearColor(.96f,.32f,.11f,1));
            Schreib(TEXT("Korb ist voll"),Mitte,Font,FLinearColor(1,.78f,.60f,1),.85f);
        }
        for (const FKzFloat& F : C->Floats) { if(F.Art==3||(bKorbWarnung&&F.Text.StartsWith(TEXT("+"))&&(F.Text.EndsWith(TEXT(" Erz"))||F.Text.EndsWith(TEXT(" Kohle")))))continue; const float A = 1 - FMath::Square(F.T); Schreib(F.Text, F.Ort / Sk - FVector2D(0, 80 * (1 - FMath::Square(1 - F.T))), Schrift(TEXT("Black"), F.Art == 1 ? 22 : 17), F.Art == 2 ? FLinearColor(1, .45f, .3f, A) : F.Art == 1 ? FLinearColor(1, .78f, .2f, A) : FLinearColor(1, 1, 1, A), .8f); } if (const float A = C->Schwarz(); A > 0) { FSlateDrawElement::MakeBox(Out, L + 3, G.ToPaintGeometry(), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor(0, 0, 0, A)); L += 4; Schreib(C->bAutoHin ? TEXT("Mine") : TEXT("Zurück zur Baustelle"), FVector2D(Vx * .5f / Sk, Vy * .5f / Sk), Schrift(TEXT("Black"), 26), FLinearColor(1, .93f, .8f, A), 0); } return L + 2;
	}
};

TSharedRef<SWidget> SKzUI::Bild(UTexture2D* T, float Gr, bool bDunkel)
{
	if (!T) return SNew(SBox).WidthOverride(Gr).HeightOverride(Gr); TSharedPtr<FSlateBrush>& B = Pinsel.FindOrAdd(T); if (!B) { B = MakeShared<FSlateBrush>(); B->SetResourceObject(T); B->ImageSize = FVector2D(160, 160); B->DrawAs = ESlateBrushDrawType::Image; } return SNew(SBox).WidthOverride(Gr).HeightOverride(Gr)[SNew(SImage).Image(B.Get()).ColorAndOpacity(bDunkel ? FLinearColor(.02f, .015f, .01f, .28f) : FLinearColor::White)];
}
TSharedRef<SWidget> SKzUI::Knopf(const FString& T, TFunction<void()> F, int32 Art, float Gr, float Breite)
{
	return SNew(SBox).WidthOverride(Breite > 0 ? FOptionalSize(Breite) : FOptionalSize())[SNew(SButton).ButtonStyle(Art == 1 ? &St().Voll : &St().Ruhig).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(FMargin(20, 10)).OnClicked_Lambda([this, F] { if (P.IsValid()) P->Ton((int32)EKzTon::Klick); F(); return FReply::Handled(); })[Txt(T, Gr, TEXT("Bold"), Art == 1 ? Hell : Art == 2 ? Rost : Tinte)]];
}
void SKzUI::SkillSection(bool bMine) { if(SkillPanel.IsValid()) SkillPanel->SetSection(bMine); }
bool SKzUI::SkillIsMine() const { return SkillPanel.IsValid() && SkillPanel->IsMineSection(); }
int32 SKzUI::SkillSelection() const { return SkillPanel.IsValid() ? SkillPanel->SelectedId() : INDEX_NONE; }
bool SKzUI::ShopRowsHit(const FVector2D& At) const { return Spalte.IsValid() && Spalte->GetCachedGeometry().IsUnderLocation(At); }
void SKzUI::Construct(const FArguments& A)
{
	P = A._C; TSharedPtr<SKzSchweber> W; SetVisibility(EVisibility::SelfHitTestInvisible); auto ImSpiel = TAttribute<EVisibility>::CreateLambda([this] { return P.IsValid() && P->Platz >= 0 && !P->Training.Aktiv() && (P->Schirm == EKzSchirm::Spiel || P->Schirm == EKzSchirm::Pause) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; });
	ChildSlot[SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible) + SOverlay::Slot()[SAssignNew(W, SKzSchweber).Visibility_Lambda([this] { return P.IsValid() && !P->Training.Aktiv() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })] + SOverlay::Slot()[SNew(SBox).Visibility(ImSpiel)[Anzeige()]] + SOverlay::Slot()[SAssignNew(SkillPanel, SKzSkillTreeUI).C(P.Get()).OnClose(TFunction<void()>([this] { if (P.IsValid()) P->SkillTreeAn(false); })).Visibility_Lambda([this] { return P.IsValid() && P->bSkillTree && P->Schirm == EKzSchirm::Spiel ? EVisibility::Visible : EVisibility::Collapsed; })] + SOverlay::Slot()[SAssignNew(Menue, SBox).Visibility(EVisibility::SelfHitTestInvisible)] + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[P->Training.Overlay()]]; W->P = P;
}
void SKzUI::Tick(const FGeometry& G, const double Zeit, const float Dt)
{
	SCompoundWidget::Tick(G, Zeit, Dt); AKzSteuerung* C = P.Get(); if (!C) return; Anteil = 0; if (C->bSkillTree && !bSkillWasOpen && SkillPanel.IsValid()) { SkillPanel->Open(); FSlateApplication::Get().SetKeyboardFocus(SkillPanel.ToSharedRef(), EFocusCause::SetDirectly); } bSkillWasOpen = C->bSkillTree;
	const FString N = FString::Printf(TEXT("%d %d"), C->UIStand, Reiter); if (N != StandA) { StandA = N; StandK.Empty(); Menue->SetContent(BaueMenue()); Spalte->SetContent(BaueSpalte()); }
	FString K = FString::FromInt(C->S.Offen) + (C->bPad ? TEXT("p") : TEXT("")); for (const FKzWahl& W : C->S.Wahl) K += FString::Printf(TEXT(" %d.%d"), W.K, W.A); if (K != StandK) { StandK = K; Karten->SetContent(BaueKarten()); } Karten->SetVisibility(C->bKran || C->bSteg || C->BauN >= 0 || C->bFahrt || C->AutoT >= 0 || C->bTafel ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible);
}
// ================================================================ Anzeige im Spiel
TSharedRef<SWidget> SKzUI::Anzeige()
{
	auto C = P; auto Reit = [this, C](const TCHAR* T, int32 I) { return SNew(SBorder).Padding(0).BorderImage_Lambda([this, I]() -> const FSlateBrush* { return Reiter == I ? &St().ReiterAn.Normal : &St().Leer; })[SNew(SButton).ButtonStyle(&St().Durch).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(FMargin(2, 8)).OnClicked_Lambda([this, C, I] { Reiter = I; C->Ton((int32)EKzTon::Klick); return FReply::Handled(); })[Txt(Fix(T), 13, TEXT("Bold"), TAttribute<FSlateColor>::CreateLambda([this, I] { return FSlateColor(Reiter == I ? Hell : Tinte); }))]]; };
	const auto KartenSichtbar = [C] { return C->S.Wahl.Num() > 0 && !C->bKran && !C->bSteg && C->BauN < 0 && !C->bFahrt && C->AutoT < 0 && !C->bTafel; };
    // Split a leading [key] from the translated action, without changing its meaning.
    auto Aktion = [C](bool bAusbau) -> TSharedRef<SWidget> {
        auto Text = [C,bAusbau] { return Kz::Sprich(C->PadText(bAusbau ? C->Ausbau() : C->Einladung())); };
        auto Taste = [Text] { const FString T = Text(); int32 Ende = INDEX_NONE; return T.StartsWith(TEXT("[")) && T.FindChar(TCHAR(']'), Ende) && Ende > 1 ? T.Mid(1, Ende-1) : FString(); };
        auto Rest = [Text] { const FString T = Text(); int32 Ende = INDEX_NONE; return T.StartsWith(TEXT("[")) && T.FindChar(TCHAR(']'), Ende) && Ende > 1 ? T.Mid(Ende+1).TrimStartAndEnd() : T; };
        return SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [SNew(SBox).Visibility_Lambda([Taste] { return Taste().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
                    [SNew(SBorder).BorderImage(&St().HudTrack).Padding(FMargin(7,3))
                        [Txt(HudLive(Taste), bAusbau ? 12 : 14, TEXT("Black"), FSlateColor(HudBrass))]]]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7, 0, 0, 0)
                [SNew(SBox).Visibility_Lambda([Rest] { return Rest().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
                    [SNew(STextBlock).Text(HudLive(Rest)).Font(Schrift(TEXT("Bold"), bAusbau ? 13 : 16))
                        .ColorAndOpacity_Lambda([C,bAusbau] { return FSlateColor(!bAusbau ? HudIvory : C->AusbauGeht() ? HudBrass : HudMuted); })
                        // Explicit wrap width: never AutoWrapText on a shrink-to-content widget.
                        .AutoWrapText(false).WrapTextAt(540.f)]];
    };
    auto Cargo = [C](bool bKorb) -> TSharedRef<SWidget> {
        auto Bestand = [C, bKorb](int32 I) -> FKzZahl { return bKorb ? C->Korb[I] : C->S.Fuhre[C->InMine()][I]; };
        auto Kap = [C, bKorb]() -> FKzZahl { return bKorb ? C->S.KorbMax() : C->S.AutoMax(); };
        return SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(.30f)[HudFit(Txt(bKorb ? HudLabel(TEXT("Korb"), TEXT("Basket")) : HudLabel(TEXT("Ladefläche"), TEXT("Cargo")), 13, TEXT("Bold"), FSlateColor(HudIvory)))]
                + SHorizontalBox::Slot().FillWidth(.70f).Padding(3,0,0,0)[HudFit(Txt(HudLive([Bestand, Kap] { return HudKg(Bestand(0) + Bestand(1)) + TEXT(" / ") + HudKg(Kap()); }), 13, TEXT("Bold"), FSlateColor(HudMuted)), HAlign_Right)]]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[SNew(SBox).HeightOverride(5)[SNew(SProgressBar).Style(&St().HudBalkenG).BorderPadding(FVector2D::ZeroVector).Percent_Lambda([Bestand, Kap]() -> TOptional<float> { return HudAnteil(Bestand(0) + Bestand(1), Kap()); })]]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)[HudFit(Txt(HudLive([Bestand] { return (Kz::bEnglisch ? FString(TEXT("Ore  ")) : FString(TEXT("Erz  "))) + HudKg(Bestand(0)); }), 12, TEXT("Regular"), FSlateColor(HudMuted)))]
                + SHorizontalBox::Slot().FillWidth(1).Padding(5,0,0,0)[HudFit(Txt(HudLive([Bestand] { return (Kz::bEnglisch ? FString(TEXT("Coal  ")) : FString(TEXT("Kohle  "))) + HudKg(Bestand(1)); }), 12, TEXT("Regular"), FSlateColor(HudMuted)), HAlign_Right)]];
    };
    return SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
    // Progress: title, actual height, next milestone, precise material count.
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(22)[SNew(SBox).WidthOverride(342)
        [SNew(SBorder).BorderImage(&St().Hud).Padding(FMargin(15, 11, 15, 12))[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(1)[Txt(HudLive([C] { return C->InMine() ? FString(TEXT("MINE")) : Kz::bEnglisch ? FString(TEXT("BUILD SITE")) : FString(TEXT("BAUSTELLE")); }), 11, TEXT("Bold"), FSlateColor(HudBrass))]
                + SHorizontalBox::Slot().AutoWidth()[Txt(Dyn([C] { return Kz::TurmName(C->S.Turm); }), 12, TEXT("Bold"), FSlateColor(HudMuted))]]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 7)[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)[Txt(Dyn([C] { return C->S.Teile.M <= 0 ? FString(TEXT("0 m")) : Kz::Laenge(FMath::LogX(10.0, 33000.0 * FMath::Max(1e-5f, FKzTurm::Get().HoeheBei(C->S.Anteil()))) + C->S.Turm); }), 30, TEXT("Black"), FSlateColor(HudIvory))]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(6, 0, 0, 2)[Txt(Dyn([C] { return TEXT("von ") + Kz::Laenge(FMath::LogX(10.0, 33000.0) + C->S.Turm); }), 12, TEXT("Regular"), FSlateColor(HudMuted))]]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[Txt(Dyn([C] { return FString::Printf(TEXT("%d. %s"), FMath::Min(10, C->S.Abschnitt + 1), Kz::AbschnittName[FMath::Clamp(C->S.Abschnitt, 0, 9)]); }), 13, TEXT("Bold"), FSlateColor(HudIvory), true)]
            + SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(7)[SNew(SProgressBar).Style(&St().HudBalken).BorderPadding(FVector2D::ZeroVector).Percent_Lambda([C]() -> TOptional<float> { const int32 A = FMath::Clamp(C->S.Abschnitt, 0, 9); const double V = A ? FKzTurm::Get().Grenze[A - 1] : 0; return (float)FMath::Clamp((C->S.Anteil() - V) / (FKzTurm::Get().Grenze[A] - V), 0., 1.); })]]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[HudFit(Txt(Dyn([C] { return Kz::Fmt(C->S.Teile) + TEXT(" von ") + Kz::Fmt(C->S.Soll()) + TEXT(" Bauteilen"); }), 12, TEXT("Regular"), FSlateColor(HudMuted)))]
            + SVerticalBox::Slot().AutoHeight()[Txt(Dyn([C] { const FKzStand& S = C->S; const FKzZahl R = S.Fluss(); if (R.M <= 0 || S.L[4] < 1) return FString(); const double A = FKzTurm::Get().Grenze[FMath::Clamp(S.Abschnitt, 0, 9)] - S.Anteil(); return FString::Printf(TEXT("Abschnitt fertig in etwa %s"), *Kz::Zeit(A > 0 ? FMath::Pow(10.0, FMath::Min(200.0, FMath::LogX(10.0, A) + S.Soll().Log() - R.Log())) : 0)); }), 12, TEXT("Regular"), FSlateColor(HudMuted))]
            + SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([C] { return C->S.Gedraenge() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Txt(TEXT("Gedränge auf der Baustelle: Mehr Montage hilft hier kaum noch."), 12, TEXT("Regular"), HudRust, true)]]]]]
    // Currency and contextual Mine inventory occupy one coherent surface on the right.
    + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(22)[SNew(SBox)
        .Visibility_Lambda([C] { return C->bTafel ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
        .WidthOverride_Lambda([C]() -> FOptionalSize { const FString Text = Kz::Sprich(Kz::Fmt(C->S.Geld) + TEXT(" Francs")); const auto FM = FSlateApplication::Get().GetRenderer()->GetFontMeasureService(); const float Needed = static_cast<float>(FM->Measure(Text, Schrift(TEXT("Black"), 26)).X) + 35.f; const float Basis = C->InMine() || C->bFahrt ? 330.f : 220.f; return FOptionalSize(FMath::Clamp(FMath::CeilToFloat(Needed / 30.f) * 30.f, Basis, 360.f)); })
        [SNew(SBorder).BorderImage(&St().Hud).Padding(FMargin(15, 11, 15, 12))[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Txt(HudLabel(TEXT("KASSE"), TEXT("FUNDS")), 11, TEXT("Bold"), FSlateColor(HudMuted))]
            + SVerticalBox::Slot().AutoHeight()[HudFit(Txt(Dyn([C] { return Kz::Fmt(C->S.Geld) + TEXT(" Francs"); }), 26, TEXT("Black"), FSlateColor(HudBrass)), HAlign_Right)]
            + SVerticalBox::Slot().AutoHeight()[SNew(SVerticalBox).Visibility_Lambda([C] { return C->InMine() || C->bFahrt ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 9)[SNew(SBox).HeightOverride(1)[SNew(SImage).Image(&St().HudLine)]]
                + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)[Txt(HudLive([C]{const int32 Id=C->S.MinePlotActive,Pct=FMath::RoundToInt(C->S.MinePlotRest(Id)*100);return Kz::bEnglisch?FString::Printf(TEXT("Plot %d  /  %d%% deposits"),Id,Pct):FString::Printf(TEXT("Grundstück %d  /  %d%% Vorkommen"),Id,Pct);}),13,TEXT("Bold"),FSlateColor(HudBrass))]
                + SVerticalBox::Slot().AutoHeight()[Cargo(true)]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Cargo(false)]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[SNew(SVerticalBox).Visibility_Lambda([C] { return C->InMine() && C->S.SkillLevel(Kz::SKMineWorkers) > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                    + SVerticalBox::Slot().AutoHeight()[Txt(HudLive([C] { const int32 N = C->S.SkillLevel(Kz::SKMineWorkers); return (Kz::bEnglisch ? FString::Printf(TEXT("Crew: %d miners"), N) : FString::Printf(TEXT("Bergleute: %d"), N)); }), 13, TEXT("Bold"), FSlateColor(HudGreen))]
                    + SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)[Txt(HudLive([C] { const bool bVoll = HudAnteil(C->S.Fuhre[1][0] + C->S.Fuhre[1][1], C->S.AutoMax()) >= .999f; int32 Ziele[5];C->S.MineWorkerTargets(Ziele);bool bLeer=true;for(int32 Ziel:Ziele)bLeer&=Ziel<0; if (bVoll) return Kz::bEnglisch ? FString(TEXT("Waiting for cargo space")) : FString(TEXT("Warten auf freien Laderaum")); if (bLeer) return Kz::bEnglisch ? FString(TEXT("No accessible deposits")) : FString(TEXT("Keine erreichbaren Vorkommen")); return C->S.SkillLevel(Kz::SKMineHaul) > 0 ? (Kz::bEnglisch ? FString(TEXT("Mining + automatic transport")) : FString(TEXT("Abbau + automatischer Transport"))) : (Kz::bEnglisch ? FString(TEXT("Mining and filling vehicle")) : FString(TEXT("Abbau und Beladung"))); }), 12, TEXT("Regular"), FSlateColor(HudMuted), true)]]]]]]
    // Short, centered events use the same surface.
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 25, 0, 0)[SNew(SBox).MaxDesiredWidth(560)
        [SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(18, 9)).Visibility_Lambda([C] { return C->MeldungT > 0 && C->Schirm == EKzSchirm::Spiel ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }).BorderBackgroundColor_Lambda([C] { return FSlateColor(FLinearColor(1, 1, 1, FMath::Clamp(C->MeldungT * 2, 0.f, 1.f))); }).ColorAndOpacity_Lambda([C] { return FLinearColor(1, 1, 1, FMath::Clamp(C->MeldungT * 2, 0.f, 1.f)); })[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(Dyn([C] { return C->Meldung; })).Font(Schrift(TEXT("Bold"), 18)).ColorAndOpacity(FSlateColor(HudBrass)).AutoWrapText(false).WrapTextAt(500.f)]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBox).Visibility_Lambda([C] { return C->MeldungKlein.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })[SNew(STextBlock).Text(Dyn([C] { return C->MeldungKlein; })).Font(Schrift(TEXT("Regular"), 13)).ColorAndOpacity(FSlateColor(HudIvory)).AutoWrapText(false).WrapTextAt(500.f)]]]]]
    // One stack keeps the action strip, rewards, tips and inventory out of the aiming area.
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 18)[SNew(SVerticalBox).Visibility(EVisibility::SelfHitTestInvisible)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 9)
            [SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(11, 6)).Visibility_Lambda([C] { return C->Einladung().IsEmpty() || C->bTafel ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
                [SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Aktion(false)]
                    + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3, 0, 0)[SNew(SBox).Visibility_Lambda([C] { return C->Ausbau().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })[Aktion(true)]]]]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SAssignNew(Karten, SBox).Visibility_Lambda([C] { return C->Schirm == EKzSchirm::Spiel ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)[SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(14, 7)).Visibility_Lambda([C, KartenSichtbar] { return C->Hinweis().IsEmpty() || KartenSichtbar() || C->bTafel ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })[SNew(STextBlock).Text(Dyn([C] { return C->PadText(C->Hinweis()); })).Font(Schrift(TEXT("Regular"), 13)).ColorAndOpacity(FSlateColor(HudIvory)).AutoWrapText(false).WrapTextAt(600.f)]]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Hand()]]

// Compact introduction and contextual key guide.
    + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(22)[SNew(SVerticalBox).Visibility(EVisibility::SelfHitTestInvisible)
        + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)[SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(8, 4)).Visibility_Lambda([C] { return C->SichernT > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Txt(Dyn([C] { return C->SichernText; }), 12, TEXT("Bold"), FSlateColor(HudGreen))]]
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(10, 7)).Visibility_Lambda([C] { return C->Laeuft() && !C->bKran && !C->bFahrt && !C->bTafel && C->BauN<0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 2)[SNew(SBox).Visibility_Lambda([C] { return C->S.Tut == 1 || C->S.Spielzeit < 120 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Txt(HudLabel(TEXT("STEUERUNG"), TEXT("CONTROLS")), 10, TEXT("Bold"), FSlateColor(HudMuted))]]
            + SVerticalBox::Slot().AutoHeight()[Txt(Dyn([C] { if (C->bPad) return (C->S.Tut == 1 || C->S.Spielzeit < 120) ? FString(TEXT("Linker Stick  laufen, drücken zum Rennen\nRechter Stick  umsehen\nRT  arbeiten\nX  ausbauen\nA  springen\nLB und RB  Werkzeug\nB  Maschinen bauen\nY  Tafel\nStart  Pause")) : FString(TEXT("B  Bauen    Y  Tafel    Start  Pause")); return (C->S.Tut == 1 || C->S.Spielzeit < 120) ? FString(TEXT("{WASD}  laufen    {UM}  rennen\n{LEER}  springen    {V}  Ansicht wechseln\n1 bis 7  Werkzeug\n{B}  Maschinen bauen    {TAB}  Tafel\nEsc  Pause")) : FString(TEXT("{B}  Bauen    {TAB}  Tafel    Esc  Pause")); }), 11, TEXT("Regular"), FSlateColor(HudIvory))]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)[SNew(SBox).Visibility_Lambda([C] { return C->bPad ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })[Txt(HudLabel(TEXT("K  Skilltree"), TEXT("K  Skill tree")), 12, TEXT("Bold"), FSlateColor(HudBrass))]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[SNew(SBox).Visibility_Lambda([C] { return C->InMine() && !C->bPad && (C->S.Ger[Kz::GHelm] > 0 || C->S.Ger[Kz::GLampe] > 0 || C->S.Ger[Kz::GFrachtLift] > 0) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
                [Txt(HudLive([C] {
                    TArray<FString> T;
                    if (C->S.Ger[Kz::GHelm] > 0) T.Add(Kz::bEnglisch ? TEXT("L  Light") : TEXT("L  Licht"));
                    if (C->S.Ger[Kz::GLampe] > 0) T.Add(Kz::bEnglisch ? TEXT("J  Lamp") : TEXT("J  Lampe"));
                    if (C->S.Ger[Kz::GFrachtLift] > 0) T.Add(Kz::bEnglisch ? TEXT("H  Hoist") : TEXT("H  Aufzug"));
                    return FString::Join(T, TEXT("   "));
                }), 11, TEXT("Regular"), FSlateColor(HudIvory))]]]]

+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).Visibility_Lambda([C] { return C->bTafel ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })[Knopf(TEXT("Menü"), [C] { C->Geh(EKzSchirm::Pause); }, 0, 15)]]]
// rechts: Werkspalte
	+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill)[SNew(SBox).Visibility_Lambda([C] { return C->bTafel ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; }).WidthOverride(560)[SNew(SBorder).BorderImage(&St().Blatt).Padding(FMargin(18, 16, 14, 14))[SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[HudFit(Txt(Dyn([C] { return Kz::Fmt(C->S.Geld) + TEXT(" Francs"); }), 27, TEXT("Black")))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[Txt(Dyn([C] { return Kz::Fmt(C->S.Lohn()) + TEXT(" Francs pro Bauteil"); }), 13, TEXT("Regular"), FSlateColor(Leise))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 4, 12)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(.8f)[Reit(TEXT("Fabrik"), 0)] + SHorizontalBox::Slot().FillWidth(.85f)[Reit(TEXT("Geräte"), 5)] + SHorizontalBox::Slot().FillWidth(1.15f)[Reit(TEXT("Ausstellung"), 2)] + SHorizontalBox::Slot().FillWidth(.8f)[Reit(TEXT("Album"), 3)]]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 4, 12)[SNew(SButton).ButtonStyle(&St().Karten).IsFocusable(false).ContentPadding(FMargin(14, 11)).HAlign(HAlign_Fill).OnClicked_Lambda([C] { C->SkillTreeAn(true); C->Ton((int32)EKzTon::Klick); return FReply::Handled(); })[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Txt(TEXT("SKILLTREE"), 17, TEXT("Black"), Gold)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,0,0)[Txt(HudLive([] { return (Kz::bEnglisch ? FString::Printf(TEXT("%d skills  ·  6 branches"), Kz::Skills.Num()) : FString::Printf(TEXT("%d Skills  ·  6 Zweige"), Kz::Skills.Num())); }), 13, TEXT("Bold"), FSlateColor(Leise))]]]
		+ SVerticalBox::Slot().FillHeight(1)[SAssignNew(Spalte, SBox)]]]];
}
TSharedRef<SWidget> SKzUI::Hand()
{
	auto C = P; TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox);
    // Contextual material readout: only the montage station can also consume its own input buffer.
    auto Montage=[C]{return C.IsValid()&&C->Nah==Kz::WMontage&&C->BauN<0;};
    auto MaterialKontext=[C]{return C.IsValid()&&C->Laeuft()&&!C->InMine()&&!C->Faehrt()&&!C->bKran&&C->AutoT<0&&(C->Nah==1||C->Nah==Kz::WMontage||C->BauN>=0);};
    auto MaterialMenge=[C,Montage](int32 I){const FKzZahl Q=C->S.Lager[I];return Montage()&&C->S.Masch.Num()>0&&C->S.Masch[0].T==Kz::WMontage?Q+C->S.Masch[0].Ein[I]:Q;};
    TSharedRef<SHorizontalBox> MaterialZeile=SNew(SHorizontalBox);
    for(int32 I:{Kz::WNiete,Kz::WPlatte,Kz::WTraeger})MaterialZeile->AddSlot().FillWidth(1).Padding(5,0)[SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,4,0)[Bild(C->BilderI[I],24)]
        + SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Txt(Fix(Kz::Werk[I].Ware),11,TEXT("Regular"),FSlateColor(HudMuted))]
            + SVerticalBox::Slot().AutoHeight()[SNew(SKzExactText).Value(Dyn([MaterialMenge,I]{return Kz::WareText(I,MaterialMenge(I));})).Tint_Lambda([MaterialMenge,I]{return FSlateColor(MaterialMenge(I).M>0?HudIvory:HudRust);})]]];
    TSharedRef<SWidget> Material=SNew(SBorder).BorderImage(&St().Hud).Padding(FMargin(9,5)).Visibility_Lambda([MaterialKontext]{return MaterialKontext()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})[SNew(SBox).WidthOverride(342)[SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,2)[Txt(HudLive([Montage]{return Montage()?(Kz::bEnglisch?FString(TEXT("READY FOR ASSEMBLY")):FString(TEXT("ZUR MONTAGE VERFÜGBAR"))):(Kz::bEnglisch?FString(TEXT("MATERIAL STOCK")):FString(TEXT("MATERIALVORRAT")));}),10,TEXT("Bold"),FSlateColor(HudBrass))]
        + SVerticalBox::Slot().AutoHeight()[MaterialZeile]]];
	// Inventory tiles represent actual held stock, not empty slots or assembly performance.
	auto Bestand = [C](int32 I) -> FKzZahl { if (!C.IsValid()) return FKzZahl(); return C->InMine() ? (I >= 5 ? C->Korb[I - 5] : FKzZahl()) : C->S.Lager[Kz::WareVon(I)]; };
	for (int32 I : { 5, 6, 0, 1, 2, 3 }) H->AddSlot().AutoWidth()[SNew(SBox).WidthOverride_Lambda([Bestand,I]() -> FOptionalSize { const FVector2D Sz(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Kz::Sprich(Kz::WareText(I,Bestand(I))),Schrift(TEXT("Bold"),16))); return FOptionalSize(FMath::Clamp(FMath::CeilToFloat((static_cast<float>(Sz.X)+40.f)/6.f)*6.f,108.f,124.f)); })
        .Visibility_Lambda([Bestand,I,MaterialKontext] { return Bestand(I).M>0&&!(I>=1&&I<=3&&MaterialKontext())?EVisibility::HitTestInvisible:EVisibility::Collapsed; })
        [SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 5, 0)[Bild(C->BilderI[I], 27)]
                + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()[Txt(Fix(Kz::Werk[I].Ware), 11, TEXT("Regular"), FSlateColor(HudMuted))]
                    + SVerticalBox::Slot().AutoHeight()[SNew(SKzExactText).Value(Dyn([Bestand,I] { return Kz::WareText(I,Bestand(I)); })).Tint_Lambda([C,I] { const int32 N=C->Hand == 1 ? C->BankWare() : C->Hand; return FSlateColor(N == I ? HudBrass : HudIvory); })]]]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 10, 0)[SNew(SBox).HeightOverride(4)[SNew(SProgressBar).Style(&St().HudBalkenG).BorderPadding(FVector2D::ZeroVector).Percent_Lambda([C, Bestand, I]() -> TOptional<float> { return HudAnteil(Bestand(I), C->InMine() ? C->S.KorbMax() : C->S.Platz() * (I == 0 || I > 4 ? 2 : 1)); })]]]];
TSharedRef<SHorizontalBox> Bau = SNew(SHorizontalBox); for (int32 N = 0; N < Kz::BauZahl; ++N) // Leiste im Baumodus
	{
		const int32 A = Kz::BauArt[N].B; UTexture2D* T = A < Kz::WerkZahl ? C->BilderW[A] : A == Kz::BaBand ? C->BilderG[Kz::GBand] : A == Kz::BaWeiche ? C->BilderG[Kz::GWeiche] : Kz::IstHandBau(A)?C->BilderW[A==Kz::BaHandOfen?0:1]:A == Kz::BaDampf ? C->BilderW[9] : A == Kz::BaSchieb ? C->BilderW[7] : C->BilderW[8];
		Bau->AddSlot().AutoWidth().Padding(3, 0)[SNew(SBox).WidthOverride(90).HeightOverride(112)[SNew(SBorder).BorderImage(&St().Hud).Padding(FMargin(6, 5)).HAlign(HAlign_Fill).BorderBackgroundColor_Lambda([C, N] { return FSlateColor(C->BauN == N ? FLinearColor(1, .78f, .45f) : FLinearColor(1, 1, 1, .92f)); }).ColorAndOpacity_Lambda([C, A] { return C->S.Frei(A) ? FLinearColor::White : FLinearColor(1, 1, 1, .45f); })[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Bild(T, 50)] + SVerticalBox::Slot().AutoHeight()[SNew(SKzExactText).Value(Fix(FString::Printf(TEXT("%s%s"), N < 10 ? *FString::Printf(TEXT("%d  "), (N + 1) % 10) : TEXT(""), A == Kz::BaDampf ? TEXT("Dampf") : A == Kz::WTraeger ? TEXT("Trägerwerk") : A == Kz::BaBand ? TEXT("Band") : *Kz::BauName(A)))).Tint(FSlateColor(Tinte)).PointSize(11).Weight(TEXT("Black")).Center(true)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Txt(Dyn([C, A, N] { const FKzStand& S = C->S; if(Kz::IstHandBau(A)){const int32 H=S.HandWerkFrei(A==Kz::BaHandBank?1:0);return H<0?FString(TEXT("4 / 4")):H<2?FString(TEXT("kostenlos")):Kz::Fmt(S.HandWerkPreis(H))+TEXT(" Fr.");}return !S.Frei(A) ? A == Kz::BaDampf ? FString(TEXT("ab Turm 2")) : FString::Printf(TEXT("ab %d Bauteilen"), Kz::BauArt[N].Ab) : A == Kz::BaDampf ? Kz::Fmt(S.PreisDampf()) + TEXT(" Fr.") : A < Kz::WerkZahl ? Kz::Fmt(S.PreisNeu(A)) + TEXT(" Fr.") : A == Kz::BaBand ? FString::Printf(TEXT("%d Fr. je Feld"), (int32)Kz::BandPreis) : A == Kz::BaWeiche ? FString::Printf(TEXT("%d Fr."), (int32)Kz::WeichenPreis) : FString(TEXT("kostenlos")); }), 11, TEXT("Bold"), FSlateColor(HudBrass))]]]];
	}
	TSharedRef<SWidget> BauL = SNew(SVerticalBox).Visibility_Lambda([C] { return C->BauN >= 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 8)[SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(16, 7))[SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Txt(Dyn([C] { return C->BauN >= 0 ? Kz::BauText(Kz::BauArt[C->BauN].B) : FString(); }), 14, TEXT("Bold"), FSlateColor(HudIvory))] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Txt(Dyn([C] { FKzZahl P; const int32 I = C->S.PlanNaechstes(P); const FString Pl = I >= 0 && C->S.PlanFrei(I) ? FString::Printf(TEXT("     %s  nach Bauplan: %s, %s Francs"), C->bPad ? TEXT("Steuerkreuz rechts") : TEXT("P"), *C->S.PlanName(I), *Kz::Fmt(P)) : FString(); return FString(C->bPad ? TEXT("RT  bauen     LB und RB  wählen     X halten  abbauen     B  zurück") : TEXT("Linksklick  bauen     Mausrad  wählen     {X} halten  abbauen     Rechtsklick  zurück")) + Pl; }), 13, TEXT("Regular"), FSlateColor(Hx(TEXT("E9DCC6"))))]]] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Bau];
	    const TSharedRef<SWidget> Vorrat = SNew(SBorder).BorderImage(&St().Hud).Padding(FMargin(13, 8, 3, 8))
        .Visibility_Lambda([C,Bestand,MaterialKontext] { if(C->BauN>=0||C->bTafel)return EVisibility::Collapsed;for(int32 I:{5,6,0,1,2,3})if(Bestand(I).M>0&&!(I>=1&&I<=3&&MaterialKontext()))return EVisibility::HitTestInvisible;return EVisibility::Collapsed; })[H];
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 8)[SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(16, 5)).Visibility_Lambda([C] { return C->S.Rausch > 0 || C->S.HandRausch > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Txt(Dyn([C] { return C->S.Rausch > 0 ? FString::Printf(TEXT("Goldrausch: Werke mal %s, noch %d s"), *Kz::De(C->S.RauschFaktor(), 1), FMath::CeilToInt32(C->S.Rausch)) : FString::Printf(TEXT("Goldene Hände, noch %d s"), FMath::CeilToInt32(C->S.HandRausch)); }), 15, TEXT("Bold"), FSlateColor(HudIvory))]] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,4)[Material] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[BauL] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Vorrat];
}
TSharedRef<SWidget> SKzUI::BaueKarten()
{
	auto C = P; if (!C.IsValid() || !C->S.Wahl.Num() || C->Platz < 0) return SNullWidget::NullWidget; TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox);
	static const TCHAR* Z[] = { TEXT("Werke"), TEXT("Werke, selten"), TEXT("Ein Werk"), TEXT("Handarbeit"), TEXT("Francs"), TEXT("Preise"), TEXT("Gold"), TEXT("Sofort") };
	for (int32 J = 0; J < C->S.Wahl.Num(); ++J) { const FKzWahl W = C->S.Wahl[J]; H->AddSlot().AutoWidth().Padding(4, 0)[SNew(SBox).WidthOverride(206).MinDesiredHeight(122)[SNew(SButton).ButtonStyle(&St().HudKarte).IsFocusable(false).ContentPadding(FMargin(12, 9)).OnClicked_Lambda([C, J] { C->Karte(J); return FReply::Handled(); })[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Txt((C->bPad ? FString::Printf(TEXT("Steuerkreuz %s  ·  %s"), J == 0 ? TEXT("links") : J == 1 ? TEXT("oben") : J == 2 ? TEXT("rechts") : TEXT("unten"), Z[W.K]) : FString::Printf(TEXT("Taste %d  ·  %s"), J + 1, Z[W.K])), 11, TEXT("Bold"), HudBrass)] + SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 6)[Txt(FString(Kz::KartenName[W.K]), 15, TEXT("Black"), HudIvory)] + SVerticalBox::Slot().AutoHeight()[Txt(Kz::KartenText(W.K, W.A), 13, TEXT("Regular"), HudIvory, true)]]]]; }
	return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 8)[SNew(SBorder).BorderImage(&St().HudHint).Padding(FMargin(12, 5))[Txt(C->bPad ? FString(TEXT("Abschnitt fertig! Nimm eine Karte mit dem Steuerkreuz")) : C->S.Offen > 1 ? FString::Printf(TEXT("Such dir eine Karte aus: Taste 1, 2 oder 3 (%d offen)"), C->S.Offen) : FString(TEXT("Abschnitt fertig! Nimm eine Karte mit den Tasten 1, 2 oder 3")), 14, TEXT("Bold"), HudIvory)]] + SVerticalBox::Slot().AutoHeight()[H];
}
// ================================================================ Spalte rechts
static FKzZahl Kosten(const TWeakObjectPtr<AKzSteuerung>& C, int32 I) { return I != 4 && !C->S.Zahl(I) ? C->S.PreisNeu(I) : C->S.Preis(I, C->KaufZahl(I)); }
TSharedRef<SWidget> SKzUI::BaueSpalte()
{
	auto C = P; if (!C.IsValid() || C->Platz < 0) return SNullWidget::NullWidget; TSharedRef<SScrollBox> L = SNew(SScrollBox).ScrollBarStyle(&St().Leiste).ScrollBarThickness(FVector2D(7, 7)).ScrollBarPadding(FMargin(4, 0, 0, 0)); TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
	auto Kasten = [](TSharedRef<SWidget> W) { return SNew(SBorder).BorderImage(&St().Karte).Padding(FMargin(14, 12))[W]; };
	if (Reiter == 0)
	{
		TSharedRef<SHorizontalBox> M = SNew(SHorizontalBox); M->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Txt(TEXT("Ausbau in Schritten von"), 13, TEXT("Regular"), Leise)];
		for (int32 N : { 1, 10, 100, 0 }) M->AddSlot().AutoWidth().Padding(3, 0)[SNew(SBorder).Padding(0).BorderImage_Lambda([C, N]() -> const FSlateBrush* { return C->S.Menge == N ? &St().ReiterAn.Normal : &St().Leer; })[SNew(SButton).ButtonStyle(&St().Durch).IsFocusable(false).ContentPadding(FMargin(11, 5)).OnClicked_Lambda([C, N] { C->S.Menge = N; C->Ton((int32)EKzTon::Klick); return FReply::Handled(); })[Txt(Fix(N ? FString::FromInt(N) : FString(TEXT("Max"))), 13, TEXT("Bold"), TAttribute<FSlateColor>::CreateLambda([C, N] { return FSlateColor(C->S.Menge == N ? Hell : Tinte); }))]]];
		V->AddSlot().AutoHeight().Padding(0, 0, 4, 8)[M];
		L->AddSlot().Padding(0, 0, 4, 8)[SNew(SButton).ButtonStyle(&St().Zeile).IsFocusable(false).ContentPadding(FMargin(14, 10)).Visibility_Lambda([C] { FKzZahl P; return C->S.PlanNaechstes(P) == -1 ? EVisibility::Collapsed : EVisibility::Visible; }).OnClicked_Lambda([C] { C->KaufPlan(); return FReply::Handled(); })[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Txt(Dyn([C] { FKzZahl P; const int32 N = C->S.PlanNaechstes(P); return N < 0 ? FString(TEXT("Bauplan: Platz ist belegt")) : TEXT("Bauplan, als Nächstes: ") + C->S.PlanName(N) + (C->S.PlanFrei(N) ? TEXT("  ·  ") + Kz::Fmt(P) + TEXT(" Francs") : FString(TEXT("  ·  noch gesperrt"))); }), 14, TEXT("Black"))]
			+ SVerticalBox::Slot().AutoHeight()[Txt(FString(TEXT("Stellt Stück für Stück eine Musterfabrik auf. Mit {B} baust du frei.")), 12, TEXT("Regular"), Leise, true)]]];
		for (int32 I : { 5, 6, 0, 1, 2, 3, 4 }) L->AddSlot().Padding(0, 0, 4, 8)[SNew(SButton).ButtonStyle(&St().Zeile).IsFocusable(false).ContentPadding(FMargin(12, 10, 14, 12)).ButtonColorAndOpacity_Lambda([C, I] { return C->S.Geld >= Kosten(C, I) ? FLinearColor::White : FLinearColor(.9f, .87f, .81f); }).OnClicked_Lambda([C, I] { C->KaufW(I); return FReply::Handled(); })[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[Bild(C->BilderW[I], 78)]
			+ SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Txt(Dyn([C, I] { return Kz::WerkName(I, C->S.L[I]); }), 14, TEXT("Black"))] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Txt(Dyn([C, I] { const int32 N = C->S.Zahl(I); return !C->S.L[I] ? FString(TEXT("neu")) : N > 1 ? FString::Printf(TEXT("%d Stück, bis Stufe %d"), N, C->S.L[I]) : FString::Printf(TEXT("Stufe %d"), C->S.L[I]); }), 12, TEXT("Bold"), FSlateColor(Rost))]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 1, 0, 5)[Txt(Dyn([C, I] { const FKzStand& S = C->S; if (!S.L[I]) return FString(Kz::Werk[I].T); return Kz::WareText(I, S.Rate(I)) + (I ? FString(TEXT(" ")) + Kz::Werk[I].Ware : FString(TEXT(" Eisen"))) + TEXT(" pro s"); }), 13, TEXT("Regular"), FSlateColor(Tinte), true)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(6)[SNew(SProgressBar).Style(&St().BalkenGo).BorderPadding(FVector2D::ZeroVector).Percent_Lambda([C, I]() -> TOptional<float> { return (C->S.L[I] % 10) / 10.f; })]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Txt(Dyn([C, I] { if (!C->S.Frei(I)) return FString(TEXT("noch gesperrt")); if (I != 4 && !C->S.Zahl(I)) return Kz::Fmt(Kosten(C, I)) + TEXT(" Francs, aufstellen"); const int32 K = C->KaufZahl(I); return Kz::Fmt(C->S.Preis(I, K)) + TEXT(" Francs") + (K > 1 ? FString::Printf(TEXT(" für %d"), K) : FString()); }), 14, TEXT("Bold"), TAttribute<FSlateColor>::CreateLambda([C, I] { return FSlateColor(C->S.Geld >= Kosten(C, I) ? Gruen : Leise); }))]
					+ SHorizontalBox::Slot().AutoWidth()[Txt(Dyn([C, I] { const FKzStand& S = C->S; if (!S.L[I]) return FString(); return S.Stau[I] == 3 ? FString(TEXT("Band zu langsam")) : S.Engpass() == I ? FString(TEXT("Engpass")) : S.Stau[I] == 1 ? FString(TEXT("wartet auf Material")) : S.Stau[I] == 2 ? FString(TEXT("Ausgang voll")) : FString(); }), 12, TEXT("Bold"), TAttribute<FSlateColor>::CreateLambda([C, I] { return FSlateColor(C->S.Engpass() == I ? Rost : Leise); }))]]]]];
		L->AddSlot().Padding(4, 2)[Txt(TEXT("Hier wird immer die schwächste Maschine einer Art ausgebaut. Alle 10 Stufen steigt die Leistung auf mehr als das Doppelte. Der Turm wächst nur so schnell wie die langsamste Art."), 12, TEXT("Regular"), Leise, true)];
	}
	else if (Reiter == 1)
	{
		L->AddSlot().Padding(4, 2)[Txt(TEXT("Verbesserungen werden im Skilltree freigeschaltet."), 15, TEXT("Bold"), Tinte, true)];
		L->AddSlot().Padding(4, 4)[Knopf(TEXT("SKILLTREE"), [C] { C->SkillTreeAn(true); }, 1, 17)];
	}
	else if (Reiter == 5)
	{
		for (int32 I = 0; I < Kz::GeraetZahl; ++I) { if (I == Kz::GSchaufel || I == Kz::GHacke) continue; auto Voll = [C, I] { return Kz::Geraet[I].Max && C->S.Ger[I] >= Kz::Geraet[I].Max; }; L->AddSlot().Padding(0, 0, 4, 8)[SNew(SButton).ButtonStyle(&St().Zeile).IsFocusable(false).ContentPadding(FMargin(12, 10, 14, 10)).ButtonColorAndOpacity_Lambda([C, I, Voll] { return !Voll() && C->S.Geld >= C->S.GerPreis(I) ? FLinearColor::White : FLinearColor(.9f, .87f, .81f); }).OnClicked_Lambda([C, I] { C->KaufG(I); return FReply::Handled(); })[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[Bild(C->BilderG[I], 72)]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Txt(FString(Kz::Geraet[I].N), 16, TEXT("Black"))] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Txt(Dyn([C, I] { return C->S.Ger[I] ? FString::Printf(TEXT("Stufe %d"), C->S.Ger[I]) : FString(TEXT("neu")); }), 13, TEXT("Bold"), FSlateColor(Rost))]] + SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 4)[Txt(FString(Kz::Geraet[I].T), 13, TEXT("Regular"), Tinte, true)]
				+ SVerticalBox::Slot().AutoHeight()[Txt(Dyn([C, I, Voll] { return Voll() ? FString(TEXT("Voll ausgebaut")) : Kz::Fmt(C->S.GerPreis(I)) + TEXT(" Francs"); }), 14, TEXT("Bold"), TAttribute<FSlateColor>::CreateLambda([C, I, Voll] { return FSlateColor(!Voll() && C->S.Geld >= C->S.GerPreis(I) ? Gruen : Leise); }))]]]]; }
	}
	else if (Reiter == 4)
	{
		// Legacy UI category retained only as a safe redirect for older automated previews.
		L->AddSlot().Padding(4, 2)[Txt(TEXT("Neue Werkzeuge werden im Skilltree freigeschaltet."), 15, TEXT("Bold"), Tinte, true)];
		L->AddSlot().Padding(4, 4)[Knopf(TEXT("SKILLTREE"), [C] { C->SkillTreeAn(true); }, 1, 17)];
	}
	else if (Reiter == 2)
	{
		L->AddSlot().Padding(0, 0, 4, 8)[Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Txt(TEXT("Weltausstellung"), 17, TEXT("Black"))] + SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 8)[Txt(TEXT("Fang wieder beim ersten Eiffelturm an und nimm Medaillen mit. Damit kaufst du Verbesserungen, die für immer bleiben. Je mehr Türme stehen, desto mehr Medaillen."), 13, TEXT("Regular"), Tinte, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[Txt(Dyn([C] { return FString::Printf(TEXT("%s Medaillen"), *Kz::De(C->S.Med, 0)); }), 18, TEXT("Black"), FSlateColor(Gold))]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SButton).ButtonStyle(&St().Voll).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(FMargin(12, 10)).IsEnabled_Lambda([C] { return C->S.MedGewinn() > 0; }).OnClicked_Lambda([C] { C->Ausstellung(); return FReply::Handled(); })[Txt(Dyn([C] { const double M = C->S.MedGewinn(); return M > 0 ? FString::Printf(TEXT("Eröffnen für %s Medaillen"), *Kz::De(M, 0)) : FString::Printf(TEXT("Ab %d fertigen Türmen (%d stehen)"), Kz::AusstellungAb, C->S.Turm); }), 15, TEXT("Bold"), FSlateColor(Hell))]])];
		for (int32 I = 0; I < Kz::BaumZahl; ++I) L->AddSlot().Padding(0, 0, 4, 8)[SNew(SButton).ButtonStyle(&St().Zeile).IsFocusable(false).ContentPadding(FMargin(16, 11)).ButtonColorAndOpacity_Lambda([C, I] { return (!(Kz::Baum[I].Max && C->S.Baum[I] >= Kz::Baum[I].Max) && C->S.Med >= C->S.BaumPreis(I)) ? FLinearColor::White : FLinearColor(.9f, .87f, .81f); }).OnClicked_Lambda([C, I] { C->KaufB(I); return FReply::Handled(); })[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Txt(FString(Kz::Baum[I].N), 16, TEXT("Black"))] + SHorizontalBox::Slot().AutoWidth()[Txt(Dyn([C, I] { return Kz::Baum[I].Max == 1 ? (C->S.Baum[I] ? FString(TEXT("vorhanden")) : FString()) : FString::Printf(TEXT("Stufe %d"), C->S.Baum[I]); }), 13, TEXT("Bold"), FSlateColor(Rost))]] + SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 5)[Txt(FString(Kz::Baum[I].T), 13, TEXT("Regular"), Tinte, true)]
			+ SVerticalBox::Slot().AutoHeight()[Txt(Dyn([C, I] { return Kz::Baum[I].Max && C->S.Baum[I] >= Kz::Baum[I].Max ? FString(TEXT("Voll ausgebaut")) : Kz::De(C->S.BaumPreis(I), 0) + TEXT(" Medaillen"); }), 14, TEXT("Bold"), TAttribute<FSlateColor>::CreateLambda([C, I] { return FSlateColor(!(Kz::Baum[I].Max && C->S.Baum[I] >= Kz::Baum[I].Max) && C->S.Med >= C->S.BaumPreis(I) ? Gruen : Leise); }))]]];
		L->AddSlot().Padding(0, 0, 4, 8)[SNew(SBox).Visibility_Lambda([C] { return C->S.Baum[Kz::BAuto] ? EVisibility::Visible : EVisibility::Collapsed; })[SNew(SButton).ButtonStyle(&St().Ruhig).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(FMargin(12, 9)).OnClicked_Lambda([C] { C->SetzPolier(!C->S.bPolier); C->Ton((int32)EKzTon::Klick); return FReply::Handled(); })[Txt(Dyn([C] { return C->S.bPolier ? FString(TEXT("Vorarbeiter macht Pause")) : FString(TEXT("Vorarbeiter wieder losschicken")); }), 14, TEXT("Bold"))]]];
	}
	else
	{
		TSharedRef<SVerticalBox> K = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[Txt(TEXT("Deine Karten"), 15, TEXT("Black"))]; for (int32 I = 0; I < Kz::KartenZahl; ++I) K->AddSlot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Txt(FString(Kz::KartenName[I]), 13)] + SHorizontalBox::Slot().AutoWidth()[Txt(Dyn([C, I] { return FString::Printf(TEXT("%d"), C->S.KListe[I]); }), 13, TEXT("Bold"))]]; L->AddSlot().Padding(0, 0, 4, 8)[Kasten(K)];
		const int32 N = Kz::DingeUnter(C->S.Rekord), Bis = FMath::Max(N + 3, 1), Von = FMath::Max(0, N - 60); L->AddSlot().Padding(4, 0, 4, 8)[Txt(FString::Printf(TEXT("Dein höchster Turm überragt schon %d Dinge. Jedes macht alle Werke 1 %% schneller."), N), 13, TEXT("Regular"), Leise, true)]; TSharedRef<SWrapBox> W = SNew(SWrapBox).UseAllottedSize(true);
		for (int32 I = Bis - 1; I >= Von; --I) { const bool bDa = I < N; const Kz::FDing D = Kz::Ding(I); W->AddSlot().Padding(0, 0, 8, 8)[SNew(SBox).WidthOverride(134).HeightOverride(158)[SNew(SBorder).BorderImage(&St().Karte).Padding(FMargin(8, 8)).HAlign(HAlign_Center)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Bild(C->Bilder[Kz::DingModell(I)], 84, !bDa)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4, 0, 0)[SNew(STextBlock).Text(Fix(bDa ? FString(D.N) : FString(TEXT("Noch unerreicht")))).Font(Schrift(TEXT("Bold"), 11)).ColorAndOpacity(bDa ? Tinte : Leise).AutoWrapText(true).Justification(ETextJustify::Center)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Txt(Kz::Laenge(D.L), 11, TEXT("Regular"), Leise)]]]]; }
		L->AddSlot()[W];
		auto Z = [C](const TCHAR* T, TFunction<FString()> F) { return SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Txt(FString(T), 13)] + SHorizontalBox::Slot().AutoWidth()[Txt(Dyn(F), 13, TEXT("Bold"))]; };
		L->AddSlot().Padding(0, 0, 4, 8)[Kasten(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[Txt(TEXT("Statistik"), 15, TEXT("Black"))] + SVerticalBox::Slot().AutoHeight()[Z(TEXT("Spielzeit"), [C] { return Kz::Zeit(C->S.Spielzeit); })] + SVerticalBox::Slot().AutoHeight()[Z(TEXT("Fertige Türme insgesamt"), [C] { return Kz::De(C->S.Gesamt, 0); })] + SVerticalBox::Slot().AutoHeight()[Z(TEXT("Handgriffe"), [C] { return Kz::De(C->S.Griffe, 0); })] + SVerticalBox::Slot().AutoHeight()[Z(TEXT("Goldene Nieten"), [C] { return Kz::De(C->S.GoldGes, 0); })] + SVerticalBox::Slot().AutoHeight()[Z(TEXT("Weltausstellungen"), [C] { return FString::FromInt(C->S.Ausstellungen); })])];
	}
	V->AddSlot().FillHeight(1)[L]; return V;
}
// ================================================================ Menues
TSharedRef<SWidget> SKzUI::Blatt(const FString& T, TSharedRef<SWidget> I, float B) { return SNew(SBox).WidthOverride(B).MaxDesiredHeight(980)[SNew(SBorder).BorderImage(&St().Blatt).Padding(FMargin(36, 28, 36, 32))[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)[Txt(T, 30, TEXT("Black"))] + SVerticalBox::Slot().AutoHeight()[I]]]; }
TSharedRef<SWidget> SKzUI::BaueMenue()
{
	AKzSteuerung* C = P.Get(); if (!C) return SNullWidget::NullWidget; TSharedRef<SOverlay> O = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
	auto Mitte = [&](TSharedRef<SWidget> W, bool bSchleier) { O->AddSlot()[SNew(SBorder).BorderImage(bSchleier ? (const FSlateBrush*)&St().Schleier : &St().Leer).HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(12)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[W]]]; };
	switch (C->Schirm) { case EKzSchirm::Haupt: O->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)[SNew(SKzMenuShade)]; O->AddSlot().HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(96, 12, 12, 12)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[Haupt()]]; break; case EKzSchirm::Staende: Mitte(Staende(), true); break; case EKzSchirm::Einstellungen: Mitte(Einstellungen(), true); break; case EKzSchirm::Ueber: Mitte(Ueber(), true); break; case EKzSchirm::Pause: Mitte(Pause(), true); break; case EKzSchirm::Mehr: Mitte(Mehr(), true); break; case EKzSchirm::Tasten: Mitte(TastenBlatt(), true); break; default: break; }
	if (!C->Frage.IsEmpty()) Mitte(Frage(), true); return O;
}
TSharedRef<SWidget> SKzUI::Haupt()
{
    auto C = P;
    TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
    auto Titel = [](const TCHAR* T, float G) { TSharedRef<STextBlock> B = Txt(FString(T), G, TEXT("Black"), Hell); B->SetShadowOffset(FVector2D(3, 4)); B->SetShadowColorAndOpacity(FLinearColor(.05f, .02f, .01f, .65f)); return B; };
    // Maintain the custom tower wordmark with a restrained brass rule above it.
    V->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(2,0,0,10)[SNew(SBox).WidthOverride(45).HeightOverride(4)[SNew(SImage).Image(&St().HudMeter)]];
    V->AddSlot().AutoHeight()[Titel(TEXT("Build the"), 50)];
    V->AddSlot().AutoHeight().Padding(-4, -40, 0, 0)[SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Titel(TEXT("Eiffe"), 104)]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(-2, 0, 0, 0)[SNew(SKzEiffelLetter)]];
    V->AddSlot().AutoHeight().Padding(3, 2, 0, 31)[Txt(TEXT("Bau den Eiffelturm. Und dann den nächsten."), 16, TEXT("Regular"), HudMuted)];
    const int32 L = C->O.LetzterPlatz;
    const bool bWeiter = L >= 0 && C->Plaetze[L].bDa;
    auto MenuKnopf = [this](const FString& T, TFunction<void()> F, int32 Art, float W) -> TSharedRef<SWidget>
    {
        const bool bHaupt = Art==1, bLeise = Art==2;
        return SNew(SBox).WidthOverride(W)
            [SNew(SButton).ButtonStyle(bHaupt ? &St().MenuPrimaer : bLeise ? &St().MenuLeise : &St().MenuSekundaer)
                .IsFocusable(false).HAlign(HAlign_Fill).ContentPadding(FMargin(15, bLeise ? 7 : 10))
                .OnClicked_Lambda([this,F] { if (P.IsValid()) P->Ton((int32)EKzTon::Klick); F(); return FReply::Handled(); })
                [SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Txt(T, bLeise ? 14 : 18, TEXT("Bold"), bHaupt ? Hx(TEXT("22272A")) : bLeise ? HudMuted : HudIvory)]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Txt(TEXT("\u203A"), bLeise ? 14 : 19, TEXT("Bold"), bHaupt ? Hx(TEXT("433C31")) : HudBrass)]]];
    };
    auto K = [&](const FString& T, TFunction<void()> F, int32 Art = 0)
    {
        V->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, Art==1 ? 12 : 7)[MenuKnopf(T,F,Art,344)];
    };
    if (bWeiter) K(TEXT("Weiterbauen"), [C,L] { C->Starte(L); }, 1);
    K(bWeiter ? TEXT("Spielstände") : TEXT("Spielen"), [C] { C->Geh(EKzSchirm::Staende); }, bWeiter ? 0 : 1);
    K(TEXT("Mehrspieler"), [C] { C->Geh(EKzSchirm::Mehr); });
    K(TEXT("Einstellungen"), [C] { C->Geh(EKzSchirm::Einstellungen); });
    K(TEXT("So wird gebaut"), [C] { C->Geh(EKzSchirm::Ueber); });
    V->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,5,0,8)[SNew(SBox).WidthOverride(344).HeightOverride(1)[SNew(SImage).Image(&St().HudLine)]];
    V->AddSlot().AutoHeight().HAlign(HAlign_Left)[SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth()[MenuKnopf(TEXT("Beenden"), [C] { C->Zurueck(); }, 2, 180)]
        + SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)[MenuKnopf(Kz::bEnglisch ? TEXT("Deutsch") : TEXT("English"), [C] { C->Sprache(Kz::bEnglisch ? 0 : 1); C->OptionenSichern(); }, 2, 156)]];
    return V;
}

TSharedRef<SWidget> SKzUI::Staende()
{
	auto C = P; TSharedRef<SVerticalBox> V = SNew(SVerticalBox);
	for (int32 I = 0; I < 3; ++I)
	{
		const FKzPlatz& Q = C->Plaetze[I]; FString T1 = FString::Printf(TEXT("Baustelle %d"), I + 1), T2 = Q.bDa ? FString::Printf(TEXT("%s, Rekord %s, Spielzeit %s"), *Kz::TurmName(Q.S.Turm), *Kz::Laenge(Q.S.Rekord), *Kz::Zeit(Q.S.Spielzeit)) : Q.bKaputt ? FString(TEXT("Dieser Spielstand ist beschädigt.")) : FString(TEXT("Noch leer"));
		TSharedRef<SHorizontalBox> H = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Txt(T1, 18, TEXT("Black"))] + SVerticalBox::Slot().AutoHeight()[Txt(T2, 14, TEXT("Regular"), Leise, true)]];
		if (Q.bDa || Q.bKaputt) H->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0)[Knopf(TEXT("Löschen"), [C, I] { C->Fragen(FString::Printf(TEXT("Baustelle %d löschen?\n\nDer Spielstand ist danach weg und lässt sich nicht zurückholen."), I + 1), TEXT("Löschen"), [C, I] { C->Loesche(I); }); }, 2, 15)]; if (!Q.bKaputt) H->AddSlot().AutoWidth().VAlign(VAlign_Center)[Knopf(Q.bDa ? TEXT("Weiterbauen") : TEXT("Neu anfangen"), [C, I] { C->Starte(I); }, 1, 15)];
		V->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(SBorder).BorderImage(&St().Karte).Padding(FMargin(20, 16))[H]];
	}
	V->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 6, 0, 0)[Knopf(TEXT("Zurück"), [C] { C->Zurueck(); }, 0, 16)]; return Blatt(C->bHosten ? TEXT("Welche Baustelle öffnest du?") : TEXT("Spielstände"), V, 860);
}
TSharedRef<SWidget> SKzUI::Wahl(const FString& T, TFunction<FString()> W, TFunction<void(int32)> F)
{
	return SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Txt(T, 15)] + SHorizontalBox::Slot().AutoWidth()[Knopf(TEXT("‹"), [F] { F(-1); }, 0, 15)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(210).HAlign(HAlign_Center)[Txt(Dyn(W), 15, TEXT("Bold"))]] + SHorizontalBox::Slot().AutoWidth()[Knopf(TEXT("›"), [F] { F(1); }, 0, 15)];
}
TSharedRef<SWidget> SKzUI::Regler(const FString& T, float* W) { return SNew(SBox).HeightOverride(42)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Txt(T, 15)] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(250)[SNew(SSlider).Style(&St().Schieber).IsFocusable(false).Value_Lambda([W] { return *W; }).OnValueChanged_Lambda([W](float V) { *W = V; })]] + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(66).HAlign(HAlign_Right)[Txt(Dyn([W] { return FString::Printf(TEXT("%d %%"), FMath::RoundToInt(*W * 100)); }), 15, TEXT("Bold"))]]]; }
TSharedRef<SWidget> SKzUI::Einstellungen()
{
	auto C = P; UGameUserSettings* G = GEngine->GetGameUserSettings(); TSharedRef<SVerticalBox> L = SNew(SVerticalBox), R = SNew(SVerticalBox); auto Kopf = [](TSharedRef<SVerticalBox> V, const TCHAR* T, float O = 0) { V->AddSlot().AutoHeight().Padding(0, O, 0, 8)[Txt(FString(T), 17, TEXT("Black"), Rost)]; }; auto Z = [](TSharedRef<SVerticalBox> V, TSharedRef<SWidget> W) { V->AddSlot().AutoHeight().Padding(0, 0, 0, 7)[W]; }; auto Ja = [](bool b) { return FString(b ? TEXT("An") : TEXT("Aus")); };
	Kopf(L, TEXT("Grafik"));
	Z(L, Wahl(TEXT("Anzeige"), [G] { const EWindowMode::Type M = G->GetFullscreenMode(); return FString(M == EWindowMode::Fullscreen ? TEXT("Vollbild") : M == EWindowMode::WindowedFullscreen ? TEXT("Randlos") : TEXT("Fenster")); }, [G](int32 D) { const int32 M = ((int32)G->GetFullscreenMode() + D + 3) % 3; G->SetFullscreenMode((EWindowMode::Type)M); if (M == 1) G->SetScreenResolution(G->GetDesktopResolution()); else if (M == 2 && G->GetScreenResolution() == G->GetDesktopResolution()) G->SetScreenResolution(G->GetDesktopResolution() * 3 / 4); G->ApplySettings(false); }));
	Z(L, Wahl(TEXT("Auflösung"), [G] { const FIntPoint A = G->GetScreenResolution(); return FString::Printf(TEXT("%d x %d"), A.X, A.Y); }, [G](int32 D) { TArray<FIntPoint> A; UKismetSystemLibrary::GetSupportedFullscreenResolutions(A); if (!A.Num() || G->GetFullscreenMode() == EWindowMode::WindowedFullscreen) return; int32 I = A.IndexOfByKey(G->GetScreenResolution()); I = I < 0 ? A.Num() - 1 : FMath::Clamp(I + D, 0, A.Num() - 1); G->SetScreenResolution(A[I]); G->ApplySettings(false); }));
	Z(L, Wahl(TEXT("Qualität"), [G] { static const TCHAR* N[] = { TEXT("Niedrig"), TEXT("Mittel"), TEXT("Hoch"), TEXT("Sehr hoch"), TEXT("Maximal") }; const int32 Q = G->GetOverallScalabilityLevel(); return FString(Q >= 0 && Q < 5 ? N[Q] : TEXT("Eigene")); }, [G](int32 D) { const int32 Q = G->GetOverallScalabilityLevel(); G->SetOverallScalabilityLevel(FMath::Clamp((Q < 0 ? 3 : Q) + D, 0, 4)); G->ApplySettings(false); }));
	Z(L, Wahl(TEXT("Bilder pro Sekunde"), [G] { const int32 F = (int32)G->GetFrameRateLimit(); return F ? FString::Printf(TEXT("höchstens %d"), F) : FString(TEXT("Unbegrenzt")); }, [G](int32 D) { static const int32 F[] = { 30, 60, 90, 120, 144, 165, 240, 0 }; int32 I = 0; while (I < 7 && F[I] != (int32)G->GetFrameRateLimit()) ++I; G->SetFrameRateLimit((float)F[(I + D + 8) % 8]); G->ApplySettings(false); }));
	Z(L, Wahl(TEXT("VSync"), [G, Ja] { return Ja(G->IsVSyncEnabled()); }, [G](int32) { G->SetVSyncEnabled(!G->IsVSyncEnabled()); G->ApplySettings(false); })); Z(L, Wahl(TEXT("Größe der Oberfläche"), [C] { return FString::Printf(TEXT("%d %%"), FMath::RoundToInt(C->O.Skala * 100)); }, [C](int32 D) { C->O.Skala = FMath::Clamp(FMath::RoundToFloat(C->O.Skala * 10 + D) / 10, .7f, 1.4f); }));
	Kopf(R, TEXT("Ton")); Z(R, Regler(TEXT("Gesamt"), &C->O.Gesamt)); Z(R, Regler(TEXT("Effekte"), &C->O.Effekte)); Z(R, Regler(TEXT("Musik"), &C->O.Musik)); Z(R, Wahl(TEXT("Stumm im Hintergrund"), [C, Ja] { return Ja(C->O.bStumm); }, [C](int32) { C->O.bStumm = !C->O.bStumm; }));
	Kopf(R, TEXT("Spiel"), 12); Z(R, Wahl(TEXT("Sprache"), [C] { return FString(Kz::bEnglisch ? TEXT("English") : TEXT("Deutsch")); }, [C](int32) { C->Sprache(Kz::bEnglisch ? 0 : 1); })); Z(R, Wahl(TEXT("Automatisch speichern"), [C] { return FString::Printf(TEXT("alle %d s"), C->O.Sichern); }, [C](int32 D) { static const int32 F[] = { 15, 30, 60, 120 }; int32 I = 0; while (I < 3 && F[I] < C->O.Sichern) ++I; C->O.Sichern = F[FMath::Clamp(I + D, 0, 3)]; }));
	auto Um = [C](bool FKzOptionen::* F) { return [C, F](int32) { C->O.*F = !(C->O.*F); C->OptionenAnwenden(); }; }; Z(R, Wahl(TEXT("Tempo beim Umsehen"), [C] { return FString::Printf(TEXT("%d %%"), FMath::RoundToInt(C->O.Maus * 100)); }, [C](int32 D) { C->O.Maus = FMath::Clamp(FMath::RoundToFloat(C->O.Maus * 10 + D) / 10, .2f, 3.f); })); Z(L, Wahl(TEXT("Sichtfeld"), [C] { return FString::Printf(TEXT("%d Grad"), FMath::RoundToInt(C->O.Sicht)); }, [C](int32 D) { C->O.Sicht = FMath::Clamp(C->O.Sicht + D * 5, 60.f, 110.f); C->OptionenAnwenden(); })); Z(R, Wahl(TEXT("Kamera wackelt"), [C, Ja] { return Ja(C->O.bWackeln); }, Um(&FKzOptionen::bWackeln))); Z(R, Wahl(TEXT("Große Zahlen"), [C] { return FString(C->O.bWiss ? TEXT("1,50e9") : TEXT("1,50 Mrd")); }, Um(&FKzOptionen::bWiss)));
	return Blatt(TEXT("Einstellungen"), SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 28, 0)[L] + SHorizontalBox::Slot().FillWidth(1).Padding(28, 0, 0, 0)[R]] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 16, 0, 0)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Knopf(TEXT("Zurück"), [C] { C->Zurueck(); }, 1, 16)] + SHorizontalBox::Slot().AutoWidth().Padding(12, 0, 0, 0)[Knopf(TEXT("Tasten belegen"), [C] { C->Geh(EKzSchirm::Tasten); }, 0, 16)]], 1280);
}
TSharedRef<SWidget> SKzUI::TastenBlatt()
{
	auto C = P; static const TCHAR* N[FKzOptionen::KZahl] = { TEXT("Vorwärts"), TEXT("Nach links"), TEXT("Rückwärts"), TEXT("Nach rechts"), TEXT("Rennen, Haken senken"), TEXT("Springen, bremsen, Haken heben"), TEXT("Arbeiten, benutzen"), TEXT("Ausbauen, aussteigen"), TEXT("Baumodus"), TEXT("Bauplan bauen"), TEXT("Werkstück, Farbe wechseln"), TEXT("Ansicht wechseln"), TEXT("Abbauen (halten)"), TEXT("Tafel öffnen"), TEXT("Nächster Turm") };
	TSharedRef<SVerticalBox> L = SNew(SVerticalBox), R = SNew(SVerticalBox); for (int32 I = 0; I < FKzOptionen::KZahl; ++I) (I < 8 ? L : R)->AddSlot().AutoHeight().Padding(0, 0, 0, 7)[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Txt(FString(N[I]), 15)] + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(190)[SNew(SButton).ButtonStyle(&St().Ruhig).IsFocusable(false).HAlign(HAlign_Center).ContentPadding(FMargin(12, 9)).OnClicked_Lambda([C, I] { C->Ton((int32)EKzTon::Klick); C->NeueTaste = I; return FReply::Handled(); })[Txt(TAttribute<FText>::CreateLambda([C, I] { return FText::FromString(C->NeueTaste == I ? Kz::Sprich(TEXT("Taste drücken ...")) : AKzSteuerung::KeyName(C->O.Tasten[I])); }), 15, TEXT("Bold"), TAttribute<FSlateColor>::CreateLambda([C, I] { return FSlateColor(C->NeueTaste == I ? Rost : Tinte); }))]]]];
	return Blatt(TEXT("Tasten belegen"), SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, -8, 0, 16)[Txt(FString(TEXT("Klick auf eine Taste und drück dann die neue. Esc bricht ab.")), 14, TEXT("Regular"), Leise)] + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)[Txt(Kz::bEnglisch ? FString(TEXT("Fixed controls: K  Skill tree    L  Headlamp    J  Work light    H  Freight lift")) : FString(TEXT("Fest belegt: K  Skilltree    L  Stirnlampe    J  Arbeitslampe    H  Frachtaufzug")), 14, TEXT("Bold"), Leise)] + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 28, 0)[L] + SHorizontalBox::Slot().FillWidth(1).Padding(28, 0, 0, 0)[R]] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 16, 0, 0)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Knopf(TEXT("Zurück"), [C] { C->Zurueck(); }, 1, 16)] + SHorizontalBox::Slot().AutoWidth().Padding(12, 0, 0, 0)[Knopf(TEXT("Standard wiederherstellen"), [C] { for (int32 I = 0; I < FKzOptionen::KZahl; ++I) C->O.Tasten[I] = FKzOptionen::Standard()[I]; C->NeueTaste = -1; C->TastenBinden(); Kz::SpracheNeu(); C->OptionenSichern(); }, 0, 16)]], 1180);
}
TSharedRef<SWidget> SKzUI::Mehr()
{
	auto C = P; TSharedRef<SVerticalBox> V = SNew(SVerticalBox); auto Kopf = [&](const TCHAR* T, float Ob) { V->AddSlot().AutoHeight().Padding(0, Ob, 0, 6)[Txt(FString(T), 17, TEXT("Black"), Rost)]; }; auto Feld = [](const FString& W, const TCHAR* H, TFunction<void(const FString&)> F) { static const FEditableTextBoxStyle TS = [] { FEditableTextBoxStyle X = FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"); const FLinearColor Rand(.12f, .2f, .3f); const FSlateRoundedBoxBrush N(FLinearColor(.004f, .008f, .02f), 6.f, Rand, 1.5f), Fo(FLinearColor(.006f, .012f, .03f), 6.f, Rost, 2.f); X.SetBackgroundImageNormal(N).SetBackgroundImageHovered(N).SetBackgroundImageFocused(Fo).SetBackgroundImageReadOnly(N).SetForegroundColor(Tinte).SetFocusedForegroundColor(Tinte); return X; }(); return SNew(SEditableTextBox).Style(&TS).Text(FText::FromString(W)).HintText(Fix(H)).Font(Schrift(TEXT("Bold"), 16)).Padding(FMargin(12, 9)).ForegroundColor(Tinte).OnTextChanged_Lambda([F](const FText& T) { F(T.ToString()); }); };
	V->AddSlot().AutoHeight().Padding(0, -8, 0, 10)[Txt(TEXT("Baut den Turm zusammen: bis zu acht Leute, ein Lager, eine Kasse."), 15, TEXT("Regular"), Leise, true)];
	V->AddSlot().AutoHeight()[SNew(SBox).Visibility_Lambda([C] { return C->NetzInfo.IsEmpty() && AKzSteuerung::NetzFehler.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })[Txt(Dyn([C] { return AKzSteuerung::NetzFehler.IsEmpty() ? C->NetzInfo : AKzSteuerung::NetzFehler; }), 15, TEXT("Bold"), FSlateColor(Rost), true)]];
	Kopf(TEXT("Dein Name"), 10); V->AddSlot().AutoHeight()[SNew(SBox).WidthOverride(320).HAlign(HAlign_Left)[SNew(SBox).WidthOverride(320)[Feld(C->O.Name, TEXT("Name"), [C](const FString& T) { FString N = T.Left(16).TrimStartAndEnd(); if (!N.IsEmpty()) C->O.Name = N; })]]];
	Kopf(TEXT("Deine Baustelle für Freunde öffnen"), 18); V->AddSlot().AutoHeight().HAlign(HAlign_Left)[Knopf(TEXT("Baustelle aussuchen"), [C] { C->Geh(EKzSchirm::Staende); C->bHosten = true; ++C->UIStand; }, 1, 16)];
	if (FKzOnline::Get().Kann()) { Kopf(TEXT("Mit Code beitreten"), 18); V->AddSlot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Feld(C->CodeFeld, TEXT("Code von deinem Freund, zum Beispiel ABC 234"), [C](const FString& T) { C->CodeFeld = T.Left(12); })] + SHorizontalBox::Slot().AutoWidth().Padding(10, 0, 0, 0)[Knopf(TEXT("Beitreten"), [C] { C->BeitreteCode(FString(C->CodeFeld)); }, 1, 16)]]; }
	Kopf(TEXT("Offene Baustellen in deinem Netzwerk"), 18); for (int32 I = 0; I < 4; ++I) V->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[SNew(SBox).Visibility_Lambda([C, I] { return C->Ruf.Funde.IsValidIndex(I) ? EVisibility::Visible : EVisibility::Collapsed; })[SNew(SButton).ButtonStyle(&St().Zeile).IsFocusable(false).ContentPadding(FMargin(16, 11)).OnClicked_Lambda([C, I] { if (C->Ruf.Funde.IsValidIndex(I)) C->Beitrete(FString(C->Ruf.Funde[I].Adresse)); return FReply::Handled(); })[Txt(Dyn([C, I] { if (!C->Ruf.Funde.IsValidIndex(I)) return FString(); const FKzFund& F = C->Ruf.Funde[I]; return FString::Printf(TEXT("%s: %s, %d von 8 Leuten"), *F.Name, *Kz::TurmName(F.Turm), F.Leute); }), 16, TEXT("Bold"))]]];
	V->AddSlot().AutoHeight()[SNew(SBox).Visibility_Lambda([C] { return C->Ruf.Funde.Num() ? EVisibility::Collapsed : EVisibility::Visible; })[Txt(TEXT("Suche läuft. Bisher ist keine Baustelle offen."), 14, TEXT("Regular"), Leise)]];
	Kopf(TEXT("Mit Adresse beitreten"), 18); V->AddSlot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Feld(C->O.Adresse, TEXT("Adresse des Gastgebers, zum Beispiel 192.168.0.20"), [C](const FString& T) { C->O.Adresse = T.Left(80); })] + SHorizontalBox::Slot().AutoWidth().Padding(10, 0, 0, 0)[Knopf(TEXT("Beitreten"), [C] { C->Beitrete(FString(C->O.Adresse)); }, 1, 16)]];
	V->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[Txt(FKzOnline::Get().Kann() ? TEXT("Übers Internet geht es am einfachsten mit dem Code.") : TEXT("Übers Internet muss der Gastgeber den UDP-Port 7777 im Router freigeben, oder ihr nutzt beide dasselbe VPN."), 13, TEXT("Regular"), Leise, true)];
	V->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 20, 0, 0)[Knopf(TEXT("Zurück"), [C] { C->Zurueck(); }, 0, 16)]; return Blatt(TEXT("Mehrspieler"), V, 760);
}
TSharedRef<SWidget> SKzUI::Pause()
{
	auto C = P; TSharedRef<SVerticalBox> V = SNew(SVerticalBox); auto K = [&](const TCHAR* T, TFunction<void()> F, int32 A = 0) { V->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[Knopf(T, F, A, 18)]; };
	V->AddSlot().AutoHeight().Padding(0, -10, 0, 18)[Txt(C->Gast() ? FString(TEXT("Du bist zu Gast. Die Baustelle läuft weiter, gespeichert wird beim Gastgeber.")) : C->Offen() && !FKzOnline::Get().MeinCode().IsEmpty() ? TEXT("Die Baustelle ist offen und läuft weiter. Code für deine Freunde: ") + FKzOnline::Schoen(FKzOnline::Get().MeinCode()) : C->Offen() ? TEXT("Die Baustelle ist offen und läuft weiter. Deine Adresse im Netzwerk: ") + FKzRuf::EigeneAdresse() : FString(TEXT("Die Baustelle steht still. Dein Stand ist gespeichert.")), 14, TEXT("Regular"), Leise, true)]; K(TEXT("Weiterbauen"), [C] { C->Geh(EKzSchirm::Spiel); }, 1); if(C->InMine()&&!C->bFahrt&&!C->bSeil&&C->AutoT<0)K(TEXT("Feststecken lösen"),[C]{C->MineBefreien();}); if (C->Offen() && !FKzOnline::Get().MeinCode().IsEmpty()) K(TEXT("Code kopieren"), [C] { FPlatformApplicationMisc::ClipboardCopy(*FKzOnline::Get().MeinCode()); C->Geh(EKzSchirm::Spiel); C->Melde(TEXT("Code kopiert"), TEXT("Füge ihn in eine Nachricht an deinen Freund ein."), 5); }); if (!C->Gast() && !C->Offen()) K(TEXT("Für Freunde öffnen"), [C] { C->Geh(EKzSchirm::Spiel); C->Oeffnen(); }); if (C->S.Tut == 1 && !C->Gast()) K(TEXT("Tutorial beenden"), [C] { C->S.Tut = 0; C->Geh(EKzSchirm::Spiel); }); K(TEXT("Einstellungen"), [C] { C->Geh(EKzSchirm::Einstellungen); }); K(TEXT("Zum Hauptbildschirm"), [C] { C->ZumHaupt(); }); K(TEXT("Spiel beenden"), [C] { C->Beenden(); }); return Blatt(TEXT("Pause"), V, 440);
}
TSharedRef<SWidget> SKzUI::Ueber()
{
	auto C = P; TSharedRef<SVerticalBox> V = SNew(SVerticalBox); auto A = [&](const TCHAR* K, const TCHAR* T) { V->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Txt(FString(K), 16, TEXT("Black"), Rost)] + SVerticalBox::Slot().AutoHeight()[Txt(FString(T), 15, TEXT("Regular"), Tinte, true)]]; };
	A(TEXT("Von Hand"), TEXT("Du fängst mit nichts an. Steig ins Auto, fahr über die Straße in den Vorort und park neben dem Garten, schaufel im Garten die Erde weg, hack Erz und Kohle heraus, lad alles ein und bring es zur Baustelle. Dann schmilz in der Feldschmiede Eisen und mach an der Werkbank Nieten, Platten und Träger. {R} wechselt dort das Werkstück. {WASD} läuft, {E} oder die linke Maustaste arbeitet, {UM} rennt, {V} wechselt die Ansicht.")); A(TEXT("Montieren"), TEXT("Ein Bauteil braucht 70 Nieten, 2 Platten und 1 Träger. Der echte Eiffelturm hat 18.038 davon, zusammen rund 7.300 Tonnen Eisen. Eingebaut wird am Montageplatz unter dem Bogen."));
	A(TEXT("Eigene Fabrik"), TEXT("Mit {B} stellst du Maschinen dorthin, wo du willst: Hochofen, Nietenpresse, Walzwerk und Trägerwerkstatt. Förderbänder verbinden sie: erst die Maschine anklicken, dann das Ziel. Weichen verteilen ein Band auf mehrere. Verschieben und Abreißen kosten nichts. Später bestellst du Lieferungen, die auf den Rampen am Eingang ankommen. {P} baut das nächste Stück einer Musterfabrik.")); A(TEXT("Ausbauen"), TEXT("Mit {F} an einer Maschine steigt ihre Stufe. Stell dich vor eine Maschine, dann siehst du, was ihr fehlt. Ohne Band füllst und leerst du sie mit {E} von Hand.")); A(TEXT("Karten und goldene Nieten"), TEXT("Jeder fertige Abschnitt schenkt dir eine Karte. Taucht eine goldene Niete auf, lauf hinein oder ziel auf sie und klick.")); A(TEXT("Controller"), TEXT("Linker Stick läuft, rechter Stick schaut. RT arbeitet, X baut aus, B stellt Maschinen auf, A springt, Y öffnet die Tafel, LB und RB wechseln das Werkzeug, Start macht Pause. In Menüs wählst du mit Steuerkreuz und A.")); A(TEXT("Geräte und Kran"), TEXT("Unter {TAB} kaufst du schnellere Bänder, Karren, Sortierer, Schleuder, Drohnen und Strom. Die Großteile entstehen auf dem Bauplatz am Boden. Unten am Kran bringt dich ein Aufzug hoch in die Kabine, dort fährst du den Kran selbst: anhängen, hinaufheben, am leuchtenden Platz absetzen. Sitzt es genau, gibt es doppelten Lohn. Ein Kranführer übernimmt das, wenn du willst.")); A(TEXT("Kraft und Geschwindigkeit"), TEXT("An der Hantelbank wirst du stärker, auf dem Laufband schneller. Beides steht neben dem Eingang der Baustelle.")); A(TEXT("Werkzeug"), TEXT("Der Niethammer gehört dir von Anfang an. Im Skilltree (K) schaltest du bessere Werkzeuge frei. Mit den Zahlentasten oder dem Mausrad wechselst du zwischen deinen freigeschalteten Werkzeugen.")); A(TEXT("Zusammen bauen"), TEXT("Unter Mehrspieler öffnest du deine Baustelle für bis zu sieben Freunde oder trittst einer bei.")); A(TEXT("Paris"), TEXT("Du kannst das Marsfeld, die Straßen, die Pont d’Iéna und den Trocadéro erkunden. Mit dem gelben Aufzug fährst du auf die fertigen Etagen des Turms.")); A(TEXT("Ohne Ende"), TEXT("Steht der Turm, wird der nächste zehnmal so hoch. Ab vier Türmen kannst du eine Weltausstellung eröffnen und mit dauerhaften Verbesserungen neu anfangen."));
	V->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 6, 0, 0)[Knopf(TEXT("Zurück"), [C] { C->Zurueck(); }, 1, 16)]; V->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[Txt(TEXT("Kartendaten: © OpenStreetMap-Mitwirkende, Open Database License (openstreetmap.org/copyright)"), 12, TEXT("Regular"), Leise, true)]; return Blatt(TEXT("So wird gebaut"), V, 900);
}
TSharedRef<SWidget> SKzUI::Frage()
{
	auto C = P; return SNew(SBox).WidthOverride(560)[SNew(SBorder).BorderImage(&St().Blatt).Padding(FMargin(32, 28))[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)[Txt(C->Frage, 17, TEXT("Regular"), Tinte, true)] + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Knopf(C->FrageNein, [C] { C->Antwort(false); }, 0, 16)] + SHorizontalBox::Slot().AutoWidth()[Knopf(C->FrageJa, [C] { C->Antwort(true); }, 1, 16)]]]];
}
