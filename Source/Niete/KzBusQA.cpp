#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "KzBusSeats.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzBusSeatsQA,"Niete.BusSeats",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzBusSeatsQA::RunTest(const FString&)
{
 TArray<int32>S;S.Init(INDEX_NONE,KzBusSeats::Max);
 for(int32 I=0;I<KzBusSeats::Max;++I){TestEqual(TEXT("unique sequential seat"),KzBusSeats::Reserve(S,100+I),I);}
 TestEqual(TEXT("capacity"),KzBusSeats::Occupied(S),8);
 TestEqual(TEXT("no ninth occupant"),KzBusSeats::Reserve(S,999),INDEX_NONE);
 TestEqual(TEXT("same rider does not duplicate"),KzBusSeats::Reserve(S,103),3);
 TestEqual(TEXT("invalid id rejected"),KzBusSeats::Reserve(S,-1),INDEX_NONE);
 S[0]=INDEX_NONE; TestTrue(TEXT("remaining passenger takes wheel"),KzBusSeats::Promote(S));
 TestEqual(TEXT("new driver"),S[0],101);TestEqual(TEXT("previous place vacated"),S[1],INDEX_NONE);
 TestEqual(TEXT("free place reusable"),KzBusSeats::Reserve(S,999),1);
 TestFalse(TEXT("existing driver cannot be displaced"),KzBusSeats::Promote(S));return true;
}
#endif
