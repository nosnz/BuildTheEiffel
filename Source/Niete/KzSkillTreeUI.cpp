#include "KzSkillTreeUI.h"
#include "KzSkillTree.h"
#include "KzSpiel.h"
#include "KzSprache.h"
#include "KzKlang.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "Rendering/SlateResourceHandle.h"
#include "Layout/Clipping.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include <initializer_list>

namespace
{
	const FVector2D NodeSize(100.f,100.f);
	
	FString Tr(const TCHAR* D, const TCHAR* E) { return Kz::bEnglisch ? FString(E) : FString(D); }
	FLinearColor HexColor(const TCHAR* Hex, float A = 1.f) { FLinearColor C(FColor::FromHex(Hex)); C.A = A; return C; }
	const FLinearColor Paper = HexColor(TEXT("F4EAD7")), Quiet = HexColor(TEXT("9BAFBF")), Gold = HexColor(TEXT("E8C06F")), Green = HexColor(TEXT("83D4A8")), Muted = HexColor(TEXT("687A8E")), Blue = HexColor(TEXT("6FC8E7"));
	const FLinearColor BranchColors[] = { HexColor(TEXT("FFAC68")), HexColor(TEXT("EBC366")), HexColor(TEXT("55DFD1")), HexColor(TEXT("71B8FF")), HexColor(TEXT("D09AFF")), HexColor(TEXT("92D97C")) };
	FString BranchName(int32 I)
	{
		switch (I) { case 0: return Tr(TEXT("WERKZEUGE"), TEXT("TOOLS")); case 1: return Tr(TEXT("BERGBAU"), TEXT("MINING")); case 2: return Tr(TEXT("LOGISTIK"), TEXT("LOGISTICS")); case 3: return Tr(TEXT("TRAINING"), TEXT("TRAINING")); case 4: return Tr(TEXT("FERTIGUNG"), TEXT("PRODUCTION")); case 5: return Tr(TEXT("UNTERNEHMEN"), TEXT("ENTERPRISE")); default: return Tr(TEXT("FORTSCHRITT"), TEXT("PROGRESSION")); }
	}
	FString BranchSymbol(int32 I)
	{
		switch (I) { case 0: return TEXT("01"); case 1: return TEXT("02"); case 2: return TEXT("03"); case 3: return TEXT("04"); case 4: return TEXT("05"); case 5: return TEXT("06"); default: return TEXT("--"); }
	}
	FLinearColor Accent(int32 B) { return BranchColors[FMath::Clamp(B, 0, static_cast<int32>(UE_ARRAY_COUNT(BranchColors))-1)]; }
	// Mine keeps its one real gameplay branch, while four visual families distinguish its forks.
    FLinearColor NodeAccent(int32 I){using namespace Kz;if(!Skills.IsValidIndex(I))return Gold;if(Skills[I].Zweig!=1)return Accent(Skills[I].Zweig);switch(I){case SKShovel:case SKShovelRadius:case SKShovelSpeed:return Accent(1);case SKPick:case SKOre:case SKMine:return Accent(0);case SKHeadlamp:case SKLamp:return Accent(2);default:return Accent(4);}}
    FSlateFontInfo GraphFont(float Size, const TCHAR* Weight)
	{
		static const TSharedRef<FStandaloneCompositeFont> Font = [] {
			TSharedRef<FStandaloneCompositeFont> F = MakeShared<FStandaloneCompositeFont>();
			const FString P = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Schrift/BarlowSemiCondensed-"));
			F->DefaultTypeface.AppendFont(TEXT("Regular"), P + TEXT("Medium.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad).AppendFont(TEXT("Bold"), P + TEXT("SemiBold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad).AppendFont(TEXT("Black"), P + TEXT("ExtraBold.ttf"), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
			return F;
		}();
		return FSlateFontInfo(Font, FMath::Max(8, FMath::RoundToInt(Size * 1.08f)), FName(Weight));
	}
	bool Inside(const FSlateRect& R, const FVector2D& P) { return P.X >= R.Left && P.X <= R.Right && P.Y >= R.Top && P.Y <= R.Bottom; }
	FSlateRect SkillRect(FVector2D O, FVector2D Sz) { return FSlateRect(O.X, O.Y, O.X+Sz.X, O.Y+Sz.Y); }
	FVector2D Size(const FSlateRect& R) { return FVector2D(FMath::Max(0.f,R.Right-R.Left), FMath::Max(0.f,R.Bottom-R.Top)); }
	FVector2D Corner(const FSlateRect& R) { return FVector2D(R.Left,R.Top); }
	FVector2D HexCenter(const FSlateRect& R) { return Corner(R)+Size(R)*.5; }
	bool MajorNode(int32 I)
    {
        using namespace Kz;
        return I==SKTool0||I==SKTool3||I==SKTool6||I==SKShovel||I==SKMine||I==SKLift||I==SKMineWorkers||I==SKMineBlast||I==SKMineHaul||I==SKBag||I==SKTrailer||I==SKCarry||I==SKStrength||I==SKSpeed||I==SKTrainingMaster||I==SKBelt||I==SKCrane||I==SKIndustry||I==SKCraft||I==SKWarehouse||I==SKMaster;
    }
    double NodeRadius(int32 I){return MajorNode(I)?48.:37.;}
    bool InNode(const FSlateRect& R,FVector2D P,int32 I)
    {
        const FVector2D H=Size(R)*.5,Q=P-HexCenter(R);if(H.X<=0||H.Y<=0)return false;
        return MajorNode(I)?FMath::Abs(Q.X)/H.X+FMath::Abs(Q.Y)/H.Y<=1.09:Q.SizeSquared()<=H.X*H.X*1.12;
    }
    // Position each skill in an authored, branch-aware graph. These are display coordinates only;
    // the game's enum IDs, prices and prerequisite arrays remain the source of truth.
    FVector2D LayoutPoint(int32 I)
    {
        using namespace Kz;
        static const FVector2D Points[Kz::SkillCount]={
            // Tools: ascending left/up with two true side-forks.
            {700,385},{555,385},{425,270},{295,270},{295,140},{160,140},{75,65},
            // Mine: equipment trunk, illumination fork, extraction and automation converge.
            {505,475},{680,330},{680,620},{855,620},{1050,545},{855,260},{1235,300},
            // Logistics: outwards toward left/lower edge.
            {690,620},{540,700},{410,600},{410,805},{275,805},{145,805},{75,930},
            // Training: two parallel ladders and shared mastery.
            {820,660},{940,660},{820,790},{940,790},{820,905},{940,905},{880,1030},
            // Production: ascending right/up with patent side-fork.
            {1060,385},{1205,385},{1335,270},{1465,270},{1465,140},{1600,140},{1685,65},
            // Enterprise: right/down with a real cross-branch final requirement.
            {1060,620},{1205,620},{1335,735},{1465,735},{1465,865},{1600,865},{1685,995},
            // Legacy upgrades, deliberately branching rather than flattening the tree.
            {700,220},{1060,220},{1205,805},{555,535},{1205,950},{690,805},
            // Mine automation and shovel improvements.
            {1050,260},{1390,170},{1390,560},{325,275},{325,675}
        };
        static_assert(UE_ARRAY_COUNT(Points)==Kz::SkillCount,"Layout needs every persistent skill ID");
        return Kz::Skills.IsValidIndex(I)?Points[I]:FVector2D::ZeroVector;
    }
    FVector2D HubPosition(bool bMine){return bMine?FVector2D(155,475):FVector2D(880,475);}
    FString StateText(const FKzStand& S, int32 I)
	{
		const int32 L = S.SkillLevel(I), M = S.SkillMax(I); if (L >= M && M > 0) return Tr(TEXT("FREIGESCHALTET"), TEXT("UNLOCKED"));
		if (!S.SkillFrei(I)) return Tr(TEXT("GESPERRT"), TEXT("LOCKED"));
		if (S.SkillTraining(I)) return Tr(TEXT("TRAINIEREN"), TEXT("TRAIN"));
		return S.SkillKaufbar(I) ? Tr(TEXT("VERFÜGBAR"), TEXT("AVAILABLE")) : Tr(TEXT("NICHT GENUG FRANCS"), TEXT("INSUFFICIENT FUNDS"));
	}
	FLinearColor StateColor(const FKzStand& S, int32 I)
	{
		const int32 L = S.SkillLevel(I); if (L > 0 && L >= S.SkillMax(I)) return Green;
		if (!S.SkillFrei(I)) return Muted; if (S.SkillTraining(I)) return Blue;
		return S.SkillKaufbar(I) ? Gold : Quiet;
	}
	FString NodeText(const TCHAR* T) { return Kz::Sprich(FString(T)); }
	struct FGraphPaint
	{
		const FGeometry& G; FSlateWindowElementList& Out; int32 L;
		const TSharedRef<FSlateFontMeasure> Measure;
		FGraphPaint(const FGeometry& Geo, FSlateWindowElementList& O, int32 Layer) : G(Geo), Out(O), L(Layer), Measure(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()) {}
		void Box(FVector2D O, FVector2D Sz, FLinearColor Col, int32 Layer=0) const
		{
			if (Sz.X <= 0 || Sz.Y <= 0) return;
			FSlateDrawElement::MakeBox(Out,L+Layer,G.ToPaintGeometry(Sz,FSlateLayoutTransform(O)),FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),ESlateDrawEffect::None,Col);
		}
		void Shape(FVector2D C,double R,bool bDiamond,FLinearColor Fill,FLinearColor Stroke,float W,int32 Layer) const
        {
            const int32 Count=bDiamond?4:32; TArray<FVector2D> P; P.Reserve(Count+1);
            TArray<FSlateVertex> V; V.Reserve(Count+1); TArray<SlateIndex> Indices;
            V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),FVector2f(C),FVector2f(.5f,.5f),Fill.ToFColor(true)));
            for(int32 I=0;I<Count;++I){const double A=-PI*.5+2.*PI*I/Count;const FVector2D Q=C+FVector2D(FMath::Cos(A),FMath::Sin(A))*R;P.Add(Q);V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),FVector2f(Q),FVector2f(.5f,.5f),Fill.ToFColor(true)));Indices.Add(0);Indices.Add(I+1);Indices.Add((I+1)%Count+1);}
            const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")));
            FSlateDrawElement::MakeCustomVerts(Out,L+Layer,Handle,V,Indices,nullptr,0,0);
            const FVector2D FirstPoint=P[0]; P.Add(FirstPoint); Path(P,Stroke,W,Layer+1);
        }
        void Path(const TArray<FVector2D>& P,FLinearColor Col,float W,int32 Layer) const
        {
            TArray<FVector2f> A;for(const FVector2D& Q:P)A.Add(FVector2f(Q));FSlateDrawElement::MakeLines(Out,L+Layer,G.ToPaintGeometry(),MoveTemp(A),ESlateDrawEffect::None,Col,true,W);
        }
        // Native vector icons: deliberately simple silhouettes that remain recognisable at overview scale.
        void Icon(int32 I,FVector2D C,double R,FLinearColor Col,int32 Layer) const
        {
            using namespace Kz;auto S=[&](std::initializer_list<FVector2D> P){TArray<FVector2D> A;for(const FVector2D& Q:P)A.Add(C+Q*R);Path(A,Col,FMath::Clamp(static_cast<float>(R*.105),1.25f,3.8f),Layer);};
            switch(I){
            case SKTool0:case SKTool1:case SKTool6:case SKVerbHand:
                S({{-.65,-.42},{-.10,-.72},{.52,-.12},{.28,.13},{-.31,-.42},{-.65,-.42}});S({{.06,-.12},{-.49,.57},{-.29,.72},{.32,.03}});break;
            case SKTool2: S({{-.72,.58},{-.16,-.03},{-.30,-.45},{-.13,-.72},{.10,-.37},{.32,-.72},{.48,-.44},{.18,.05},{.74,.61}});S({{-.18,-.03},{.18,.05}});break;
            case SKTool3:case SKMotor: S({{-.66,.55},{-.45,.74},{.23,.04},{.57,-.03},{.75,-.39},{.43,-.29},{.28,-.43},{.37,-.74},{.02,-.58},{-.04,-.26},{-.66,.55}});break;
            case SKTool4:case SKPick:case SKMineWorkers: S({{-.65,-.44},{-.25,-.68},{.28,-.61},{.68,-.30},{.18,-.44},{-.10,-.43},{-.65,-.44}});S({{.07,-.47},{-.38,.66},{-.16,.73},{.29,-.40}});break;
            case SKTool5:case SKMineBlast: S({{0,.70},{-.54,.30},{-.42,-.19},{-.20,.02},{.02,-.72},{.55,-.06},{.44,.37},{0,.70}});S({{-.10,.54},{.13,.14},{.32,.47}});break;
            case SKShovel:case SKShovelRadius:case SKShovelSpeed: S({{-.49,-.71},{-.21,-.51},{.20,.12},{.48,.06},{.68,.37},{.39,.70},{.13,.75},{-.10,.32},{.04,.19},{-.38,-.44},{-.62,-.54},{-.49,-.71}});break;
            case SKHeadlamp:case SKLamp: S({{-.45,.21},{-.56,-.27},{-.30,-.58},{.30,-.58},{.56,-.27},{.45,.21},{-.45,.21}});S({{-.35,.4},{.35,.4},{.18,.67},{-.18,.67},{-.35,.4}});S({{-.77,-.50},{-.96,-.66}});S({{.77,-.50},{.96,-.66}});break;
            case SKLift:case SKMineHaul: S({{-.56,-.48},{.56,-.48},{.56,.60},{-.56,.60},{-.56,-.48}});S({{-.57,.10},{.57,.10}});S({{0,-.8},{0,.25}});S({{-.25,-.52},{0,-.8},{.25,-.52}});break;
            case SKBag:case SKCarry: S({{-.51,-.23},{-.35,-.53},{.35,-.53},{.51,-.23},{.59,.66},{-.59,.66},{-.51,-.23}});S({{-.31,-.56},{-.24,-.76},{.24,-.76},{.31,-.56}});S({{-.39,.12},{.39,.12},{.37,.46},{-.37,.46},{-.39,.12}});break;
            case SKVan:case SKTrailer:case SKCart:case SKTransport: S({{-.76,.37},{-.76,-.34},{.20,-.34},{.54,-.06},{.76,.08},{.76,.37},{-.76,.37}});S({{.14,-.34},{.14,.02},{.54,.02}});S({{-.55,.37},{-.55,.59},{-.27,.59},{-.27,.37}});S({{.35,.37},{.35,.59},{.63,.59},{.63,.37}});break;
            case SKStrength:case SKStrength5:case SKStrength15: S({{-.84,-.24},{-.58,-.24},{-.58,.24},{-.84,.24},{-.84,-.24}});S({{-.57,0},{.57,0}});S({{.58,-.24},{.84,-.24},{.84,.24},{.58,.24},{.58,-.24}});S({{-.55,-.4},{-.55,.4}});S({{.55,-.4},{.55,.4}});break;
            case SKSpeed:case SKSpeed5:case SKSpeed15:case SKVerbTempo:case SKVerbSchwung:case SKPower: S({{.19,-.80},{-.54,.07},{-.03,.07},{-.25,.79},{.68,-.20},{.17,-.20},{.19,-.80}});break;
            case SKBelt:case SKSort:case SKStorage:case SKWarehouse: S({{-.72,-.43},{.72,-.43},{.72,.43},{-.72,.43},{-.72,-.43}});S({{-.72,0},{.72,0}});S({{-.32,-.43},{-.32,.43}});S({{.32,-.43},{.32,.43}});break;
            case SKSling:case SKCrane: S({{-.6,.75},{-.6,-.65},{.74,-.65},{.74,-.40},{-.60,-.40}});S({{.34,-.40},{.34,.23},{.14,.45},{.14,.60},{.36,.74},{.55,.59}});S({{-.85,.75},{-.32,.75}});break;
            case SKDrone: S({{-.78,-.60},{-.35,-.30},{.35,.30},{.78,.60}});S({{.78,-.60},{.35,-.30},{-.35,.30},{-.78,.60}});S({{-.34,-.22},{.34,-.22},{.34,.22},{-.34,.22},{-.34,-.22}});break;
            case SKContract:case SKVerbLohn:case SKVerbPatent: S({{-.50,-.73},{.30,-.73},{.55,-.45},{.55,.73},{-.50,.73},{-.50,-.73}});S({{.30,-.73},{.30,-.45},{.55,-.45}});S({{-.30,-.19},{.30,-.19}});S({{-.30,.15},{.30,.15}});S({{-.30,.48},{.15,.48}});break;
            case SKIndustry:case SKProduction: S({{-.75,.65},{-.75,-.20},{-.18,-.55},{-.18,-.13},{.41,-.49},{.41,-.06},{.71,-.06},{.71,.65},{-.75,.65}});S({{-.45,.20},{-.45,.46}});S({{0,.20},{0,.46}});S({{.45,.20},{.45,.46}});break;
            case SKOre:case SKMine:case SKGold:case SKVerbGold: S({{-.74,-.15},{-.35,-.61},{.37,-.61},{.76,-.15},{0,.74},{-.74,-.15}});S({{-.74,-.15},{.76,-.15}});S({{-.35,-.61},{0,.74},{.37,-.61}});break;
            default: S({{0,-.8},{.24,-.25},{.79,-.23},{.36,.14},{.51,.72},{0,.38},{-.51,.72},{-.36,.14},{-.79,-.23},{-.24,-.25},{0,-.8}});break;
            }
        }
        void Border(const FSlateRect& R, FLinearColor Line, FLinearColor Fill, float W=1, int32 Layer=0) const
		{
			Box(Corner(R),Size(R),Line,Layer); Box(Corner(R)+FVector2D(W,W),Size(R)-FVector2D(2*W,2*W),Fill,Layer+1);
		}
		void Line(std::initializer_list<FVector2D> P, FLinearColor Col, float W=1, int32 Layer=0) const
		{
			TArray<FVector2f> A; for (const FVector2D& V : P) A.Add(FVector2f(V));
			FSlateDrawElement::MakeLines(Out,L+Layer,G.ToPaintGeometry(),MoveTemp(A),ESlateDrawEffect::None,Col,true,W);
		}
		FString Shorten(FString S, const FSlateFontInfo& F, float Max) const
		{
			if (Max <= 0) return FString(); if (Measure->Measure(S,F).X <= Max) return S;
			while (!S.IsEmpty() && Measure->Measure(S+TEXT("…"),F).X > Max) S.LeftChopInline(1);
			return S + TEXT("…");
		}
		float Text(FString S, FVector2D O, float Pt, FLinearColor Col, const TCHAR* Weight=TEXT("Regular"), float Max=9999.f, bool bRight=false, bool bCenter=false, int32 Layer=0) const
		{
			const FSlateFontInfo F = GraphFont(Pt,Weight); S=Shorten(S,F,Max); const FVector2D Sz(Measure->Measure(S,F));
			if (bRight) O.X -= Sz.X; else if (bCenter) O.X -= Sz.X*.5;
			FSlateDrawElement::MakeText(Out,L+Layer,G.ToPaintGeometry(Sz,FSlateLayoutTransform(O)),S,F,ESlateDrawEffect::None,Col); return Sz.Y;
		}
        // Numeric labels represent exact amounts, not prose. Never shorten them.
        float TextFit(const FString& S, FVector2D O, float Pt, FLinearColor Col, const TCHAR* Weight, float Max, bool bRight=false, bool bCenter=false, int32 Layer=0) const
        {
            const FSlateFontInfo F=GraphFont(Pt,Weight);
            const FVector2D Sz(Measure->Measure(S,F));
            const float Scale=FMath::Min(1.f, Max / FMath::Max(1.f,static_cast<float>(Sz.X)));
            if(bRight)O.X-=Sz.X*Scale; else if(bCenter)O.X-=Sz.X*Scale*.5;
            FSlateDrawElement::MakeText(Out,L+Layer,G.ToPaintGeometry(Sz,FSlateLayoutTransform(Scale,O)),S,F,ESlateDrawEffect::None,Col);
            return Sz.Y*Scale;
        }
		float Wrap(const FString& S, FVector2D O, float Pt, FLinearColor Col, float Max, int32 MaxLines, const TCHAR* Weight=TEXT("Regular"), int32 Layer=0) const
		{
			TArray<FString> Words; S.ParseIntoArrayWS(Words); FString Current; TArray<FString> Lines;
			const FSlateFontInfo F=GraphFont(Pt,Weight);
			for (const FString& W : Words) { FString Next=Current.IsEmpty()?W:Current+TEXT(" ")+W; if (!Current.IsEmpty() && Measure->Measure(Next,F).X>Max){Lines.Add(Current); Current=W;} else Current=Next; }
			if (!Current.IsEmpty()) Lines.Add(Current); if (Lines.IsEmpty()) return 0;
			const float Step=FMath::Max(Pt*1.12f,static_cast<float>(Measure->Measure(TEXT("Ag"),F).Y));
			const int32 N=FMath::Min(MaxLines,Lines.Num()); for(int32 I=0;I<N;++I){const FString T=(I==N-1 && Lines.Num()>N)?Lines[I]+TEXT("…"):Lines[I]; Text(T,O+FVector2D(0,I*Step),Pt,Col,Weight,Max,false,false,Layer);}
			return N*Step;
		}
		void Button(const FSlateRect& R, const FString& S, FLinearColor Col, FLinearColor Fill, bool bOn=true, int32 Layer=0) const
		{
			Border(R, Col * FLinearColor(1,1,1,bOn?.85f:.38f),Fill,1,Layer);
			Text(S,FVector2D((R.Left+R.Right)*.5,R.Top+(Size(R).Y-20)*.5),16,bOn?Col:Muted,TEXT("Bold"),Size(R).X-10,false,true,Layer+2);
		}
	};
}

void SKzSkillTreeUI::Construct(const FArguments& Args)
{
	P=Args._C; Close=Args._OnClose; SetCanTick(false); ForceVolatile(true);
}
bool SKzSkillTreeUI::VisibleNode(int32 I) const { return Kz::Skills.IsValidIndex(I)&&(Kz::Skills[I].Zweig==1)==bMineSection; }
void SKzSkillTreeUI::ChooseNode()
{
	if(VisibleNode(Selected))return; Selected=INDEX_NONE; const auto* C=P.Get();
	for(int32 I=0;I<Kz::Skills.Num();++I) if(VisibleNode(I)){if(Selected==INDEX_NONE)Selected=I; if(C&&C->S.SkillKaufbar(I)){Selected=I;break;}}
}
void SKzSkillTreeUI::Open() { bManage=false;ManageFocus=0; if(const auto* C=P.Get()) bMineSection=C->InMine(); ChooseNode(); Zoom=0; Hover=INDEX_NONE; bDrag=false; }
void SKzSkillTreeUI::SetSection(bool bMine) { bManage=false;ManageFocus=0; if(bMineSection!=bMine){bMineSection=bMine; Selected=INDEX_NONE; ChooseNode(); Zoom=0; Hover=INDEX_NONE; bDrag=false;} }
FVector2D SKzSkillTreeUI::CanvasSize() const { return bMineSection?FVector2D(1480,930):FVector2D(1760,1095); }
FVector2D SKzSkillTreeUI::NodePosition(int32 I) const { return LayoutPoint(I)-NodeSize*.5; }
float SKzSkillTreeUI::FitZoom() const
{
	const FVector2D Sz=Size(Board)-FVector2D(26,26), Dim=CanvasSize(); return FMath::Clamp(static_cast<float>(FMath::Min(Sz.X/Dim.X,Sz.Y/Dim.Y)),.12f,1.22f);
}
void SKzSkillTreeUI::ClampPan() const
{
	const FVector2D Sz=Size(Board), C=CanvasSize()*Zoom;
	auto Limit=[](double P0,double S,double N){return N<=S ? (S-N)*.5 : FMath::Clamp(P0,S-N-30.,30.);};
	Pan=FVector2D(Limit(Pan.X,Sz.X,C.X),Limit(Pan.Y,Sz.Y,C.Y));
}
void SKzSkillTreeUI::Fit() { Zoom=FitZoom(); Pan=(Size(Board)-CanvasSize()*Zoom)*.5; ClampPan(); }
void SKzSkillTreeUI::Scale(float Factor,const FVector2D& At)
{
	const float Old=FMath::Max(.01f,Zoom); const FVector2D Origin=Corner(Board); const FVector2D Pivot=(At-Origin-Pan)/Old;
	Zoom=FMath::Clamp(Old*Factor,FMath::Min(.12f,FitZoom()),1.8f); Pan=At-Origin-Pivot*Zoom; ClampPan();
}
void SKzSkillTreeUI::FocusBranch(int32 Branch)
{
	FVector2D Lo(1.e20,1.e20),Hi(-1.e20,-1.e20); int32 First=INDEX_NONE,Available=INDEX_NONE; const auto* C=P.Get();
	for(int32 I=0;I<Kz::Skills.Num();++I) if(VisibleNode(I)&&Kz::Skills[I].Zweig==Branch)
	{
		const FVector2D A=NodePosition(I), B=A+NodeSize; Lo.X=FMath::Min(Lo.X,A.X); Lo.Y=FMath::Min(Lo.Y,A.Y); Hi.X=FMath::Max(Hi.X,B.X); Hi.Y=FMath::Max(Hi.Y,B.Y);
		if(First==INDEX_NONE) First=I; if(Available==INDEX_NONE&&C&&C->S.SkillKaufbar(I)) Available=I;
	}
	if(First==INDEX_NONE)return;
	if(!Kz::Skills.IsValidIndex(Selected)||Kz::Skills[Selected].Zweig!=Branch) Selected=Available!=INDEX_NONE?Available:First;
	const FVector2D View=Size(Board)-FVector2D(72,72), Bounds=Hi-Lo;
	Zoom=FMath::Clamp(static_cast<float>(FMath::Min(View.X/Bounds.X,View.Y/Bounds.Y)),FitZoom(),1.15f);
	Pan=Size(Board)*.5-(Lo+Hi)*.5*Zoom; ClampPan();
}
int32 SKzSkillTreeUI::NodeAt(FVector2D At) const
{
	if(!Inside(Board,At)) return INDEX_NONE; for(int32 I=NodeRects.Num()-1;I>=0;--I) if(VisibleNode(I)&&InNode(NodeRects[I],At,I)) return I; return INDEX_NONE;
}
void SKzSkillTreeUI::CycleWorker(int32 Slot) { if(auto* C=P.Get(); C && Selected==Kz::SKMineWorkers && Slot>=0 && Slot<FMath::Clamp(C->S.SkillLevel(Kz::SKMineWorkers),0,5)){WorkerFocus=Slot; C->MineWorkerMode(Slot,(C->S.MineWorkerModes[Slot]+1)%3);C->Ton((int32)EKzTon::Klick);} }
void SKzSkillTreeUI::ToggleManage(){bManage=!bManage;ManageFocus=0;Hover=INDEX_NONE;bDrag=false;}
void SKzSkillTreeUI::ManageAction(int32 Slot){if(auto* C=P.Get()){if(Slot<0)return;ManageFocus=Slot;if(bMineSection){const int32 Id=Slot+1;if(Id!=C->S.MinePlotActive&&Id<=FMath::Min(C->S.MinePlotCount+1,FKzStand::MinePlotMax))C->MinePlotPick(Id,Id>C->S.MinePlotCount);}else if(Slot==C->S.HandStaffCount&&Slot<FKzStand::HandStaffMax)C->HandStaffHireUI(Slot);else if(Slot<C->S.HandStaffCount)C->HandStaffAssignUI(Slot,C->S.HandStaffNextJob(Slot));}}
void SKzSkillTreeUI::Buy() { if(auto* C=P.Get(); C && VisibleNode(Selected) && C->S.SkillKaufbar(Selected) && !C->S.SkillTraining(Selected)) C->KaufSkill(Selected); }

int32 SKzSkillTreeUI::OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const
{
	const auto* C=P.Get(); if(!C) return L; const FKzStand& S=C->S; const FVector2D Sz=G.GetLocalSize(); if(Sz.X<520 || Sz.Y<300) return L;
	const float DWidth=FMath::Clamp(static_cast<float>(Sz.X*.235),216.f,355.f); const float GraphRight=Sz.X-DWidth-29; Board=FSlateRect(14,bMineSection?106:141,GraphRight,Sz.Y-55);
	FitRect=FSlateRect(14,Sz.Y-45,139,Sz.Y-10); MinusRect=FSlateRect(145,Sz.Y-45,183,Sz.Y-10); PlusRect=FSlateRect(189,Sz.Y-45,227,Sz.Y-10); BackRect=FSlateRect(Sz.X-120,14,Sz.X-14,51);
	if(Zoom<=0 || !LastSize.Equals(Sz,.5)) { Zoom=FitZoom(); FVector2D Focus=CanvasSize()*.5; Pan=Size(Board)*.5-Focus*Zoom; LastSize=Sz; } ClampPan();
	
	FGraphPaint D(G,Out,L);
	D.Box(FVector2D::ZeroVector,Sz,HexColor(TEXT("10161A")),0); D.Box(FVector2D(0,0),FVector2D(Sz.X,3),Gold,1);
	D.Text(Tr(TEXT("WERKSTATT  /  FORTSCHRITT"),TEXT("WORKSHOP  /  PROGRESSION")),FVector2D(15,8),10,Gold,TEXT("Bold"),400,false,false,2);
	D.Text(TEXT("SKILLTREE"),FVector2D(14,22),30,Paper,TEXT("Black"),385,false,false,2);
	
	int32 Bought=0,Total=0; for(int32 I=0;I<Kz::Skills.Num();++I) if(VisibleNode(I)){++Total; if(S.SkillLevel(I)>0) ++Bought;}
	const float MoneyX=Sz.X-136, GaugeX=FMath::Max(340.f,MoneyX-365);
	if(Sz.X>=1050) {
	D.Text(Tr(TEXT("ERWORBEN"),TEXT("ACQUIRED")),FVector2D(GaugeX,11),11,Quiet,TEXT("Bold"),110,false,false,2);
	D.Text(FString::Printf(TEXT("%d / %d"),Bought,Total),FVector2D(GaugeX,27),19,Green,TEXT("Black"),118,false,false,2);
	D.Box(FVector2D(GaugeX,61),FVector2D(104,4),HexColor(TEXT("2A3A4B")),2); D.Box(FVector2D(GaugeX,61),FVector2D(104.f*Bought/FMath::Max(1,Total),4),Green,3); }
	D.Text(Tr(TEXT("VERFÜGBAR"),TEXT("BALANCE")),FVector2D(MoneyX,10),11,Quiet,TEXT("Bold"),130,true,false,2);
	D.TextFit(Kz::Fmt(S.Geld)+TEXT(" Francs"),FVector2D(MoneyX,25),22,Gold,TEXT("Black"),220,true,false,2);
	D.Button(BackRect,Tr(TEXT("ZURÜCK"),TEXT("BACK")),Paper,HexColor(TEXT("203249")),true,2);
	D.Border(Board,HexColor(TEXT("35495D")),HexColor(TEXT("151C22")),1,2);
	// Two distinct skill trees. Baustelle offers five branch jump controls; the mine
	// has its own full overview and a dedicated dependency map.
	const float TabW=FMath::Min(185.f,(GraphRight-34.f)/3.f);
	for(int32 Sect=0;Sect<2;++Sect)
	{
		const float X=14+Sect*(TabW+7); SectionButtons[Sect]=FSlateRect(X,73,X+TabW,100); const bool bActive=(Sect==1)==bMineSection&&!bManage;
		D.Border(SectionButtons[Sect],bActive?Gold:HexColor(TEXT("43576C")),bActive?HexColor(TEXT("354653")):HexColor(TEXT("19283A")),1.5f,3);
		D.Text(Sect==0?Tr(TEXT("BAUSTELLE"),TEXT("CONSTRUCTION")):Tr(TEXT("MINE"),TEXT("MINE")),FVector2D(X+TabW*.5,75),16,bActive?Gold:Quiet,TEXT("Black"),TabW-12,false,true,5);
	}
	const float MgX=14+2*(TabW+7);ManageTab=FSlateRect(MgX,73,MgX+TabW,100);
	D.Border(ManageTab,bManage?Gold:HexColor(TEXT("43576C")),bManage?HexColor(TEXT("354653")):HexColor(TEXT("19283A")),1.5f,3);
	D.Text(bMineSection?(TabW<130?Tr(TEXT("LAND"),TEXT("LAND")):Tr(TEXT("GRUNDSTÜCKE"),TEXT("PLOTS"))):Tr(TEXT("PERSONAL"),TEXT("STAFF")),FVector2D(MgX+TabW*.5,75),15,bManage?Gold:Quiet,TEXT("Black"),TabW-12,false,true,5);
	if(bManage)
	{
		const FSlateRect Pn(14,106,Sz.X-14,Sz.Y-14);D.Border(Pn,HexColor(TEXT("456A73")),HexColor(TEXT("1B252E")),1.5f,6);
		const float W=Size(Pn).X-30,X=Pn.Left+15,Y=Pn.Top+12;
		const FString Title=bMineSection?Tr(TEXT("GRUNDSTÜCKE / MINE"),TEXT("MINING PLOTS")):Tr(TEXT("WERKSTATT / PERSONAL"),TEXT("WORKSHOP STAFF"));
		D.TextFit(Title,FVector2D(X,Y),22,Gold,TEXT("Black"),W,false,false,8);
		const FString Info=bMineSection?Tr(TEXT("Jedes Land hat eigenen Boden, Erz, Lampen und Fracht. Wähle es vor der Abfahrt."),TEXT("Each plot has separate soil, ore, lamps and freight. Select before travelling.")):Tr(TEXT("Mitarbeiter verbrauchen echte Rohstoffe. Klick wechselt den Auftrag; bis zu 3 an der Werkbank / 2 an der Schmiede."),TEXT("Staff use actual materials. Click to change their job; up to 3 per bench / 2 per forge."));
		D.TextFit(Info,FVector2D(X,Y+30),15,Quiet,TEXT("Regular"),W,false,false,8);
		const int32 Count=bMineSection?FMath::Min(S.MinePlotCount+1,FKzStand::MinePlotMax):FMath::Min(S.HandStaffCount+1,FKzStand::HandStaffMax),Cols=bMineSection?2:(Count>8?3:Count>3?2:1),Rows=FMath::Max(1,(Count+Cols-1)/Cols);
		ManageRows.SetNum(Count);ManageFocus=FMath::Clamp(ManageFocus,0,FMath::Max(0,Count-1));
		const float Start=Y+58,CardH=FMath::Clamp(static_cast<float>((Pn.Bottom-35-Start-(Rows-1)*7)/Rows),32.f,80.f),CardW=(W-(Cols-1)*10)/Cols;
		for(int32 J=0;J<Count;++J){const float CX=X+(J%Cols)*(CardW+10),CY=Start+(J/Cols)*(CardH+7);const FSlateRect R(CX,CY,CX+CardW,CY+CardH);ManageRows[J]=R;
			FString A,B,Action;bool Can=true;FLinearColor Col=Paper;
			if(bMineSection){const int32 Id=J+1;const bool Owned=Id<=S.MinePlotCount,Active=Id==S.MinePlotActive;A=Tr(TEXT("Grundstück "),TEXT("Plot "))+FString::FromInt(Id);if(Owned){B=FString::Printf(TEXT("%s  %d%% %s"),Active?*Tr(TEXT("AKTIV"),TEXT("ACTIVE")):*Tr(TEXT("EIGEN"),TEXT("OWNED")),FMath::RoundToInt(S.MinePlotRest(Id)*100),*Tr(TEXT("Vorkommen"),TEXT("deposits")));Action=Active?Tr(TEXT("GEWÄHLT"),TEXT("SELECTED")):Tr(TEXT("WÄHLEN"),TEXT("SELECT"));Can=!Active&&C->MinePlotsCanChange();Col=Active?Green:Paper;}else{B=Tr(TEXT("Neuer Boden, altes Land bleibt"),TEXT("Fresh ground, old plot stays"));Action=Tr(TEXT("Kaufen "),TEXT("Buy "))+Kz::Fmt(S.MinePlotPrice())+TEXT(" F");Can=C->MinePlotsCanChange()&&S.Geld>=S.MinePlotPrice();Col=Gold;}}
			else{A=Tr(TEXT("Mitarbeiter "),TEXT("Worker "))+FString::FromInt(J+1);if(J<S.HandStaffCount){const int32 Job=S.HandStaffJob[J];B=Job==0?Tr(TEXT("Schmiede / Eisen"),TEXT("Forge / Iron")):Job==1?Tr(TEXT("Werkbank / Nieten"),TEXT("Workbench / Rivets")):Job==2?Tr(TEXT("Werkbank / Platten"),TEXT("Workbench / Plates")):Job==3?Tr(TEXT("Werkbank / Träger"),TEXT("Workbench / Beams")):Tr(TEXT("Nicht zugewiesen"),TEXT("Unassigned"));if(Job>=0)B+=FString::Printf(TEXT("  #%d"),S.HandStaffPlace[J]/2+1);Action=S.HandStaffStatus[J]==1?Tr(TEXT("ARBEITET"),TEXT("WORKING")):S.HandStaffStatus[J]==2?Tr(TEXT("MATERIAL FEHLT"),TEXT("NEEDS INPUT")):S.HandStaffStatus[J]==3?Tr(TEXT("LAGER VOLL"),TEXT("STORAGE FULL")):Tr(TEXT("AUFTRAG WÄHLEN"),TEXT("CHOOSE JOB"));Col=S.HandStaffStatus[J]==1?Green:Paper;}else{B=Tr(TEXT("Einstellen und dann zuweisen"),TEXT("Hire, then assign"));Action=Tr(TEXT("Einstellen "),TEXT("Hire "))+Kz::Fmt(S.HandStaffPrice())+TEXT(" F");Can=S.Geld>=S.HandStaffPrice();Col=Gold;}}
			D.Border(R,J==ManageFocus?Gold:HexColor(TEXT("43576C")),Can?HexColor(TEXT("283B4C")):HexColor(TEXT("202B35")),J==ManageFocus?2.f:1.f,9);
			D.TextFit(A,FVector2D(CX+9,CY+4),CardH<45?14:20,Col,TEXT("Bold"),CardW-18,false,false,12);
			if(CardH>=45){D.TextFit(B,FVector2D(CX+9,CY+CardH*.43),15,Quiet,TEXT("Regular"),CardW*.62,false,false,12);D.TextFit(Action,FVector2D(CX+CardW-9,CY+CardH*.43),15,Can?Gold:Muted,TEXT("Bold"),CardW*.37,true,false,12);}else D.TextFit(Action,FVector2D(CX+CardW-9,CY+4),12,Can?Gold:Muted,TEXT("Bold"),CardW*.42,true,false,12);
		}
		FString Hint=bMineSection&&!C->MinePlotsCanChange()?Tr(TEXT("Nur Gastgeber auf der Baustelle; alle Mitspieler müssen dort sein."),TEXT("Host at construction site only; all players must be there.")):Tr(TEXT("Klick / A: wählen   |   M / rechter Stick: zurück zum Skilltree"),TEXT("Click / A: select   |   M / right stick: back to skills"));
		D.TextFit(Hint,FVector2D(X,Pn.Bottom-27),14,Quiet,TEXT("Bold"),W,false,false,12);return L+20;
	}
	if(GraphRight>680)D.Text(bMineSection?Tr(TEXT("ABBAU  /  LICHT  /  AUTOMATISIERUNG"),TEXT("MINING  /  LIGHT  /  AUTOMATION")):Tr(TEXT("WERKSTATT  /  PRODUKTION  /  LOGISTIK"),TEXT("WORKSHOP  /  PRODUCTION  /  LOGISTICS")),FVector2D(14+3*(TabW+7)+10,79),12,Quiet,TEXT("Bold"),GraphRight-22-3*(TabW+7)-15,false,false,5);
	if(!bMineSection){
		const float ChipW=(GraphRight-14-4*7.f)/5.f; int32 Slot=0;
		for(int32 B=0;B<6;++B) if(B!=1){
			const float X=14+Slot++*(ChipW+7); BranchButtons[B]=FSlateRect(X,106,X+ChipW,134);
			const bool bActive=VisibleNode(Selected)&&Kz::Skills[Selected].Zweig==B;
			D.Border(BranchButtons[B],bActive?Accent(B):HexColor(TEXT("3A4B5E")),bActive?HexColor(TEXT("293B4D")):HexColor(TEXT("152436")),1,3);
			D.Box(FVector2D(X+2,108),FVector2D(3,24),Accent(B),5);
			D.Text(ChipW>=105?BranchName(B):BranchSymbol(B),FVector2D(X+ChipW*.5,110),13,bActive?Paper:Accent(B),TEXT("Bold"),ChipW-14,false,true,5);
		}
	}
	const FVector2D GraphOrigin=Corner(Board)+Pan;
	auto At=[&](FVector2D P0){ return GraphOrigin+P0*Zoom; };
	Out.PushClip(FSlateClippingZone(G.ToPaintGeometry(Size(Board),FSlateLayoutTransform(Corner(Board)))));
	// A quiet, panning graph-paper map. Only actual prerequisite edges are painted.
    const FVector2D Hub=At(HubPosition(bMineSection));
    const FVector2D Dim=CanvasSize();
    for(int32 X=0;X<Dim.X;X+=80)for(int32 Y=0;Y<Dim.Y;Y+=80){const FVector2D Q=At(FVector2D(X,Y));if(Inside(Board,Q))D.Box(Q,FVector2D(1.2,1.2),HexColor(TEXT("8296A1"),.11f),4);}
    auto SectionLabel=[&](int32 B,FVector2D P0){const FVector2D Q=At(P0);D.Text(BranchName(B),Q,18*Zoom,Accent(B),TEXT("Black"),240*Zoom,false,true,5);};
    if(bMineSection){auto MineLabel=[&](const FString& S0,int32 Id,FVector2D P0){D.Text(S0,At(P0),17*Zoom,NodeAccent(Id),TEXT("Black"),240*Zoom,false,true,5);};MineLabel(Tr(TEXT("SCHAUFELTECHNIK"),TEXT("SHOVEL SKILLS")),Kz::SKShovel,FVector2D(385,150));MineLabel(Tr(TEXT("ABBAU"),TEXT("EXTRACTION")),Kz::SKPick,FVector2D(810,150));MineLabel(Tr(TEXT("LICHT"),TEXT("LIGHTING")),Kz::SKLamp,FVector2D(810,825));MineLabel(Tr(TEXT("AUTOMATISIERUNG"),TEXT("AUTOMATION")),Kz::SKMineWorkers,FVector2D(1200,80));}
    else{SectionLabel(0,FVector2D(455,75));SectionLabel(4,FVector2D(1305,75));SectionLabel(2,FVector2D(285,985));SectionLabel(3,FVector2D(880,599));SectionLabel(5,FVector2D(1470,1038));}
    NodeRects.SetNum(Kz::Skills.Num());
    for(int32 I=0;I<Kz::Skills.Num();++I)if(VisibleNode(I)){const FVector2D Q=At(LayoutPoint(I));const double R=NodeRadius(I)*Zoom;NodeRects[I]=SkillRect(Q-FVector2D(R,R),FVector2D(2*R,2*R));}
    for(int32 I=0;I<Kz::Skills.Num();++I)
    {
        if(!VisibleNode(I))continue;const auto& N=Kz::Skills[I];const FVector2D End=LayoutPoint(I);const FLinearColor Br=NodeAccent(I);
        auto Connect=[&](FVector2D Start,int32 Pre,bool bDone)
        {
            TArray<FVector2D> P;P.Add(At(Start));
            // Avoid routing the long real cross-branch prerequisites through unrelated skill icons.
            if(Pre==Kz::SKIndustry&&I==Kz::SKMaster){P.Add(At(FVector2D(1740,Start.Y)));P.Add(At(FVector2D(1740,End.Y)));}
            else if(Pre==Kz::SKBag&&I==Kz::SKCarry){P.Add(At(FVector2D(635,665)));P.Add(At(FVector2D(635,950)));P.Add(At(FVector2D(160,950)));}
            else if(Pre==Kz::SKLift&&I==Kz::SKMine){P.Add(At(FVector2D(1140,Start.Y)));P.Add(At(FVector2D(1140,End.Y)));}
            P.Add(At(End));
            const bool bFocus=I==Selected||Pre==Selected;const bool bEarned=S.SkillLevel(I)>0;
            const FLinearColor Col=bFocus?FLinearColor::LerpUsingHSV(Br,Paper,.30f):bDone?Br:Br*FLinearColor(.47f,.47f,.47f,.75f);
            D.Path(P,Br*FLinearColor(.32f,.32f,.32f,.20f),FMath::Max(3.f,static_cast<float>(Zoom*8)),6);
            D.Path(P,Col,bFocus?3.0f:bEarned?2.5f:1.55f,7);
        };
        if(N.Voraussetzungen.IsEmpty())Connect(HubPosition(bMineSection),INDEX_NONE,true);
        else for(const int32 Pre:N.Voraussetzungen)if(VisibleNode(Pre)&&Pre!=I)Connect(LayoutPoint(Pre),Pre,S.SkillLevel(Pre)>0);
    }
    // Central emblem links the initial entries (never an extra purchasable skill).
    D.Shape(Hub,67*Zoom,true,HexColor(TEXT("0D141B"),.92f),Gold,1.8f,8);
    D.Shape(Hub,54*Zoom,true,HexColor(TEXT("354042")),Gold,1.3f,9);
    if(bMineSection)D.Icon(Kz::SKShovel,Hub,29*Zoom,Gold,12);
    else{auto Tower=[&](std::initializer_list<FVector2D> P){TArray<FVector2D> Q;for(const FVector2D& T:P)Q.Add(Hub+T*Zoom);D.Path(Q,Gold,FMath::Max(1.2f,2.4f*Zoom),12);};Tower({{-30,33},{-17,14},{-10,-9},{-4,-35},{0,-46},{4,-35},{10,-9},{17,14},{30,33}});Tower({{-18,14},{18,14}});Tower({{-10,-9},{10,-9}});Tower({{-22,32},{-10,15},{10,15},{22,32}});}
    D.Text(bMineSection?TEXT("MINE"):TEXT("EIFFEL"),Hub+FVector2D(0,75)*Zoom,18*Zoom,Gold,TEXT("Black"),135*Zoom,false,true,12);
    for(int32 I=0;I<Kz::Skills.Num();++I)
    {
        if(!VisibleNode(I))continue;const auto& N=Kz::Skills[I];const FVector2D Mid=HexCenter(NodeRects[I]);const double R=NodeRadius(I)*Zoom;const bool bMajor=MajorNode(I),bSel=I==Selected,bHover=I==Hover;const int32 Lv=S.SkillLevel(I),Max=S.SkillMax(I);const bool bOpen=S.SkillFrei(I),bFull=Lv>=Max&&Max>0,bCan=S.SkillKaufbar(I),bOwned=Lv>0;
        const FLinearColor Br=NodeAccent(I);const FLinearColor Stroke=bSel?Paper:bOwned?Br:bCan?Br:Br*FLinearColor(.56f,.56f,.56f,.90f);
        const FLinearColor Fill=bOwned?Br*FLinearColor(.75f,.75f,.75f,1):bCan?HexColor(TEXT("293A42")):HexColor(TEXT("1C252D"));
        if(bSel||bHover||bCan)D.Shape(Mid,R+5*Zoom,bMajor,Br*FLinearColor(.32f,.32f,.32f,.14f),Br*FLinearColor(.68f,.68f,.68f,.40f),1.2f,10);
        D.Shape(Mid,R,bMajor,Fill,Stroke,bSel?3.1f:bCan||bOwned?2.0f:1.25f,11);
        D.Shape(Mid,R*.77,bMajor,bOwned?Br*FLinearColor(.48f,.48f,.48f,.50f):HexColor(TEXT("101820"),.40f),Stroke*FLinearColor(1,1,1,.30f),.8f,13);
        const FLinearColor Icon=bOwned?HexColor(TEXT("081820")):bCan||bOpen?Br:Br*FLinearColor(.48f,.48f,.48f,.86f);D.Icon(I,Mid,R*(bMajor?.48:.55),Icon,15);
        if(bOwned||bCan){const double Badge=FMath::Max(3.,7.*Zoom);const FVector2D BadgePos=Mid+FVector2D(R*.68,R*.68);D.Shape(BadgePos,Badge,false,bOwned?Green:Gold,HexColor(TEXT("132229")),1.0f,16);if(bFull&&Zoom>.52f)D.Line({BadgePos+FVector2D(-3,0)*Zoom,BadgePos+FVector2D(-1,2.6)*Zoom,BadgePos+FVector2D(3.8,-3)*Zoom},HexColor(TEXT("12352C")),1.5f,18);}
        if(Zoom>=.54f||bSel||bHover){const float MaxW=FMath::Max(44.f,static_cast<float>(119*Zoom));D.TextFit(NodeText(N.Name),FVector2D(Mid.X,Mid.Y+R+4*Zoom),FMath::Max(9.f,14.f*Zoom),bSel?Paper:bOpen?Quiet:Muted,TEXT("Bold"),MaxW,false,true,17);}
        if(Zoom>.74f&&Max>1){D.Text(FString::Printf(TEXT("%d/%d"),Lv,Max),Mid+FVector2D(0,R+22*Zoom),10.5f*Zoom,bOwned?Green:Quiet,TEXT("Regular"),100*Zoom,false,true,17);}
    }
    // A compact hover tooltip, anchored to the node but kept inside the board. The inspector remains persistent on selection.
    if(VisibleNode(Hover)&&Hover!=Selected){const FVector2D N=HexCenter(NodeRects[Hover]);const float W=FMath::Min(244.f,static_cast<float>(Size(Board).X-20));const float X=FMath::Clamp(static_cast<float>(N.X+22),static_cast<float>(Board.Left+5),static_cast<float>(Board.Right-W-5));const float Y=FMath::Clamp(static_cast<float>(N.Y-62),static_cast<float>(Board.Top+5),static_cast<float>(Board.Bottom-66));const FSlateRect T(X,Y,X+W,Y+60);D.Border(T,NodeAccent(Hover),HexColor(TEXT("11191F")),1.5f,19);D.TextFit(NodeText(Kz::Skills[Hover].Name),FVector2D(X+10,Y+6),16,Paper,TEXT("Black"),W-20,false,false,21);D.TextFit(StateText(S,Hover),FVector2D(X+10,Y+32),12,StateColor(S,Hover),TEXT("Bold"),W-20,false,false,21);}
    Out.PopClip();
	// Fixed inspector is intentionally not affected by zoom; tiny graphs remain easy to read.
	const FSlateRect Panel(GraphRight+10,73,Sz.X-14,Sz.Y-55); const float X=Panel.Left+19,W=Size(Panel).X-38; const float Top=Panel.Top+18;
	D.Border(Panel,HexColor(TEXT("456A73")),HexColor(TEXT("1B252E")),1.5f,15);
	BuyRect=FSlateRect(Panel.Left+17,Panel.Bottom-59,Panel.Right-17,Panel.Bottom-16);
	if(Kz::Skills.IsValidIndex(Selected))
	{
		const int32 I=Selected; const auto& N=Kz::Skills[I]; const int32 Lv=S.SkillLevel(I),Max=S.SkillMax(I); const bool bFull=Lv>=Max&&Max>0, bTraining=S.SkillTraining(I), bCan=S.SkillKaufbar(I)&&!bTraining; const FLinearColor A=NodeAccent(I), Status=StateColor(S,I);
		D.Box(FVector2D(Panel.Left+2,Panel.Top+2),FVector2D(Size(Panel).X-4,4),A,17);
		D.Text(BranchName(N.Zweig)+TEXT("  /  ")+FString::Printf(TEXT("%02d"),I+1),FVector2D(X,Top),12,A,TEXT("Bold"),W,false,false,18);
		float Y=Top+26; Y+=D.Wrap(NodeText(N.Name),FVector2D(X,Y),26,Paper,W,2,TEXT("Black"),18)+12;
		D.Box(FVector2D(X,Y),FVector2D(W,1),HexColor(TEXT("395164")),17); Y+=12;
		D.Text(StateText(S,I),FVector2D(X,Y),14,Status,TEXT("Bold"),W-70,false,false,18);
		D.Text(FString::Printf(TEXT("%d / %d"),Lv,Max),FVector2D(X+W,Y-1),15,Quiet,TEXT("Black"),68,true,false,18); Y+=24;
		if(I==Kz::SKMineWorkers && Lv>0)
		{
			D.Text(Tr(TEXT("ABBAUZIELE"),TEXT("MINING TARGETS")),FVector2D(X,Y),12,Quiet,TEXT("Bold"),W,false,false,18); Y+=19;
			const int32 Crew=FMath::Clamp(Lv,0,5);
			const float Step=FMath::Clamp(static_cast<float>((BuyRect.Top-56.f-Y-23.f)/FMath::Max(1,Crew)),19.f,29.f);
			for(int32 J=0;J<Crew;++J){const int32 Mode=S.MineWorkerModes[J];WorkerButtons[J]=FSlateRect(X,Y,X+W,Y+Step-3);const FString Name=FString::Printf(TEXT("%d  /  "),J+1)+(Mode==1?Tr(TEXT("Erz"),TEXT("Ore")):Mode==2?Tr(TEXT("Kohle"),TEXT("Coal")):Tr(TEXT("Beides"),TEXT("Both")));D.Button(WorkerButtons[J],Name,J==WorkerFocus?Gold:Paper,HexColor(TEXT("203249")),true,18);Y+=Step;}
			D.TextFit(Tr(TEXT("Klick: wechseln | Y: Wahl, X: Ziel"),TEXT("Click: change | Y: select, X: target")),FVector2D(X,Y),11,Quiet,TEXT("Regular"),W,false,false,21);
		}
		else {
		const float DescSpace=FMath::Max(50.f,BuyRect.Top-Y-155.f); const int32 DescLines=FMath::Clamp(FMath::FloorToInt(DescSpace/20.f),2,8);
		Y+=D.Wrap(NodeText(N.Beschreibung),FVector2D(X,Y),16,Paper,W,DescLines,TEXT("Regular"),18)+17;
		if(Y<BuyRect.Top-85)
		{
			D.Text(Tr(TEXT("VORAUSSETZUNGEN"),TEXT("REQUIREMENTS")),FVector2D(X,Y),11,Quiet,TEXT("Bold"),W,false,false,18); Y+=19;
			if(N.Voraussetzungen.IsEmpty()) { D.Text(Tr(TEXT("Keine – sofort erreichbar"),TEXT("None – immediately reachable")),FVector2D(X,Y),13,Green,TEXT("Regular"),W,false,false,18); Y+=19; }
			else for(const int32 Pre:N.Voraussetzungen){if(!Kz::Skills.IsValidIndex(Pre)||Y>=BuyRect.Top-69) break; const bool bHave=S.SkillLevel(Pre)>0; D.Box(FVector2D(X,Y+5),FVector2D(7,7),bHave?Green:Muted,18); D.Text(NodeText(Kz::Skills[Pre].Name),FVector2D(X+16,Y),14,bHave?Green:Quiet,TEXT("Bold"),W-16,false,false,18);Y+=22;}
		}
		}
		const FString Price=bFull?Tr(TEXT("Voll ausgebaut"),TEXT("Fully upgraded")):bTraining?Tr(TEXT("Nur durch Training"),TEXT("Earned by training")):Kz::Fmt(S.SkillPreis(I))+TEXT(" Francs");
		D.Text(Tr(TEXT("NÄCHSTE STUFE"),TEXT("NEXT LEVEL")),FVector2D(X,BuyRect.Top-55),11,Quiet,TEXT("Bold"),W,false,false,18);
		D.TextFit(Price,FVector2D(X,BuyRect.Top-36),21,bFull?Green:bTraining?Blue:Gold,TEXT("Black"),W,false,false,18);
		FString Btn=bFull?Tr(TEXT("FREIGESCHALTET"),TEXT("UNLOCKED")):bTraining?Tr(TEXT("AN STATION TRAINIEREN"),TEXT("TRAIN AT STATION")):bCan?Tr(TEXT("FREISCHALTEN"),TEXT("UNLOCK")):S.SkillFrei(I)?Tr(TEXT("NICHT GENUG FRANCS"),TEXT("INSUFFICIENT FUNDS")):Tr(TEXT("VORAUSSETZUNG FEHLT"),TEXT("REQUIREMENT MISSING"));
		D.Button(BuyRect,Btn,bCan?Gold:bFull?Green:bTraining?Blue:Quiet,bCan?HexColor(TEXT("493E25")):HexColor(TEXT("1D3045")),bCan||bFull||bTraining,18);
	}
	else D.Text(Tr(TEXT("Wähle einen Knoten aus."),TEXT("Select a node.")),FVector2D(X,Top),16,Quiet,TEXT("Bold"),W,false,false,18);
	D.Button(FitRect,Tr(TEXT("ÜBERSICHT"),TEXT("FIT")),Paper,HexColor(TEXT("203249")),true,18); D.Button(MinusRect,TEXT("−"),Paper,HexColor(TEXT("203249")),true,18); D.Button(PlusRect,TEXT("+"),Paper,HexColor(TEXT("203249")),true,18);
	D.Text(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Zoom*100)),FVector2D(237,Sz.Y-36),14,Quiet,TEXT("Bold"),58,false,false,20);
	D.Text(Tr(TEXT("Ziehen: Karte bewegen  ·  Mausrad: Zoom  ·  Zweig oben wählen"),TEXT("Drag: pan  ·  Wheel: zoom  ·  Select branch above")),FVector2D(295,Sz.Y-36),13,Quiet,TEXT("Regular"),FMath::Max(100.f,static_cast<float>(GraphRight-306)),false,false,20);
	D.Text(Tr(TEXT("Gesperrt"),TEXT("Locked")),FVector2D(Panel.Left+10,Sz.Y-36),12,Muted,TEXT("Bold"),70,false,false,20);
	D.Text(Tr(TEXT("Verfügbar"),TEXT("Available")),FVector2D(Panel.Left+80,Sz.Y-36),12,Gold,TEXT("Bold"),75,false,false,20);
	D.Text(Tr(TEXT("Aktiv"),TEXT("Unlocked")),FVector2D(Panel.Right-50,Sz.Y-36),12,Green,TEXT("Bold"),70,false,false,20);
	return L+23;
}

FReply SKzSkillTreeUI::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
	const FVector2D A=G.AbsoluteToLocal(E.GetScreenSpacePosition()); const FKey Button=E.GetEffectingButton();
	if(Button==EKeys::LeftMouseButton)
	{
		if(Inside(BackRect,A)){if(Close) Close();return FReply::Handled();}
        for(int32 Sect=0;Sect<2;++Sect) if(Inside(SectionButtons[Sect],A)){SetSection(Sect==1);return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
        if(Inside(ManageTab,A)){ToggleManage();return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
		if(bManage){for(int32 J=0;J<ManageRows.Num();++J)if(Inside(ManageRows[J],A)){ManageAction(J);break;}return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
        if(!bMineSection) for(int32 B=0;B<6;++B) if(B!=1&&Inside(BranchButtons[B],A)){FocusBranch(B);return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
		if(auto* C=P.Get();C&&Selected==Kz::SKMineWorkers){for(int32 J=0;J<FMath::Clamp(C->S.SkillLevel(Kz::SKMineWorkers),0,5);++J)if(Inside(WorkerButtons[J],A)){CycleWorker(J);return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}}
		if(Inside(BuyRect,A)){Buy();return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
		if(Inside(FitRect,A)){Fit();return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
		if(Inside(PlusRect,A)||Inside(MinusRect,A)){Scale(Inside(PlusRect,A)?1.16f:1.f/1.16f,Corner(Board)+Size(Board)*.5);return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
		if(const int32 I=NodeAt(A);I!=INDEX_NONE){Selected=I; if(auto* C=P.Get()) C->Ton((int32)EKzTon::Klick);return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);}
	}
	if(bManage)return FReply::Handled();
	if(Inside(Board,A)&&(Button==EKeys::LeftMouseButton||Button==EKeys::MiddleMouseButton||Button==EKeys::RightMouseButton)){bDrag=true;DragAt=A;return FReply::Handled().CaptureMouse(AsShared()).SetUserFocus(AsShared(),EFocusCause::Mouse);}
	// Swallow clicks throughout this modal overlay so HUD controls behind it cannot fire.
	return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);
}
FReply SKzSkillTreeUI::OnMouseButtonUp(const FGeometry&,const FPointerEvent&) { if(bDrag){bDrag=false;return FReply::Handled().ReleaseMouseCapture();} return FReply::Handled(); }
FReply SKzSkillTreeUI::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
	if(bManage)return FReply::Handled();const FVector2D A=G.AbsoluteToLocal(E.GetScreenSpacePosition()); if(bDrag&&HasMouseCapture()){Pan+=A-DragAt;DragAt=A;ClampPan();return FReply::Handled();} Hover=NodeAt(A);return FReply::Handled();
}
FReply SKzSkillTreeUI::OnMouseWheel(const FGeometry& G,const FPointerEvent& E)
{
	if(bManage)return FReply::Handled();const FVector2D A=G.AbsoluteToLocal(E.GetScreenSpacePosition()); if(Inside(Board,A)) Scale(FMath::Pow(1.13f,E.GetWheelDelta()),A);return FReply::Handled();
}
void SKzSkillTreeUI::OnMouseCaptureLost(const FCaptureLostEvent&) { bDrag=false; }
void SKzSkillTreeUI::StepSelection(FVector2D Dir)
{
	if(!VisibleNode(Selected)) return; const FVector2D Cur=NodePosition(Selected); int32 Best=INDEX_NONE;double BestCost=1e30;
	for(int32 I=0;I<Kz::Skills.Num();++I){if(I==Selected||!VisibleNode(I))continue;const FVector2D Delta=NodePosition(I)-Cur;const double F=FVector2D::DotProduct(Delta,Dir);if(F<=0.01)continue;const double Cross=FMath::Abs(Delta.X*Dir.Y-Delta.Y*Dir.X);const double Cost=F+Cross*3.;if(Cost<BestCost){BestCost=Cost;Best=I;}}
	if(Best!=INDEX_NONE){Selected=Best; FVector2D Pos=Corner(Board)+Pan+NodePosition(Best)*Zoom; const FVector2D N=NodeSize*Zoom; if(Pos.X<Board.Left+8)Pan.X+=Board.Left+8-Pos.X; if(Pos.X+N.X>Board.Right-8)Pan.X-=Pos.X+N.X-Board.Right+8; if(Pos.Y<Board.Top+8)Pan.Y+=Board.Top+8-Pos.Y; if(Pos.Y+N.Y>Board.Bottom-8)Pan.Y-=Pos.Y+N.Y-Board.Bottom+8;ClampPan();}
}
FReply SKzSkillTreeUI::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
	const FKey Key=E.GetKey(); if(Key==EKeys::Escape||Key==EKeys::K||Key==EKeys::Gamepad_FaceButton_Right||Key==EKeys::Gamepad_Special_Right){if(!E.IsRepeat()&&Close)Close();return FReply::Handled();} if(Key==EKeys::Tab||Key==EKeys::Gamepad_LeftShoulder||Key==EKeys::Gamepad_RightShoulder){if(!E.IsRepeat())SetSection(!bMineSection);return FReply::Handled();}
	if(Key==EKeys::M||Key==EKeys::Gamepad_RightThumbstick){if(!E.IsRepeat())ToggleManage();return FReply::Handled();}
	if(bManage){const int32 Max=FMath::Max(0,ManageRows.Num()-1);const int32 Step=bMineSection?2:(ManageRows.Num()>8?3:ManageRows.Num()>3?2:1);if(Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left)ManageFocus=FMath::Max(0,ManageFocus-1);else if(Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right)ManageFocus=FMath::Min(Max,ManageFocus+1);else if(Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up)ManageFocus=FMath::Max(0,ManageFocus-Step);else if(Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down)ManageFocus=FMath::Min(Max,ManageFocus+Step);else if(Key==EKeys::Enter||Key==EKeys::SpaceBar||Key==EKeys::Gamepad_FaceButton_Bottom){if(!E.IsRepeat())ManageAction(ManageFocus);}else return FReply::Handled();return FReply::Handled();}
	if(auto* C=P.Get();C&&Selected==Kz::SKMineWorkers&&C->S.SkillLevel(Kz::SKMineWorkers)>0){const int32 Crew=FMath::Clamp(C->S.SkillLevel(Kz::SKMineWorkers),1,5);if(Key==EKeys::Gamepad_FaceButton_Top){if(!E.IsRepeat())WorkerFocus=(WorkerFocus+1)%Crew;return FReply::Handled();}if(Key==EKeys::Gamepad_FaceButton_Left){if(!E.IsRepeat())CycleWorker(FMath::Clamp(WorkerFocus,0,Crew-1));return FReply::Handled();}const FKey Keys[5]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};for(int32 J=0;J<Crew;++J)if(Key==Keys[J]){if(!E.IsRepeat())CycleWorker(J);return FReply::Handled();}}
	if(Key==EKeys::Enter||Key==EKeys::SpaceBar||Key==EKeys::Gamepad_FaceButton_Bottom){if(!E.IsRepeat()) Buy();return FReply::Handled();}
	if(Key==EKeys::Left||Key==EKeys::Gamepad_DPad_Left)StepSelection(FVector2D(-1,0)); else if(Key==EKeys::Right||Key==EKeys::Gamepad_DPad_Right)StepSelection(FVector2D(1,0)); else if(Key==EKeys::Up||Key==EKeys::Gamepad_DPad_Up)StepSelection(FVector2D(0,-1)); else if(Key==EKeys::Down||Key==EKeys::Gamepad_DPad_Down)StepSelection(FVector2D(0,1)); else if(Key==EKeys::Home)Fit(); else return FReply::Unhandled(); return FReply::Handled();
}