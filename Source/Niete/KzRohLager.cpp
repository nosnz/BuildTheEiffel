#include "KzWelt.h"
#include "KzSprache.h"
#include "KzParis.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

namespace {
constexpr float SpurY=-12.5f;
float HofHoehe(){return FKzParis::Get().Boden(FVector2D(131.f,SpurY))-.012f;}
FVector RohOrt(int32 Art) { return FVector(130.4f+4.8f*Art,-18.f,.065); }
}
float AKzWelt::RohLagerAnteil(const FKzStand& S,int32 Art)
{
	if(Art<0||Art>1||S.Lager[4+Art].M<=0)return 0;
	const FKzZahl Kap=S.Platz()*2+S.AutoMax();
	if(Kap.M<=0)return 0;
	// Logarithmic representation stays finite at very large tower numbers.
	return (float)FMath::Pow(10.,FMath::Clamp(S.Lager[4+Art].Log()-Kap.Log(),-30.,0.));
}
void AKzWelt::RohLagerBau()
{
	// A receiving lane east of the buildable factory (grid ends at x126). Open at both ends.
	// Warehouse is intentionally independent of relocatable forge/bench and old save positions.
	auto* Bau=Schar(TEXT("SM_Block"));if(!Bau)return;Bau->SetRelativeScale3D(FVector(1/W));Bau->SetCullDistances(18000,23000);
	const FLinearColor Stein(.34f,.31f,.255f), Pflaster(.30f,.29f,.255f), Holz(.27f,.18f,.12f), Eisen(.18f,.20f,.18f), Zeichen(.64f,.55f,.34f), Brettfarbe(.13f,.19f,.17f);
	auto Teil=[&](FVector Ort,FVector Mass,FLinearColor Farbe){const int32 Index=Bau->AddInstance(FTransform(FRotator::ZeroRotator,(Ort+FVector(0,0,HofHoehe()))*100,Mass));Setz(Bau,Index,Farbe);};
	auto Hind=[&](FVector Ort,float X,float Y){FHind H;H.O=FVector2D(Ort);H.H=FVector2D(X,Y);return Hinder.Add(H);};
	auto Schild=[&](FVector Ort,float Winkel,float Breite,float Hoehe,float Groesse,FString Text) {
		// Text root is scaled back to ordinary engine centimetres. The board faces the lane.
		const FVector Seite=FRotator(0,Winkel,0).RotateVector(FVector(0,1,0));
		const FVector Normal=FRotator(0,Winkel,0).Vector();
		FVector Abmessung(FMath::Abs(Normal.X)*.10+FMath::Abs(Seite.X)*Breite,FMath::Abs(Normal.Y)*.10+FMath::Abs(Seite.Y)*Breite,Hoehe);
		Teil(Ort,Abmessung,Brettfarbe);
		// Two timber uprights on rear of board, leaving drive lane clear.
		for(int32 S:{-1,1}){const FVector P=Ort+Seite*(S*(Breite*.40))-Normal*.09;Teil(FVector(P.X,P.Y,Ort.Z*.47),FVector(.12,.12,Ort.Z*.94),Holz*.75f);Hind(P,.075f,.075f);}
		auto* T=NewObject<UTextRenderComponent>(this);T->SetupAttachment(RootComponent);T->SetMobility(EComponentMobility::Movable);T->RegisterComponent();
		T->SetCollisionEnabled(ECollisionEnabled::NoCollision);T->SetCastShadow(false);T->SetRelativeScale3D(FVector(1/W));
		T->SetRelativeLocation((Ort+Normal*.061+FVector(0,0,HofHoehe()))*100/W);T->SetRelativeRotation(FRotator(0,Winkel,0));
		T->SetWorldSize(Groesse);T->SetTextRenderColor(FColor(238,231,201));T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetText(FText::FromString(Text));
		return T;
	};
	// One continuous industrial apron replaces the park lawn without changing the walking level.
    for(int32 X=0;X<11;++X)for(int32 Y=0;Y<8;++Y){const FVector2D Q(121.f+2.f*X,-22.f+2.f*Y);const float Z=FKzParis::Get().Boden(Q)-HofHoehe()-.013f;Teil(FVector(Q,Z),FVector(1.995,1.995,.025),Pflaster*(.82f+.15f*FMath::Frac((X*13+Y*7)*.618f)));}
    const FVector Spur(131.f,SpurY,.015);
	Teil(Spur,FVector(15.8,4.7,.015),Pflaster*.90f);
	for(int32 J=0;J<19;++J) {
		const float X=123.6f+J*.80f;
		for(int32 S:{-1,1})Teil(FVector(X,SpurY+S*2.15f,.027),FVector(.65,.12,.012),Zeichen);
	}
	// Painted loading rectangle and directional arrows are flush; no curb or front post to block wheels.
	for(int32 J=0;J<12;++J){const float X=126.4f+J*.75f;for(int32 S:{-1,1})Teil(FVector(X,SpurY+S*1.35f,.028),FVector(.42,.10,.011),Zeichen*.85f);}
	for(float X:{124.3f,137.4f}) {
		Teil(FVector(X,SpurY,.030),FVector(1.0,.13,.013),Zeichen);
		for(int32 S:{-1,1}){const int32 I=Bau->AddInstance(FTransform(FRotator(0,S*35,0),FVector(X+.43f,SpurY+S*.22f,.030+HofHoehe())*100,FVector(.62,.12,.014)));Setz(Bau,I,Zeichen);}
	}
	auto* HauptSchild=Schild(FVector(130.5,-9.6,1.9),-90,4.6f,1.06f,22,Kz::bEnglisch?TEXT("MATERIAL RECEIVING"):TEXT("MATERIALANNAHME"));
    auto* RueckSchild=NewObject<UTextRenderComponent>(this);RueckSchild->SetupAttachment(RootComponent);RueckSchild->SetMobility(EComponentMobility::Movable);RueckSchild->RegisterComponent();RueckSchild->SetCastShadow(false);RueckSchild->SetRelativeScale3D(FVector(1/W));RueckSchild->SetRelativeLocation(FVector(130.5,-9.539,1.9+HofHoehe())*100/W);RueckSchild->SetRelativeRotation(FRotator(0,90,0));RueckSchild->SetWorldSize(22);RueckSchild->SetTextRenderColor(FColor(238,231,201));RueckSchild->SetHorizontalAlignment(EHTA_Center);RueckSchild->SetVerticalAlignment(EVRTA_TextCenter);RueckSchild->SetText(HauptSchild->Text);
	for(int32 Art=0;Art<2;++Art) {
		const FVector Q=RohOrt(Art); const FVector BoxBoden(Q.X,Q.Y,.035);
		Teil(BoxBoden,FVector(4.35,4.20,.06),Stein*.77f);
		for(int32 J=0;J<9;++J){const float Schatt=.9f+.12f*FMath::Frac(J*.618f);Teil(BoxBoden+FVector((J-4)*.47f,0,.034),FVector(.455,4.10,.026),Stein*Schatt);}
		// Real bin: three sides, open front towards the loading lane (+Y).
		for(int32 S:{-1,1}) {
			const float X=Q.X+S*2.03f;
			for(int32 Reihe=0;Reihe<4;++Reihe){const float Z=.22f+Reihe*.225f;if(Art==0&&S==-1&&Reihe<2){for(float Seit:{-1.f,1.f})Teil(FVector(X,Q.Y+Seit*1.35f,Z),FVector(.18,1.42,.215),Holz*(.90f+.06f*Reihe));}else Teil(FVector(X,Q.Y,Z),FVector(.18,4.12,.215),Holz*(.90f+.06f*Reihe));}
			for(float Y:{-1.91f,0.f,1.91f})if(!(Art==0&&S==-1&&Y==0))Teil(FVector(X,Q.Y+Y,.50),FVector(.24,.24,1.0),Eisen);
			Hind(FVector(X,Q.Y,0),.14f,2.1f);
		}
		for(int32 Reihe=0;Reihe<4;++Reihe){const float Z=.22f+Reihe*.225f;if(Art==1&&Reihe<2){for(float Seit:{-1.f,1.f})Teil(FVector(Q.X+Seit*1.35f,Q.Y-2.03f,Z),FVector(1.42,.18,.215),Holz*(.90f+.06f*Reihe));}else Teil(FVector(Q.X,Q.Y-2.03f,Z),FVector(4.10,.18,.215),Holz*(.90f+.06f*Reihe));}
		Hind(FVector(Q.X,Q.Y-2.03f,0),2.1f,.14f);
		// No material decoration. Piles are the actual stock visual, always removed at zero.
		auto* H=Schar(Art?TEXT("SM_Art_RohKohle"):TEXT("SM_Art_RohErz"));if(H){H->SetRelativeScale3D(FVector(1/W));H->SetCullDistances(18000,23000);H->SetVisibility(false);const int32 I=H->AddInstance(FTransform(FRotator::ZeroRotator,(Q+FVector(0,0,HofHoehe()))*100,FVector(.01f)));Setz(H,I,FLinearColor::White);}
		RohLagerHaufen.Add(H);RohLagerHind[Art]=Hind(Q,.06f,.06f);Hinder[RohLagerHind[Art]].bWeg=true;
		RohLagerText.Add(Schild(Q+FVector(0,-2.14f,1.96),90,3.98,1.24,29,TEXT("")));
		RohLagerSkala[Art]=-1;RohLagerBeschriftung[Art].Reset();
	}
	// Visible enclosed feeders terminate at the two edge-cell connection mouths. They never cross the truck receiving lane.
 auto Feed=[&](FVector2D A,FVector2D B,const FLinearColor& Farbe){const FVector2D M=(A+B)*.5;const bool bX=FMath::Abs(B.X-A.X)>FMath::Abs(B.Y-A.Y);const float L=(float)FVector2D::Distance(A,B);Teil(FVector(M,.17f),bX?FVector(L,.78,.26):FVector(.78,L,.26),Eisen);Teil(FVector(M,.32f),bX?FVector(L,.64,.06):FVector(.64,L,.06),Farbe);for(float S:{-1.f,1.f})Teil(FVector(M+(bX?FVector2D(0,S*.43):FVector2D(S*.43,0)),.28f),bX?FVector(L,.12,.32):FVector(.12,L,.32),Eisen);Hind(FVector(M,0),bX?L*.5f:.48f,bX?.48f:L*.5f);};
 Feed(FVector2D(127.02,-18),FVector2D(128.40,-18),FLinearColor(.34,.20,.13));
 Feed(FVector2D(135.2,-20.04),FVector2D(135.2,-22),FLinearColor(.17,.18,.20));Feed(FVector2D(127.02,-22),FVector2D(135.2,-22),FLinearColor(.17,.18,.20));
 for(int32 Art=0;Art<2;++Art){const FVector2D C=Kz::ZellOrt(Kz::RohEinlass(Art));const FLinearColor Farbe=Art?FLinearColor(.36,.43,.55):FLinearColor(.66,.36,.15);Teil(FVector(C+FVector2D(1.55,0),.40),FVector(.72,1.0,.11),Farbe);for(float Seite:{-1.f,1.f})Teil(FVector(C+FVector2D(1.12,Seite*.47),.40),FVector(.15,.16,.22),Eisen);Schild(FVector(C+FVector2D(1.60,-.84),1.18),180,1.48f,.64f,14.f,Art?(Kz::bEnglisch?TEXT("COAL OUT"):TEXT("KOHLE AUS")):(Kz::bEnglisch?TEXT("ORE OUT"):TEXT("ERZ AUS")));}
 Bau->MarkRenderStateDirty();
}
void AKzWelt::RohLagerAktualisieren(const FKzStand& S)
{
	if(RohLagerHaufen.Num()!=2||RohLagerText.Num()!=2)return;
	const FKzZahl Kap=S.Platz()*2+S.AutoMax();
	for(int32 Art=0;Art<2;++Art) {
		const FKzZahl Menge=S.Lager[4+Art];const float Anteil=RohLagerAnteil(S,Art);
		// Equal volume represents equal fraction of capacity. Very small nonzero amounts
		// retain a visible handful; exact game-unit amount is always on the board.
		const float Skala=Menge.M>0?FMath::Max(.055f,FMath::Pow(Anteil,1.f/3.f)):0.f;
		if(FMath::Abs(RohLagerSkala[Art]-Skala)>.0005f||(RohLagerSkala[Art]>0)!=(Skala>0)){
			RohLagerSkala[Art]=Skala;auto* H=RohLagerHaufen[Art].Get();if(H){
				H->SetVisibility(Skala>0); H->UpdateInstanceTransform(0,FTransform(FRotator::ZeroRotator,(RohOrt(Art)+FVector(0,0,HofHoehe()))*100,FVector(FMath::Max(.001f,Skala))),false,true,true);
			}
			if(Hinder.IsValidIndex(RohLagerHind[Art])){auto& Hind=Hinder[RohLagerHind[Art]];Hind.bWeg=Skala<=0;Hind.H=FVector2D(1.15f*Skala,1.12f*Skala);}
		}
		const TCHAR* Ware=Kz::bEnglisch?(Art?TEXT("COAL"):TEXT("ORE")):(Art?TEXT("KOHLE"):TEXT("ERZ"));
		const FString Zahl=FString::Printf(TEXT("%s\n%s / %s\n%d %%"),Ware,*Kz::WareText(5+Art,Menge),*Kz::WareText(5+Art,Kap),FMath::RoundToInt(Anteil*100));
		if(Zahl!=RohLagerBeschriftung[Art]){RohLagerBeschriftung[Art]=Zahl;if(auto* T=RohLagerText[Art].Get()){TArray<FString> Zeilen;Zahl.ParseIntoArrayLines(Zeilen,false);int32 Laengste=1;for(const FString& Zeile:Zeilen)Laengste=FMath::Max(Laengste,Zeile.Len());T->SetWorldSize(FMath::Clamp(355.f/(.56f*Laengste),9.f,29.f));T->SetText(FText::FromString(Zahl));}}
	}
}