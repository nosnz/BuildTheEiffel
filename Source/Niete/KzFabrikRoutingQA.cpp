#include "KzLogik.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzFabrikRoutingQA,"Niete.FabrikRouting",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzFabrikRoutingQA::RunTest(const FString&)
{
	using namespace Kz;
	FKzStand S;S.Netz();
	// One iron source, twelve real splitter outputs, and one incompatible
	// branch + an unfinished branch. Model real routes, not fabricated Li.Nach.
	auto Machine=[&](int32 T,int32 X,int32 Y){FKzMaschine M;M.T=T;M.X=X;M.Y=Y;M.L=0;return S.Masch.Add(M);};
	const int32 Src=Machine(WOfen,15,2);
	TArray<int32> Good;
	for(int32 Y=6;Y<=36;Y+=6){Good.Add(Machine(WNiete,12,Y));Good.Add(Machine(WPlatte,18,Y));}
	const int32 Bad=Machine(WKohle,18,40);
	for(int32 Y=4;Y<=40;++Y)S.Band[Y*BX+15]=2; // +Y
	for(int32 Y=6;Y<=36;Y+=6){S.Band[Y*BX+15]=5;S.Band[Y*BX+14]=3;S.Band[Y*BX+16]=1;}
	// Dead-end branch at Y=39; incompatible coal delivery at Y=40.
	S.Band[39*BX+15]=5;S.Band[39*BX+14]=3;
	S.Band[40*BX+15]=5;S.Band[40*BX+16]=1;
	S.Netz();
	const FKzLinie* L=S.Linien.FindByPredicate([&](const FKzLinie& A){return A.Von==Src;});
	TestNotNull(TEXT("Source discovered through actual grid"),L);if(!L)return false;
	TestEqual(TEXT("Splitter discovers all 12 valid + 1 invalid destinations"),L->Nach.Num(),13);
	for(int32 I:Good)TestTrue(FString::Printf(TEXT("Destination %d reachable"),I),L->Nach.Contains(I));
	TestTrue(TEXT("Incompatible endpoint is physically connected"),L->Nach.Contains(Bad));
	auto Cell=[&](int32 X,int32 Y){return L->Zellen.FindByPredicate([&](const FKzLinie::FZelle& Z){return Z.C==Y*BX+X;});};
	for(int32 Y=6;Y<=36;Y+=6)
	{
		const auto* A=Cell(14,Y);const auto* B=Cell(16,Y);
		TestTrue(FString::Printf(TEXT("Both good branches at row %d animate cargo"),Y),A&&A->bNutzbar&&B&&B->bNutzbar);
	}
	const auto* D=Cell(14,39);const auto* I=Cell(16,40);
	TestTrue(TEXT("Unfinished branch retained but cargo hidden"),D&&!D->bNutzbar);
	TestTrue(TEXT("Incompatible branch retained but cargo hidden"),I&&!I->bNutzbar);
	S.Masch[Src].Aus=FKzZahl(100);
	const double Before=S.Masch[Src].Aus.Num();
	S.Fliess(1.0);
	double Sum=0;for(int32 T:Good){const double Q=S.Masch[T].Ein[0].Num();TestTrue(FString::Printf(TEXT("All destination %d receive iron (including #9+)"),T),Q>0);Sum+=Q;}
	TestTrue(TEXT("Incompatible destination receives no iron"),S.Masch[Bad].Ein[0].M<=0);
	TestTrue(TEXT("Split transfer conserves material"),FMath::IsNearlyEqual(Before-S.Masch[Src].Aus.Num(),Sum,1e-8));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzRohRoutingQA,"Niete.WarehouseRouting",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzRohRoutingQA::RunTest(const FString&)
{
 using namespace Kz;FKzStand S;S.Netz();S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);const int32 Of=12*BX+19;
 TestTrue("Place actual compatible furnace",S.BaueM(WOfen,Of));if(S.Masch.Num()<2)return false;
 S.Fuhre[0][0]=S.AutoMax()*.40;S.Fuhre[0][1]=S.AutoMax()*.2;const double Ore=S.Fuhre[0][0].Num(),Coal=S.Fuhre[0][1].Num();for(int32 I=0;I<12;++I)S.LadeAus();
 TestTrue("Real truck cargo unloaded into warehouses",FMath::IsNearlyEqual(S.Lager[4].Num(),Ore,1e-8)&&FMath::IsNearlyEqual(S.Lager[5].Num(),Coal,1e-8));
 TestTrue("Connect actual ore port to furnace",S.BaueBand(RohQuelle0,Of));TestTrue("Connect actual coal port to furnace",S.BaueBand(RohQuelle0+1,Of));
 TestTrue("Only explicit warehouse outlets activated",S.RohAus[0]&&S.RohAus[1]);
 for(int32 I=0;I<50;++I)S.Fliess(.1);const double Iron=S.Masch[1].Aus.Num();
 TestTrue("Actual furnace makes iron from warehouse cargo",Iron>0&&S.Lager[4].Num()<Ore&&S.Lager[5].Num()<Coal);
 TestTrue("Ore conserved including furnace consumption",FMath::IsNearlyEqual(S.Lager[4].Num()+S.Masch[1].Ein[4].Num()+Iron,Ore,1e-8));
 TestTrue("Coal conserved including furnace consumption",FMath::IsNearlyEqual(S.Lager[5].Num()+S.Masch[1].Ein[5].Num()+.5*Iron,Coal,1e-8));
 FKzStand Reload;TestTrue("Explicit outlet save loads",Reload.Laden(S.Packen())&&Reload.RohAus[0]&&Reload.RohAus[1]);TestTrue("Outlet topology stable after save",Reload.NetzNr==S.NetzNr&&Reload.Linien.Num()==S.Linien.Num());
 FKzStand Legacy=S;Legacy.RohAus[0]=Legacy.RohAus[1]=false;Legacy.Netz();FKzStand LoadedOld;TestTrue("Old saves load without opt-in",LoadedOld.Laden(Legacy.Packen())&&!LoadedOld.RohAus[0]&&!LoadedOld.RohAus[1]);const double Before=LoadedOld.Lager[4].Num();LoadedOld.Fliess(.5);TestTrue("Old belt at outlet never drains raw stock",FMath::IsNearlyEqual(LoadedOld.Lager[4].Num(),Before,1e-10));
 TestTrue("Removing first ore belt disconnects explicitly",Reload.Reiss(RohEinlass(0))&&!Reload.RohAus[0]);
 FKzStand Split;Split.Netz();Split.WerkZelle[0]=8*BX+10;Split.WerkZelle[1]=34*BX+10;Split.Teile=FKzZahl(100);Split.Geld=FKzZahl(1e9);
 auto Machine=[&](int32 T,int32 X,int32 Y){FKzMaschine M;M.T=T;M.X=X;M.Y=Y;M.L=0;return Split.Masch.Add(M);};
 const int32 One=Machine(WOfen,21,12),Two=Machine(WOfen,24,7),Bad=Machine(WNiete,25,15);
 TArray<int32> Route;TestFalse("Incompatible direct recipe rejected",Split.Weg(RohQuelle0,15*BX+25,Route));
 Split.RohAus[0]=true;for(int32 X=26;X<=29;++X)Split.Band[12*BX+X]=3;Split.Band[12*BX+25]=5;Split.Band[12*BX+24]=3;Split.Band[12*BX+23]=3;
 for(int32 Y=9;Y<=11;++Y)Split.Band[Y*BX+25]=4;Split.Band[13*BX+25]=2;Split.Netz();Split.Lager[4]=FKzZahl(10);
 const FKzLinie* L=Split.Linien.FindByPredicate([](const FKzLinie& Li){return Li.Von==-1;});TestTrue("Splitter sees both furnaces and incompatible press",L&&L->Nach.Contains(One)&&L->Nach.Contains(Two)&&L->Nach.Contains(Bad));
 Split.Fliess(1);const double Q1=Split.Masch[One].Ein[4].Num(),Q2=Split.Masch[Two].Ein[4].Num();TestTrue("Both compatible branches receive actual warehouse ore",Q1>0&&Q2>0);TestTrue("Incompatible branch gets zero",Split.Masch[Bad].Ein[4].M==0);TestTrue("Split conservation",FMath::IsNearlyEqual(Split.Lager[4].Num()+Q1+Q2,10.,1e-9));
 Split.Masch[One].Ein[4]=Split.Puffer(Split.Masch[One]);Split.Masch[Two].Ein[4]=Split.Puffer(Split.Masch[Two]);const double Rem=Split.Lager[4].Num();Split.Fliess(1);TestTrue("Full compatible buffers do not drain warehouse",FMath::IsNearlyEqual(Split.Lager[4].Num(),Rem,1e-10));return true;
}
#endif