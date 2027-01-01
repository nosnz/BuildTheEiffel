// Oberflaeche in Slate: Anzeige im Spiel, Werkspalte, Karten, Menues
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
class AKzSteuerung; class SKzSkillTreeUI; class SBox; class SScrollBox; class SWidgetSwitcher;
class SKzUI : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKzUI) : _C(nullptr) {} SLATE_ARGUMENT(AKzSteuerung*, C) SLATE_END_ARGS()
	void Construct(const FArguments& A); virtual void Tick(const FGeometry& G, const double Zeit, const float Dt) override;
	float PanelAnteil() const { return Anteil; } int32 Reiter = 0; void SkillSection(bool bMine); bool SkillIsMine() const; int32 SkillSelection() const; bool ShopRowsHit(const FVector2D& At) const;
private:
	TWeakObjectPtr<AKzSteuerung> P; TSharedPtr<SBox> Menue, Spalte, Karten; FString StandA, StandK; float Anteil = 0; TSharedPtr<SKzSkillTreeUI> SkillPanel; bool bSkillWasOpen = false;
	TSharedRef<SWidget> Anzeige(); TSharedRef<SWidget> Hand(); TSharedRef<SWidget> BaueSpalte(); TSharedRef<SWidget> BaueKarten(); TSharedRef<SWidget> BaueMenue(); TSharedRef<SWidget> Haupt(); TSharedRef<SWidget> Staende(); TSharedRef<SWidget> Einstellungen(); TSharedRef<SWidget> TastenBlatt(); TSharedRef<SWidget> Pause(); TSharedRef<SWidget> Mehr(); TSharedRef<SWidget> Ueber(); TSharedRef<SWidget> Frage();
	TSharedRef<SWidget> Knopf(const FString& T, TFunction<void()> F, int32 Art = 0, float Gr = 18, float Breite = 0); TSharedRef<SWidget> Blatt(const FString& Titel, TSharedRef<SWidget> Inhalt, float Breite); TSharedRef<SWidget> Wahl(const FString& T, TFunction<FString()> Wert, TFunction<void(int32)> F); TSharedRef<SWidget> Regler(const FString& T, float* W);
	TSharedRef<SWidget> Bild(class UTexture2D* T, float Gr, bool bDunkel = false); TMap<UTexture2D*, TSharedPtr<struct FSlateBrush>> Pinsel;
};
