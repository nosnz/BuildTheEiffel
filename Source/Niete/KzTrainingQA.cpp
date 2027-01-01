#include "KzLogik.h"
#include "KzTraining.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#define KZ_QA(N,T) IMPLEMENT_SIMPLE_AUTOMATION_TEST(N,T,EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)

KZ_QA(FKzSkillTreeDeep,"Niete.SkillTreeDeep")
bool FKzSkillTreeDeep::RunTest(const FString&)
{
	using namespace Kz;
	TestEqual(TEXT("Every persistent skill ID has a node"),Skills.Num(),(int32)SkillCount);
	// Inspect every dependency edge and detect cycles. Legacy upgrade IDs stay intact.
	TArray<uint8> Graph;Graph.SetNumZeroed(Skills.Num());
	TFunction<bool(int32)> Visit=[&](int32 I)
	{
		if(!Skills.IsValidIndex(I))return false;
		if(Graph[I]==1)return false;if(Graph[I]==2)return true;
		Graph[I]=1;
		for(int32 P:Skills[I].Voraussetzungen)if(!Visit(P))return false;
		Graph[I]=2;return true;
	};
	for(int32 I=0;I<Skills.Num();++I)
	{
		TestTrue(FString::Printf(TEXT("Node %d valid DAG"),I),Visit(I));
		TestTrue(FString::Printf(TEXT("Node %d has a name, text, max"),I),FCString::Strlen(Skills[I].Name)>0&&FCString::Strlen(Skills[I].Beschreibung)>0&&Skills[I].Max>0);
	}
	FKzStand S;S.Netz();S.GartenNeu(4);S.Geld=FKzZahl(1e8);
	TestFalse(TEXT("Invalid node -1"),S.SkillKaufbar(-1));TestFalse(TEXT("Invalid node upper bound"),S.SkillKaufen(SkillCount));
	TestFalse(TEXT("Tool prerequisite"),S.SkillKaufen(SKTool2));
	TestFalse(TEXT("Mine prerequisite"),S.SkillKaufen(SKMineWorkers));TestFalse(TEXT("Haul prerequisite"),S.SkillKaufen(SKMineHaul));
	TestFalse(TEXT("Training cannot be purchased"),S.SkillKaufen(SKStrength));
	TestEqual(TEXT("Milestone not unlocked below threshold"),S.SkillLevel(SKStrength5),0);
	S.Train[0]=4;S.TrainXP[0]=S.TrainXPGoal(0)-1;
	TestEqual(TEXT("One XP crosses threshold"),S.TrainXPAdd(0,1),1);TestEqual(TEXT("Milestone unlocks exactly at threshold"),S.SkillLevel(SKStrength5),1);
	TestEqual(TEXT("Master requires both skills"),S.SkillLevel(SKTrainingMaster),0);
	S.Train[0]=25;S.Train[1]=25;S.TrainXP[0]=0;
	TestEqual(TEXT("Master unlocks at both 25"),S.SkillLevel(SKTrainingMaster),1);
	// Exact prices, prerequisites, successful increments and finite rank caps.
	for(int32 I=0;I<Skills.Num();++I)
	{
		if(S.SkillTraining(I)||S.SkillLevel(I)>=S.SkillMax(I))continue;
		const FString Label=FString::Printf(TEXT("Node %d %s"),I,Skills[I].Name);
		TestTrue(Label+TEXT(" unlocked by prior purchases"),S.SkillFrei(I));
		const int32 Old=S.SkillLevel(I);const FKzZahl Preis=S.SkillPreis(I);
		S.Geld=Preis*.5;TestFalse(Label+TEXT(" unaffordable purchase blocked"),S.SkillKaufen(I));TestEqual(Label+TEXT(" rank unchanged"),S.SkillLevel(I),Old);
		S.Geld=Preis;TestTrue(Label+TEXT(" exact funds purchase"),S.SkillKaufen(I));TestEqual(Label+TEXT(" rank increment"),S.SkillLevel(I),Old+1);
		TestTrue(Label+TEXT(" price deducted"),S.Geld.M<=0 || S.Geld.Log()<Preis.Log()-9.);
		if(S.SkillLevel(I)<S.SkillMax(I))TestTrue(Label+TEXT(" escalating price"),S.SkillPreis(I)>=Preis);
	}
	for(int32 I=0;I<SkillCount;++I)
	{
		FKzStand Full=S; const FSkillNode& Node=Skills[I];const int32 Max=Full.SkillMax(I);
		if(Node.Art==SkillGear) Full.Ger[Node.Ziel]=Max;
		if(Node.Art==SkillVerb) Full.Up[Node.Ziel]=Max;
		if(Node.Art==SkillPassive) Full.SkillRanks[I]=Max;
		if(Node.Art==SkillTrain||Node.Art==SkillMilestone)continue;
		if(Full.SkillLevel(I)==Max){Full.Geld=Full.SkillPreis(I);TestFalse(FString::Printf(TEXT("Node %d maximum cannot be exceeded"),I),Full.SkillKaufen(I));}
	}
	for(int32 I=0;I<Kz::ZeugZahl;++I)TestTrue(FString::Printf(TEXT("Tool %d owned"),I),!!(S.Zeug&(1<<I)));
	FKzStand Loaded;TestTrue(TEXT("All-node save roundtrip"),Loaded.Laden(S.Packen()));
	for(int32 I=0;I<SkillCount;++I)TestEqual(FString::Printf(TEXT("Node %d persists"),I),Loaded.SkillLevel(I),S.SkillLevel(I));
	// Numerical effect audit, not merely UI flags.
	FKzStand Base;Base.Netz();FKzStand A=Base;
	A.SkillRanks[SKOre]=1;TestTrue(TEXT("Ore expert +8%"),FMath::IsNearlyEqual(A.MineFaktor()/Base.MineFaktor(),1.08,1e-8));
	A.SkillRanks[SKMine]=1;TestTrue(TEXT("Deep mining stacks +6%"),FMath::IsNearlyEqual(A.MineFaktor(),1.08*1.06,1e-8));
	A=Base;A.SkillRanks[SKShovelRadius]=1;A.SkillRanks[SKShovelSpeed]=1;TestTrue(TEXT("Independent shovel width and cadence"),FMath::IsNearlyEqual(A.MineDigRadius(),1.15,1e-8)&&FMath::IsNearlyEqual(A.MineDigTempo(),1.12,1e-8));
	A=Base;A.Ger[GRucksack]=1;TestTrue(TEXT("Backpack raises capacity"),A.KorbMax().Num()>Base.KorbMax().Num()*1.34);TestTrue(TEXT("Backpack does not increase vehicle"),FMath::IsNearlyEqual(A.AutoMax().Num(),Base.AutoMax().Num(),1e-6));
	A=Base;A.Ger[GAuto]=1;TestTrue(TEXT("Van +40%"),FMath::IsNearlyEqual(A.AutoMax().Num()/Base.AutoMax().Num(),1.4,1e-6));
	A=Base;A.Ger[GHaenger]=1;TestTrue(TEXT("Trailer +60%"),FMath::IsNearlyEqual(A.AutoMax().Num()/Base.AutoMax().Num(),1.6,1e-6));
	A=Base;A.SkillRanks[SKCarry]=1;TestTrue(TEXT("Carrier perk +8%"),FMath::IsNearlyEqual(A.KorbMax().Num()/Base.KorbMax().Num(),1.08,1e-6));
	A=Base;A.SkillRanks[SKTransport]=1;TestTrue(TEXT("Transport perk +5%"),FMath::IsNearlyEqual(A.AutoMax().Num()/Base.AutoMax().Num(),1.05,1e-6));
	A=Base;A.SkillRanks[SKStorage]=1;TestTrue(TEXT("Storage perk +10%"),FMath::IsNearlyEqual(A.Platz().Num()/Base.Platz().Num(),1.1,1e-6));
	A=Base;A.SkillRanks[SKWarehouse]=1;TestTrue(TEXT("Warehouse +8%"),FMath::IsNearlyEqual(A.Platz().Num()/Base.Platz().Num(),1.08,1e-6));
	A=Base;A.Ger[GKarren]=1;TestTrue(TEXT("Cart +60% storage"),FMath::IsNearlyEqual(A.Platz().Num()/Base.Platz().Num(),1.6,1e-6));
	A=Base;A.Ger[GBand]=1;TestTrue(TEXT("Band 8x throughput"),FMath::IsNearlyEqual(A.BandKraft().Num()/Base.BandKraft().Num(),8.,1e-6));
	A=Base;A.SkillRanks[SKCraft]=1;TestTrue(TEXT("Craft +6% hand yield"),FMath::IsNearlyEqual(A.Griff(WOfen).Num()/Base.Griff(WOfen).Num(),1.06,1e-6));
	A=Base;A.SkillRanks[SKContract]=1;TestTrue(TEXT("Contract +5% wage"),FMath::IsNearlyEqual(A.Lohn().Num()/Base.Lohn().Num(),1.05,1e-6));
	A=Base;A.SkillRanks[SKGold]=1;TestTrue(TEXT("Gold waiting time -5%"),FMath::IsNearlyEqual(A.GoldAbstand()/Base.GoldAbstand(),.95,1e-8));
	for(const TPair<int32,double>& P:{TPair<int32,double>(SKIndustry,1.06),TPair<int32,double>(SKProduction,1.05),TPair<int32,double>(SKMaster,1.08)})
	{
		A=Base;A.SkillRanks[P.Key]=1;TestTrue(FString::Printf(TEXT("Factory perk %d actual rate"),P.Key),FMath::IsNearlyEqual(FMath::Pow(10.,A.RoheM(WOfen,1)-Base.RoheM(WOfen,1)),P.Value,1e-7));
	}
	A=Base;A.Ger[GWeiche]=1;TestTrue(TEXT("Sorter boosts material processing"),A.RoheM(WNiete,1)>Base.RoheM(WNiete,1));
	A=Base;A.Ger[GKran]=1;TestTrue(TEXT("Crane dispatcher increases assembly"),A.KranAuto()&&A.RoheM(WMontage,1)>Base.RoheM(WMontage,1));
	A=Base;A.Ger[GNest]=1;TestTrue(TEXT("Drones increase assembly"),A.RoheM(WMontage,1)>Base.RoheM(WMontage,1));
	A=Base;A.Ger[GStrom]=1;TestTrue(TEXT("Power increases factory rate"),A.RoheM(WOfen,1)>Base.RoheM(WOfen,1));
	A=Base;A.Ger[GSchleuder]=1;TestTrue(TEXT("Launcher increases manual assembly"),A.Griff(WMontage).Num()>Base.Griff(WMontage).Num());
	A=Base;A.Up[VHand]=1;TestTrue(TEXT("Legacy hand upgrade increases yield"),A.Griff(WOfen).Num()>Base.Griff(WOfen).Num());
	A=Base;A.Up[VPatent]=1;TestTrue(TEXT("Legacy patent increases factory rate"),A.RoheM(WOfen,1)>Base.RoheM(WOfen,1));
	A=Base;A.Up[VLohn]=1;TestTrue(TEXT("Legacy wage upgrade"),A.Lohn().Num()>Base.Lohn().Num());
	A=Base;A.Up[VGold]=1;TestTrue(TEXT("Legacy gold interval"),A.GoldAbstand()<Base.GoldAbstand());
	A=Base;A.Up[VTempo]=15;A.Train[1]=25;double Last=A.HandTempo();
	for(int32 I=1;I<=25;++I){A.Train[0]=I;TestTrue(FString::Printf(TEXT("Strength rank %d remains effective at max legacy tempo"),I),A.HandTempo()>Last);Last=A.HandTempo();}
	A=Base;A.Train[0]=25;Last=A.GehTempo();for(int32 I=1;I<=25;++I){A.Train[1]=I;TestTrue(FString::Printf(TEXT("Speed rank %d increases gait"),I),A.GehTempo()>Last);Last=A.GehTempo();}
	return true;
}

KZ_QA(FKzTrainingDeep,"Niete.TrainingDeep")
bool FKzTrainingDeep::RunTest(const FString&)
{
	FKzTraining H;TestFalse(TEXT("Negative level rejected"),H.Start(false,-1));TestFalse(TEXT("Maximum level rejected"),H.Start(false,25));
	TestTrue(TEXT("Barbell opens"),H.Start(false,0));TestFalse(TEXT("Cannot enter two stations"),H.Start(true,0));
	H.SetController(true);TestTrue(TEXT("Controller hint mode"),H.Controller());H.SetController(false);TestFalse(TEXT("Keyboard hint mode"),H.Controller());
	for(int32 I=0;I<120;++I)H.Tick(1.f/60,false,false,true,false);
	TestEqual(TEXT("Held entry trigger cannot score"),H.Treffer(),0);
	H.Tick(.02f,false,false,false,false); // release to arm
	auto Hit=[&](FKzTraining& T)
	{
		for(int32 I=0;I<3000&&FMath::Abs(T.Marke()-T.ZielMitte())>.008f;++I)T.Tick(.002f,false,false,false,false);
		T.Tick(.002f,false,false,true,false);
	};
	Hit(H);TestEqual(TEXT("First center hit succeeds"),H.Treffer(),1);
    TestEqual(TEXT("Perfect triggers exactly one cue"),H.TrefferTon(0),2);
    TestEqual(TEXT("No repeated cue without new success"),H.TrefferTon(H.Treffer()),0);
    TestTrue(TEXT("First hit narrows half-width by .004"),FMath::IsNearlyEqual(H.Fenster(),.151f,1.e-5f));
    TestEqual(TEXT("Marker period always 2.2 seconds"),H.Takt(),2.2f);
    FKzTraining Good;Good.Start(false,0);Good.Tick(.01f,false,false,false,false);
    for(int32 I=0;I<3000&&Good.Marke()<Good.ZielMitte()-Good.Fenster()*.65f;++I)Good.Tick(.002f,false,false,false,false);
    Good.Tick(.002f,false,false,true,false);
    TestEqual(TEXT("Good triggers distinct one-shot cue"),Good.TrefferTon(0),1);
    TestEqual(TEXT("Good repeat cue blocked"),Good.TrefferTon(Good.Treffer()),0);
    FKzTraining Ten;Ten.Start(false,0);Ten.Tick(.01f,false,false,false,false);
    int32 SweepDone=-1;float Tm=0;
    for(int32 I=0;I<660;++I){const float D=1.f/60,Next=Tm+D,P=FMath::Fmod(Next/Ten.Takt(),1.f),M=P<=.5f?2*P:2*(1-P);const int32 Sweep=FMath::FloorToInt32(Next/(Ten.Takt()*.5f));const bool Press=Sweep!=SweepDone&&FMath::Abs(M-Ten.ZielMitte())<.02f;if(Press)SweepDone=Sweep;Ten.Tick(D,false,false,Press,false);Tm=Next;}
    TestTrue(TEXT("Target shrinks at .004 per successful rep"),Ten.Treffer()>=8&&FMath::IsNearlyEqual(Ten.Fenster(),FMath::Max(.055f,.155f-.004f*Ten.Treffer()),1.e-5f));
	TestTrue(TEXT("First perfect rep XP"),H.TakeXP()>=12);
	for(int32 I=0;I<240;++I)H.Tick(1.f/60,false,false,true,false);
	TestEqual(TEXT("Held lift never repeats"),H.Treffer(),1);TestEqual(TEXT("Held click grants no extra XP"),H.TakeXP(),0);
	TestEqual(TEXT("Skipped sweeps break combo"),H.Serie(),0);
	H.Tick(.02f,false,false,false,false);
	for(int32 I=0;I<1000&&H.Marke()>.05f;++I)H.Tick(.003f,false,false,false,false);
	const int32 Before=H.Fehler(); const float Mitte=H.ZielMitte();
	H.Tick(.003f,false,false,true,false);
	TestTrue(TEXT("Off-target press records miss"),H.Fehler()>Before);
	TestEqual(TEXT("Miss never moves zone"),H.ZielMitte(),Mitte);TestEqual(TEXT("Miss yields no XP"),H.TakeXP(),0);
	H.Cancel();TestFalse(TEXT("Manual cancel leaves mode"),H.Aktiv());
	FKzTraining High;High.Start(false,24);High.Tick(.01f,false,false,false,false);
	const float OldF=High.Fenster();const float Rate=High.Takt();
	Hit(High);TestTrue(TEXT("Late-rank perfect rep hittable"),High.Treffer()==1);TestTrue(TEXT("Shrinks but remains fair"),High.Fenster()>=.055f && High.Fenster()<OldF);
	High.SetProgress(25,0,500);TestEqual(TEXT("Marker speed constant at cap"),High.Takt(),Rate);TestTrue(TEXT("Reached cap enters result"),High.Ergebnis());
	TestTrue(TEXT("Earned XP retained on result"),High.TakeXP()>0);TestEqual(TEXT("XP consumed only once"),High.TakeXP(),0);
	High.Tick(3.f,false,false,false,false);TestFalse(TEXT("Result closes"),High.Aktiv());
	FKzTraining L;L.Start(true,0);L.Tick(0,false,false,false,false);TestTrue(TEXT("Ready countdown"),L.Countdown()>0);
	L.Tick(.01f,true,false,false,false);TestEqual(TEXT("W begins treadmill immediately"),L.Countdown(),0.f);
	TestEqual(TEXT("One key down grants one step"),L.Treffer(),1);TestEqual(TEXT("Treadmill never triggers barbell hit cue"),L.TrefferTon(0),0);
	for(int32 I=0;I<120;++I)L.Tick(1.f/60,true,false,false,false);
	TestEqual(TEXT("Held movement cannot generate extra steps"),L.Treffer(),1);
	L.Tick(.01f,false,false,false,true);TestFalse(TEXT("Escape cancels treadmill"),L.Aktiv());
	TestTrue(TEXT("Partial XP preserved through cancellation"),L.TakeXP()>0);TestEqual(TEXT("Partial XP only delivered once"),L.TakeXP(),0);
	FKzTraining A;A.Start(true,0);A.Tick(.01f,false,false,false,false);
	const float Initial=A.BeltPosition();A.Tick(-1,false,false,false,false);TestEqual(TEXT("Negative delta ignored"),A.BeltPosition(),Initial);
	for(int32 I=0;I<600;++I)A.Tick(1.f/60,false,I%9==0,false,false);
	TestEqual(TEXT("S is not a step or alternate input"),A.Treffer(),0);TestEqual(TEXT("No passive treadmill XP"),A.TakeXP(),0);TestFalse(TEXT("Idle treadmill auto closes after fall"),A.Aktiv());
	FKzTraining Focus;Focus.Start(false,0);Focus.Tick(.01f,false,false,false,false);Hit(Focus);Focus.Tick(.02f,false,false,false,false,false);
	TestFalse(TEXT("Focus loss cancels instead of failing"),Focus.Aktiv());TestTrue(TEXT("Focus loss retains earned reward"),Focus.TakeXP()>0);
	return true;
}
#endif