#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "KzLogik.h"
#include "KzTraining.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzPlayerTrainingQA,"Niete.PlayerTraining",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzPlayerTrainingQA::RunTest(const FString&)
{
 FKzStand H;H.Train[0]=10;H.TrainXP[0]=17;H.Train[1]=5;H.TrainXP[1]=9;
 const FString K1=FString::ChrN(40,'a'),K2=FString::ChrN(40,'b');
 FKzPlayerTraining G1,G2;TestEqual(TEXT("guest first level"),G1.Award(0,100),1);TestEqual(TEXT("guest partial"),G1.XP[0],10);
 TestEqual(TEXT("other guest remains zero"),G2.Level[0],0);G2.Award(1,35);
 H.GuestTrain.Add(K1,G1);H.GuestTrain.Add(K2,G2);
 const FString Saved=H.Packen();FKzStand Restored;TestTrue(TEXT("save reloads"),Restored.Laden(Saved));
 TestEqual(TEXT("host solo strength unchanged"),Restored.Train[0],10);TestEqual(TEXT("host partial XP unchanged"),Restored.TrainXP[0],17);
 TestEqual(TEXT("separate guest entries"),Restored.GuestTrain.Num(),2);
 if(const FKzPlayerTraining* P=Restored.GuestTrain.Find(K1)){TestEqual(TEXT("first guest rank"),P->Level[0],1);TestEqual(TEXT("first guest endurance independent"),P->XP[1],0);}else AddError(TEXT("first guest missing"));
 if(const FKzPlayerTraining* P=Restored.GuestTrain.Find(K2)){TestEqual(TEXT("second guest rank independent"),P->Level[0],0);TestEqual(TEXT("second guest run XP"),P->XP[1],35);}else AddError(TEXT("second guest missing"));
 const FString Wire=H.Packen(nullptr,true);FKzStand W;TestTrue(TEXT("shared snapshot reloads"),W.Laden(Wire,true));
 TestFalse(TEXT("guest identifiers not broadcast"),Wire.Contains(K1)||Wire.Contains(K2));TestEqual(TEXT("no host strength in world snapshot"),W.Train[0],0);TestEqual(TEXT("no guest map in snapshot"),W.GuestTrain.Num(),0);
 TestTrue(TEXT("legacy solo save accepted"),W.Laden(FKzStand().Packen()));
 FKzStand Player=H;Player.Train[0]=G1.Level[0];Player.Train[1]=G1.Level[1];TestTrue(TEXT("guest hand tempo own rank"),Player.HandTempo()<H.HandTempo());TestTrue(TEXT("guest gait own rank"),Player.GehTempo()<H.GehTempo());
 FKzTraining Local,Server;Local.Start(false,0);Server.Start(false,0);FKzPlayerTraining LocalP,ServerP;
 for(int32 I=0;I<800;++I){const bool Lift=FMath::Abs(Local.Marke()-Local.ZielMitte())<.045f;
   const int32 F=KzTrainWire::Frame(.016f,false,false,Lift,false,true);float Dt;uint8 B;
   if(!KzTrainWire::Decode(F,Dt,B)){AddError(TEXT("valid frame rejected"));break;}
   Local.SetProgress(LocalP.Level[0],LocalP.XP[0],FKzPlayerTraining::Goal(LocalP.Level[0]));Server.SetProgress(ServerP.Level[0],ServerP.XP[0],FKzPlayerTraining::Goal(ServerP.Level[0]));
   Local.Tick(Dt,B&1,B&2,B&4,B&8,B&16);Server.Tick(Dt,B&1,B&2,B&4,B&8,B&16);
   LocalP.Award(0,Local.TakeXP());ServerP.Award(0,Server.TakeXP());
 }
 TestTrue(TEXT("actual training inputs earn XP"),LocalP.Level[0]>0||LocalP.XP[0]>0);TestEqual(TEXT("replay same rank"),ServerP.Level[0],LocalP.Level[0]);TestEqual(TEXT("replay same XP"),ServerP.XP[0],LocalP.XP[0]);
 float Bad;uint8 Flags;TestFalse(TEXT("invalid delta rejected"),KzTrainWire::Decode(130000,Bad,Flags));TestFalse(TEXT("invalid flags rejected"),KzTrainWire::Decode(32<<KzTrainWire::TimeBits,Bad,Flags));
 return true;
}
#endif
