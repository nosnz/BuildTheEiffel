// Interactive, scalable native Slate skill graph for the construction workshop.
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "Layout/SlateRect.h"
class AKzSteuerung;

class SKzSkillTreeUI : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SKzSkillTreeUI) : _C(nullptr) {} SLATE_ARGUMENT(AKzSteuerung*, C) SLATE_ARGUMENT(TFunction<void()>, OnClose) SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(900, 600); }
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override;
	virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent&) override;
	virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent&) override;
	virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override;
	void Fit();
	void Open();
    void SetSection(bool bMine); bool IsMineSection() const { return bMineSection; } int32 SelectedId() const { return Selected; }
private:
	TWeakObjectPtr<AKzSteuerung> P;
	TFunction<void()> Close;
	mutable int32 Selected = INDEX_NONE;
	int32 Hover = INDEX_NONE;
	mutable float Zoom = 0;
	mutable FVector2D Pan = FVector2D::ZeroVector;
	mutable FVector2D LastSize = FVector2D::ZeroVector;
	mutable FSlateRect Board, BackRect, BuyRect, FitRect, PlusRect, MinusRect;
    mutable FSlateRect BranchButtons[6], SectionButtons[2], WorkerButtons[5];
	int32 WorkerFocus=0;
	bool bManage=false; mutable int32 ManageFocus=0; mutable FSlateRect ManageTab; mutable TArray<FSlateRect> ManageRows;
	void ToggleManage(); void ManageAction(int32 Slot);
	void CycleWorker(int32 Slot);
    bool bMineSection=false;
    bool VisibleNode(int32 I) const;
    void ChooseNode();
	mutable TArray<FSlateRect> NodeRects;
	bool bDrag = false;
	FVector2D DragAt = FVector2D::ZeroVector;
	FVector2D CanvasSize() const;
	FVector2D NodePosition(int32 I) const;
	float FitZoom() const;
	void ClampPan() const;
	void Scale(float Factor, const FVector2D& At);
    void FocusBranch(int32 Branch);
	int32 NodeAt(FVector2D At) const;
	void Buy();
	void StepSelection(FVector2D Direction);
};