#include "KzLogik.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzMachineRotationQA,"Niete.MachineRotation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzMachineRotationQA::RunTest(const FString&)
{
 using namespace Kz;
 FKzStand S;S.Netz();S.Teile=FKzZahl(100);S.Geld=FKzZahl(1e9);
 const int32 F=21*BX+19,P=13*BX+12;
 TestTrue(TEXT("Machine placement accepts selected quarter turn"),S.BaueM(WOfen,F,1)&&S.BaueM(WNiete,P,3));
 const int32 A=S.MaschineBei(F),B=S.MaschineBei(P);
 if(A<=0||B<=0)return false;
 TestTrue(TEXT("Actual selected orientation at both machines"),S.Masch[A].Dreh==1&&S.Masch[B].Dreh==3);
 TestTrue(TEXT("Valid conveyor established"),S.BaueBand(F,P));if(!S.Linien.Num())return false;
 const uint32 Nr=S.NetzNr;const FKzZahl Geld=S.Geld;S.Masch[A].Aus=FKzZahl(2);S.Linien[0].Lauf=4.2f;
 for(int32 D=0;D<4;++D){TestTrue(TEXT("Rotation in place succeeds and is free"),S.Schieb(F,F,D)&&S.Masch[A].Dreh==D&&S.Geld.Num()==Geld.Num());TestTrue(TEXT("No conveyor rebuild, same active visual phase/stock"),S.NetzNr==Nr&&S.Linien[0].Lauf==4.2f&&S.Masch[A].Aus.Num()==2.);TestTrue(TEXT("All nine occupied cells stay occupied by this machine"),S.MaschineBei(F-BX-1)==A&&S.MaschineBei(F+BX+1)==A);}
 TestFalse(TEXT("Bad rotation rejected"),S.Schieb(F,F,4));TestFalse(TEXT("Rotation cannot commit overlapping relocation"),S.Schieb(F,P,1));TestTrue(TEXT("Failed move preserved orientation and location"),S.Masch[A].Dreh==3&&S.MaschineBei(F)==A);
 const int32 Forge=S.WerkZelle[0],Bench=S.WerkZelle[1];TestTrue(TEXT("Both manual stations rotate where placed"),S.Schieb(Forge,Forge,1)&&S.Schieb(Bench,Bench,2)&&S.WerkDreh[0]==1&&S.WerkDreh[1]==2);
 const int32 Dest=32*BX+15;TestTrue(TEXT("Station move preserves orientation if unspecified"),S.Schieb(Bench,Dest)&&S.WerkDreh[1]==2&&S.WerkZelle[1]==Dest);
 FKzStand N;TestTrue(TEXT("Save and replicated snapshot preserve angles"),N.Laden(S.Packen())&&N.Masch[A].Dreh==3&&N.Masch[B].Dreh==3&&N.WerkDreh[0]==1&&N.WerkDreh[1]==2&&N.WerkZelle[1]==Dest);
 FString Text;const FString Packed=S.Packen();TArray<FString> Lines;Packed.ParseIntoArrayLines(Lines);for(FString L:Lines){if(L.StartsWith(TEXT("WerkDreh "))||L.StartsWith(TEXT("HandStations "))||L.StartsWith(TEXT("HandStaff2 "))||L.StartsWith(TEXT("HandStaffLive2 "))||L.StartsWith(TEXT("Ende ")))continue;if(L.StartsWith(TEXT("Masch "))){int32 I=0;if(L.FindLastChar(TCHAR(' '),I))L=L.Left(I);}Text+=L+TEXT("\n");}Text+=FString::Printf(TEXT("Ende %u\n"),FCrc::StrCrc32(*Text));FKzStand Legacy;TestTrue(TEXT("Legacy saves without orientation read default zero"),Legacy.Laden(Text)&&Legacy.Masch[A].Dreh==0&&Legacy.WerkDreh[0]==0&&Legacy.WerkDreh[1]==0);
 int32 Art,Von,Dreh;for(int32 Q=0;Q<4;++Q)TestTrue(TEXT("Host decodes exactly the guest-selected move orientation"),BauNetzLesen(BauNetzKodieren(BaSchieb,F,Q),P,Art,Von,Dreh)&&Art==BaSchieb&&Von==F&&Dreh==Q);
 TestTrue(TEXT("Old network command still has no explicit rotation"),BauNetzLesen(BauNetzKodieren(BaSchieb,F),P,Art,Von,Dreh)&&Dreh==-1);
 TestFalse(TEXT("Reject invalid rotate command or fixed-ramp rotation"),BauNetzLesen(BauNetzKodieren(BaSchieb,F,4),P,Art,Von,Dreh)||BauNetzLesen(BauNetzKodieren(WErz,F,1),P,Art,Von,Dreh));
 TestTrue(TEXT("Warehouse virtual source survives command encoding"),BauNetzLesen(BauNetzKodieren(BaBand,RohQuelle0),F,Art,Von,Dreh)&&Art==BaBand&&Von==RohQuelle0&&Dreh==-1);
 return true;
}
#endif