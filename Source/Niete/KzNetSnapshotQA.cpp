#include "KzNetSnapshot.h"
#include "KzLogik.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzNetSnapshotQA,"Niete.NetSnapshot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzNetSnapshotQA::RunTest(const FString&)
{
    FKzStand Host; Host.GartenNeu(4);Host.Netz();
    Host.Tief[20*Kz::GN+20]=100; // force original FString's wide serialization
    Host.Geld=FKzZahl(1234.56789);Host.Lager[4]=FKzZahl(7.8912345);
    int32 Count=0;FRandomStream Random(182);
    constexpr int32 W=FKzStand::MineWidthCells;
    for(int32 Y=2;Y<W-2 && Count<FKzStand::MineMaxSpans;++Y)
    for(int32 X=2;X<W-2 && Count<FKzStand::MineMaxSpans;++X)
    {
        auto& A=Host.MineAir.FindOrAdd(Y*W+X);
        for(int32 I=0;I<3&&Count<FKzStand::MineMaxSpans;++I,++Count)
        { const int32 B=I*300+Random.RandRange(10,100);A.Add(FIntPoint(B,B+Random.RandRange(1,100))); }
    }
    TestEqual("Full supported 4096-span mine",Count,FKzStand::MineMaxSpans);
    const FString Original=Host.Packen(nullptr,true);
    TestTrue("Previous wide wire is above 64 KiB",Original.Len()*2>65536);
    FString Wire,Text;
    if(!TestTrue("Full mine lossless compression",KzNetSnapshot::Encode(Original,Wire)))return false;
    TestTrue("Network payload under 48 KiB",Wire.Len()<=KzNetSnapshot::MaxWire);
    TestTrue("Payload is ASCII",FCString::IsPureAnsi(*Wire));
    TestTrue("Full decompression",KzNetSnapshot::Decode(Wire,Text));
    TestEqual("Exact host text",Text,Original);
    FKzStand Guest;
    if(!TestTrue("Guest loads real authoritative snapshot",Guest.Laden(Text,true)))return false;
    TestEqual("Terrain digest",Guest.MineAirHash(),Host.MineAirHash());
    TestEqual("Inventory",Guest.Lager[4].Num(),Host.Lager[4].Num());
    TestEqual("Money",Guest.Geld.Num(),Host.Geld.Num());
    TestTrue("Legacy snapshot decoder",KzNetSnapshot::Decode(Original,Text));
    TestEqual("Legacy exact",Text,Original);
    TestFalse("Reject non-text payload",KzNetSnapshot::Decode(TEXT("other"),Text));
    TestFalse("Reject oversize decompression request",KzNetSnapshot::Decode(TEXT("KZ1:999999:AAAA"),Text));
    TestFalse("Reject invalid length",KzNetSnapshot::Decode(TEXT("KZ1:-1:AAAA"),Text));
    TestFalse("Reject truncated payload",KzNetSnapshot::Decode(Wire.Left(Wire.Len()/2),Text));
    TestFalse("Failed decode leaves no partial output",!Text.IsEmpty());
    TestFalse("Oversized input refused",KzNetSnapshot::Encode(FString::ChrN(KzNetSnapshot::MaxPlain+1,'A'),Wire));
    return true;
}
#endif
