#include "KzTraining.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzTrainingComboReset,"Niete.TrainingComboReset",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzTrainingComboReset::RunTest(const FString&)
{
 for(const int32 Rank:{0,24})
 {
  FKzTraining T;TestTrue(TEXT("Start bench"),T.Start(false,Rank));T.Tick(0,false,false,false,false);
  const float Base=T.Fenster(),Period=T.Takt();constexpr float D=1.f/120.f;
  float Time=0;int32 Last=-1;
  auto Sweep=[&](){return FMath::FloorToInt32((Time+D)/(Period*.5f));};
  auto Marker=[&](){const float P=FMath::Fmod((Time+D)/Period,1.f);return P<=.5f?2*P:2*(1-P);};
  auto Step=[&](bool Press){if(Press)Last=Sweep();T.Tick(D,false,false,Press,false);Time+=D;};
  auto Hit=[&](){
   const int32 Reps=T.Treffer();
   for(int32 I=0;I<400&&T.Treffer()==Reps;++I)Step(Sweep()!=Last&&FMath::Abs(Marker()-T.ZielMitte())<.015f);
   return T.Treffer()==Reps+1;
  };
  for(int32 I=1;I<=12;++I){TestTrue(TEXT("Accurate rep"),Hit());TestEqual(TEXT("Streak counts from current series"),T.Serie(),I);TestTrue(TEXT("Streak shrinks .004 and stays within minimum"),FMath::IsNearlyEqual(T.Fenster(),FMath::Max(.055f,Base-.004f*I),.00001f));}
  const int32 Reps=T.Treffer(),Earned=T.SessionXP(),MissBefore=T.Fehler();
  TestEqual(TEXT("Persistent combo label at hit"),T.ComboText().Right(3),FString(TEXT("x12")));
  // Feedback expires before the next unplayed sweep is complete.
  for(int32 I=0;I<108;++I)Step(false);
  TestEqual(TEXT("Transient hit feedback expires"),T.Feedback(),0);
  TestEqual(TEXT("Combo stays visible after feedback expires"),T.ComboText().Right(3),FString(TEXT("x12")));
  const int32 Paid=T.TakeXP();TestEqual(TEXT("Collected XP matches all hits"),Paid,Earned);
  // Press outside the zone in the current, not-yet-attempted sweep.
  for(int32 I=0;I<120&&!(Sweep()!=Last&&FMath::Abs(Marker()-T.ZielMitte())>T.Fenster()+.015f);++I)Step(false);
  TestTrue(TEXT("Outside-zone fixture"),Sweep()!=Last&&FMath::Abs(Marker()-T.ZielMitte())>T.Fenster()+.015f);
  Step(true);
  TestEqual(TEXT("Bad press starts combo at zero"),T.Serie(),0);
  TestEqual(TEXT("Explicit miss recorded once"),T.Fehler(),MissBefore+1);
  TestEqual(TEXT("Miss keeps total repetitions"),T.Treffer(),Reps);
  TestEqual(TEXT("Miss keeps session XP"),T.SessionXP(),Earned);
  TestEqual(TEXT("Miss earns no additional XP"),T.TakeXP(),0);
  TestTrue(TEXT("Miss restores full starting target for rank"),FMath::IsNearlyEqual(T.Fenster(),Base,.00001f));
  TestTrue(TEXT("Restored target stays inside meter"),T.ZielMitte()-T.Fenster()>=.039f&&T.ZielMitte()+T.Fenster()<=.961f);
  TestTrue(TEXT("Combo zero remains visible"),T.ComboText().EndsWith(TEXT("x0")));
  TestTrue(TEXT("Next hit begins a fresh combo"),Hit());TestEqual(TEXT("Fresh hit shows one"),T.Serie(),1);
  TestTrue(TEXT("Fresh hit narrows one step"),FMath::IsNearlyEqual(T.Fenster(),FMath::Max(.055f,Base-.004f),.00001f));
  TestEqual(TEXT("No old combo bonus carried"),T.TakeXP(),12);
  for(int32 I=0;I<3;++I)TestTrue(TEXT("Fresh combo builds again"),Hit());
  const int32 PreSkip=T.SessionXP(),SkipReps=T.Treffer(),SkipMiss=T.Fehler();
  for(int32 I=0;I<400&&T.Fehler()==SkipMiss;++I)Step(false);
  TestEqual(TEXT("Skipping a sweep also resets streak"),T.Serie(),0);
  TestTrue(TEXT("Skipping a sweep also restores width"),FMath::IsNearlyEqual(T.Fenster(),Base,.00001f));
  TestEqual(TEXT("Skipping retains reps"),T.Treffer(),SkipReps);
  TestEqual(TEXT("Skipping retains earned XP"),T.SessionXP(),PreSkip);
  TestEqual(TEXT("Cursor speed does not change"),T.Takt(),Period);
  TestTrue(TEXT("Training continues after miss"),T.Running());
 }
 return true;
}
#endif
