// Multiplayer shared Zuk/Ente; the listen host alone advances the existing drive physics.
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzKlang.h"
#include "KzHoer.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "HAL/PlatformMisc.h"

bool AKzSteuerung::BusAktiv() const {return Netz&&Netz->Bus.bAktiv;}

void AKzSteuerung::BusInit()
{
 if(!Offen()||!Netz||Netz->Bus.bAktiv)return;
 // These three existing diagnostics intentionally teleport participants and use
 // synthetic parked-car fixtures. They still exercise their original subsystems.
 // KzBusNetQA below instead tests the real shared-car movement and passengers.
 if(bHostTest&&(FParse::Param(FCommandLine::Get(),TEXT("KzMineNetQA"))||FParse::Param(FCommandLine::Get(),TEXT("KzPlotStaffNetQA"))||FParse::Param(FCommandLine::Get(),TEXT("KzWinchNetQA"))))return;
 FKzBusNet& B=Netz->Bus; B.bAktiv=true; B.Zone=InMine()?1:0; B.Ort=AKzWelt::WagenO[B.Zone]; B.Dreh=AKzWelt::WagenG[B.Zone];
 B.Haenger=AKzWelt::HaengO[B.Zone];B.HaengerDreh=AKzWelt::HaengG[B.Zone];
 // Older saves can have cargo in both legacy location bins. Preserve every unit;
 // now they represent one physical vehicle and only its current bin is used.
 for(int32 I=0;I<2;++I){S.Fuhre[B.Zone][I]=S.Fuhre[B.Zone][I]+S.Fuhre[1-B.Zone][I];S.Fuhre[1-B.Zone][I]=FKzZahl();}
 S.bFrachtAutoMine=B.Zone==1;StandT=0;
 if(bFahrt&&MeineId()>=0){KzBusSeats::Reserve(B.Sitze,MeineId()); B.Tempo=FahrV;B.LenkInput=FahrL;}
 ++B.Revision;BusAnwenden();
}

void AKzSteuerung::BusLokaleEingabe(float Dt,float Gas,float Le,bool bBremse)
{
 if(BusSitz!=0)return;
 Gas=FMath::Clamp(Gas,-1.f,1.f);Le=FMath::Clamp(Le,-1.f,1.f);
 if(Offen()){BusEingabe=FVector2D(Gas,Le);bBusBremse=bBremse;BusEingabeZeit=FPlatformTime::Seconds();}
 else if(Gast()&&(BusSendeT-=Dt)<=0){BusSendeT=.05f;ServerBusEingabe(Gas,Le,bBremse);}
}

void AKzSteuerung::ServerBusEingabe_Implementation(float Gas,float Le,bool bBremse)
{
 AKzSteuerung* C=Chef();
 if(!C||!C->BusAktiv()||C->Netz->Bus.Sitze[0]!=MeineId()||!FMath::IsFinite(Gas)||!FMath::IsFinite(Le))return;
 BusEingabe=FVector2D(FMath::Clamp(Gas,-1.f,1.f),FMath::Clamp(Le,-1.f,1.f));bBusBremse=bBremse;BusEingabeZeit=FPlatformTime::Seconds();
}

void AKzSteuerung::ClientBusNein_Implementation(uint8 Grund)
{
 Ton((int32)EKzTon::Nein);
 if(Grund==1)Melde(TEXT("Kein Platz zum Aussteigen"),TEXT("Fahr ein kleines Stück weiter."),2);
 else if(Grund==2)Melde(TEXT("Das Auto ist voll"),FString(),2);
 else if(Grund==3)Melde(TEXT("Das Auto wartet nicht"),TEXT("Steig erst im Stillstand ein oder aus."),2);
}

void AKzSteuerung::BusRaus(int32 Revision,const FVector& P,bool bSofort)
{
 if(Revision<BusMinRevision)return;
 BusMinRevision=Revision;BusSitz=INDEX_NONE;bFahrt=false;FahrV=FahrL=0;AutoT=-1;VZ=0;bBoden=true;
 if(!bSofort){Pos=P;Laut(EKzLaut::Tuer);}
 if(Welt){Welt->bImAuto=false;Welt->Fuesse=Pos*100;Welt->Augen=(Pos+FVector(0,0,1.12))*100;}
}
void AKzSteuerung::ClientBusAus_Implementation(int32 Revision,FVector P,bool bSofort){BusRaus(Revision,P,bSofort);}

void AKzSteuerung::ServerBusSitz_Implementation(bool bEin,bool bSofort)
{
 AKzSteuerung* C=Chef();if(!C||!C->BusAktiv()||C->Platz<0||MeineId()<0)return;
 FKzBusNet& B=C->Netz->Bus;const int32 Id=MeineId();const int32 Sitz=KzBusSeats::Find(B.Sitze,Id);
 auto Nein=[&](uint8 Grund){if(C==this)ClientBusNein_Implementation(Grund);else ClientBusNein(Grund);};
 const bool bStill=B.Reise<0&&FMath::Abs(B.Tempo)<=3;
 if(bEin){
  if(Sitz>=0)return;
  const FVector P=C==this?C->Pos:Fern.Ort;
  if(!bStill||P.ContainsNaN()||(P.X>4000)!=(B.Zone==1)||FMath::Abs(P.Z-B.Ort.Z)>1.5||FVector::Dist2D(P,B.Ort)>3.8){Nein(3);return;}
  if(KzBusSeats::Reserve(B.Sitze,Id)<0){Nein(2);return;}
  BusEingabe=FVector2D::ZeroVector;BusEingabeZeit=0;bBusBremse=false;
  if(B.Zone==1)MinePlotReservation=C->S.MinePlotActive;
  ++B.Revision;Fern.Ort=B.Ort;Fern.Dreh=B.Dreh;Fern.Hand=16;
  if(C==this)C->BusAnwenden();
  return;
 }
 if(Sitz<0)return;
 // A client cannot force an exit while driving; force is local-host reset only.
 if(!bStill&&!(bSofort&&C==this)){Nein(3);return;}
 FVector Q=B.Ort;{
  TGuardValue<FVector> P0(C->Pos,B.Ort);
  if(!bSofort&&!C->FahrAusOrt(B.Zone==1,Q)){Nein(1);return;}
 }
 B.Sitze[Sitz]=INDEX_NONE;++B.Revision;
 Fern.Ort=Q;Fern.Dreh=B.Dreh;Fern.Hand=-1;BusEingabe=FVector2D::ZeroVector;BusEingabeZeit=0;
 if(Sitz==0){B.Tempo=0;B.LenkInput=B.Lenk=0;B.Nick=B.Roll=0;KzBusSeats::Promote(B.Sitze);}
 if(C==this)C->BusRaus(B.Revision,Q,bSofort);
 else ClientBusAus(B.Revision,Q,bSofort);
}

void AKzSteuerung::BusAnwenden()
{
 if(!BusAktiv()||!Welt)return;
 const FKzBusNet& B=Netz->Bus;
 // Hide the other region's legacy virtual car, including collisions, doors,
 // trailer and ore; only the session vehicle is visible and interactable.
 AKzWelt::SharedWagenOrt=B.Zone;
 AKzWelt::WagenO[1-B.Zone]=B.Zone?FVector(-10000,-10000,0):FVector(16000,-10000,0);
 AKzWelt::WagenG[1-B.Zone]=0;
 AKzWelt::HaengO[1-B.Zone]=AKzWelt::WagenO[1-B.Zone];
 AKzWelt::HaengG[1-B.Zone]=0;
 AKzWelt::WagenO[B.Zone]=B.Ort;AKzWelt::WagenG[B.Zone]=B.Dreh;
 AKzWelt::HaengO[B.Zone]=B.Haenger;AKzWelt::HaengG[B.Zone]=B.HaengerDreh;
 Welt->WagenLenk=B.Lenk;Welt->NickZ=B.Nick;Welt->RollZ=B.Roll;
 if(B.Revision<BusMinRevision)return;
 const int32 Sitz=KzBusSeats::Find(B.Sitze,MeineId());
 if(Sitz<0){
  if(BusSitz>=0){FVector P=AKzWelt::AutoOrt(B.Zone==1,3);P.Z=B.Ort.Z+.05;BusRaus(B.Revision,P,false);}
  return;
 }
 const bool bNeu=BusSitz<0;
 if(bNeu){HandAbbruch();BauAn(-1);Laut(EKzLaut::Tuer);Blick=FRotator(-10,B.Dreh,0);MausRuhe=9;}
 else if(InMine()!=(B.Zone==1)){Blick=FRotator(-10,B.Dreh,0);MausRuhe=9;}
 else Blick.Yaw=FRotator::NormalizeAxis(Blick.Yaw+FMath::FindDeltaAngleDegrees(BusLetzteDreh,B.Dreh));
 if(BusSitz!=Sitz){BusEingabe=FVector2D::ZeroVector;BusEingabeZeit=0;BusSendeT=0;}
 BusSitz=Sitz;BusLetzteDreh=B.Dreh;bFahrt=true;FahrV=B.Tempo;FahrL=B.LenkInput;Pos=B.Ort;AutoT=B.Reise;VZ=0;bBoden=true;
 if(Laeuft()&&MausRuhe>.9f&&FMath::Abs(FahrV)>1.5f&&Sitz==0){
   const float Dt=FMath::Min(GetWorld()->GetDeltaSeconds(),.1f);
   Blick.Yaw=FRotator::NormalizeAxis(Blick.Yaw+FMath::FindDeltaAngleDegrees((float)Blick.Yaw,B.Dreh)*FMath::Min(1.f,Dt*2.4f));
   Blick.Pitch=FMath::FInterpTo(Blick.Pitch,-10.,Dt,1.6f);
 }
 MausRuhe+=FMath::Min(GetWorld()->GetDeltaSeconds(),.1f);
 Welt->bImAuto=true;Welt->Fuesse=Pos*100;Welt->Blick=Blick;Welt->Augen=FahrKamera()*100;
}

void AKzSteuerung::BusTick(float Dt)
{
 if(!Offen()||!BusAktiv())return;
 FKzBusNet& B=Netz->Bus;Dt=FMath::Clamp(Dt,0.f,.1f);
 TMap<int32,AKzSteuerung*> Spieler;
 for(FConstPlayerControllerIterator I=GetWorld()->GetPlayerControllerIterator();I;++I)
   if(AKzSteuerung* C=Cast<AKzSteuerung>(I->Get());C&&C->MeineId()>=0)Spieler.Add(C->MeineId(),C);
 const int32 AlterFahrer=B.Sitze[0];
 bool bGeaendert=false;
 for(int32& Id:B.Sitze)if(Id>=0&&!Spieler.Contains(Id)){Id=INDEX_NONE;bGeaendert=true;}
 if(B.Sitze[0]<0&&KzBusSeats::Promote(B.Sitze))bGeaendert=true;
 if(bGeaendert)++B.Revision;
 if(AlterFahrer!=B.Sitze[0]){
  B.Tempo=B.Lenk=B.LenkInput=B.Nick=B.Roll=0;
  if(AKzSteuerung** Neu=Spieler.Find(B.Sitze[0])){(*Neu)->BusEingabeZeit=0;(*Neu)->BusEingabe=FVector2D::ZeroVector;}
 }
 // A zone crossing is executed once on the host. Passengers stay seated and
 // share the fade. A disconnect mid-crossing cannot repeat the cargo transfer.
 if(B.Reise>=0){
  const float Alt=B.Reise;B.Reise+=Dt;
  if(Alt<1.1f&&B.Reise>=1.1f){
   B.Zone=1-B.Zone;
   for(int32 I=0;I<2;++I){S.Fuhre[B.Zone][I]=S.Fuhre[B.Zone][I]+S.Fuhre[1-B.Zone][I];S.Fuhre[1-B.Zone][I]=FKzZahl();}
   S.bFrachtAutoMine=B.Zone==1;StandT=0;
   B.Ort=B.Zone==1?AKzWelt::MineO()+FVector(18.6,-62,.02):FVector(204,-24.6,.1);
   B.Dreh=B.Zone==1?90:180;
   AKzWelt::HaengPose(B.Ort,B.Dreh,B.Ort,true,B.Haenger,B.HaengerDreh);
   B.Tempo=0;B.Lenk=B.LenkInput=B.Nick=B.Roll=0;++B.Revision;
   for(int32 Id:B.Sitze)if(AKzSteuerung** C=Spieler.Find(Id))(*C)->MinePlotReservation=B.Zone==1?S.MinePlotActive:0;
  }
  if(B.Reise>2.1f)B.Reise=-1;
 }else if(AKzSteuerung** Fahrer=Spieler.Find(B.Sitze[0]);Fahrer&&Dt>0){
  AKzSteuerung* C=*Fahrer;
  const bool bFrisch=FPlatformTime::Seconds()-C->BusEingabeZeit<.35&&(C!=this||Laeuft());
  const FVector2D In=bFrisch?C->BusEingabe:FVector2D::ZeroVector;
  // Reuse exact single-player collision/trailer/steering. The local host may
  // be walking or operating another station; guard their unrelated fields.
  BusAnwenden();
  {
   TGuardValue<FVector> P0(Pos,B.Ort);
   TGuardValue<FRotator> R0(Blick,FRotator(-10,B.Dreh,0));
   TGuardValue<float> V0(FahrV,B.Tempo), L0(FahrL,B.LenkInput), T0(AutoT,-1), M0(MausRuhe,0);
   TGuardValue<bool> Sim(bBusSim,true),Pad0(bPad,bPad&&C==this);
   FahrPhysik(Dt,(float)In.X,(float)In.Y,!bFrisch||C->bBusBremse);
   B.Ort=AKzWelt::WagenO[B.Zone];B.Dreh=AKzWelt::WagenG[B.Zone];B.Tempo=FahrV;B.LenkInput=FahrL;
   B.Haenger=AKzWelt::HaengO[B.Zone];B.HaengerDreh=AKzWelt::HaengG[B.Zone];B.Lenk=Welt->WagenLenk;B.Nick=Welt->NickZ;B.Roll=Welt->RollZ;
  }
  // Existing road boundaries, but only one shared transition.
  const int32 K=Welt->StadtStufe();
  if(B.Zone==1?FMath::Abs(B.Ort.Y)>66:FVector2D(B.Ort).Size()>(K<9?210:140)){
   B.Reise=0;B.Tempo=0;B.Lenk=B.LenkInput=B.Nick=B.Roll=0;
  }
 }else{B.Tempo=B.Lenk=B.LenkInput=B.Nick=B.Roll=0;}
 for(int32 I=0;I<B.Sitze.Num();++I)if(AKzSteuerung** C=Spieler.Find(B.Sitze[I])){
   (*C)->Fern.Ort=B.Ort;(*C)->Fern.Dreh=B.Dreh;(*C)->Fern.Hand=16;
 }
 BusAnwenden();
}


// Real listen-server + two independently launched guests; -KzBusNetQA -KzHost
// and -KzBusNetQA -KzGast -KzBusGuest=1 / 2. Run in isolated save directories.
void AKzSteuerung::BusNetzTest(float Dt)
{
 static int32 N=0;static float T=0;static bool Ok=true;static FVector Anfang=FVector::ZeroVector;
 static int32 Pruefung=0;static double Fracht=0;static int32 Nummer=0;
 T+=Dt;bBusQAInput=true;
 auto End=[&](bool Pass,const TCHAR* Grund){
  const bool Fine=Ok&&Pass;
  const FString Report=FString::Printf(TEXT("KZBUSNET %s guest=%d checks=%d phase=%d reason=%s FINAL %s"),bHostTest?TEXT("HOST"):TEXT("GUEST"),Nummer,Pruefung,N,Grund,Fine?TEXT("PASS"):TEXT("FAIL"));
  UE_LOG(LogTemp,Display,TEXT("%s"),*Report);
  const FString Name=bHostTest?FString(TEXT("BusNetHostQA.txt")):FString::Printf(TEXT("BusNetGuest%dQA.txt"),Nummer);
  FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/Name));FPlatformMisc::RequestExitWithStatus(false,Fine?0:1);N=99;
 };
 auto Zahl=[&](){return BusAktiv()?KzBusSeats::Occupied(Netz->Bus.Sitze):0;};
 auto Ware=[&](){return (S.Fuhre[0][0]+S.Fuhre[0][1]+S.Fuhre[1][0]+S.Fuhre[1][1]).Num();};
 auto Pruefe=[&](bool B){++Pruefung;Ok&=B;if(!B)UE_LOG(LogTemp,Warning,TEXT("KZBUSNET check failed stage=%d check=%d"),N,Pruefung);};
 auto Eins=[&](){if(!BusAktiv()||AKzWelt::SharedWagenOrt!=Netz->Bus.Zone||!AKzWelt::WagenDa(Netz->Bus.Zone==1)||AKzWelt::WagenDa(Netz->Bus.Zone==0)||!Welt->FahrE.IsEmpty())return false;
   // The actual active-region wheels are one front-right mesh (or four generic
   // plus two trailer wheels); a viewer in the other zone has zero vehicle wheels.
   const int32 Count=Welt->WagenK[0]->GetInstanceCount();const bool Hier=InMine()==(Netz->Bus.Zone==1);
   return Count==(Hier?(AKzWelt::bZuk?1:6):0);
 };
 if(N==99)return;
 if(bHostTest){
  if(N==0&&T>1){
   Loesche(0);Starte(0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Ger[Kz::GHaenger]=1;S.Ger[Kz::GMotor]=1;
   AKzWelt::WagenO[0]=FVector(181,-24.6,.1);AKzWelt::WagenG[0]=0;AKzWelt::HaengLauf(true);
   S.Fuhre[0][0]=S.AutoMax()*.2;Fracht=Ware();
   Pos=AKzWelt::AutoOrt(false,3)+FVector(.15,0,.1);Ok&=Horche(FString());Einsteigen();
   N=1;T=0;
  }else if(N==1&&Zahl()==3&&T>1){
   Pruefe(BusSitz==0&&Eins()&&Netz->Bus.Sitze[1]!=Netz->Bus.Sitze[2]);
   Pruefe(Welt->WagenK[0]->GetInstanceCount()==(AKzWelt::bZuk?1:6));
   Anfang=Netz->Bus.Ort;FahrIn=FVector2D(1,0);N=2;T=0;
  }else if(N==2&&BusAktiv()&&Netz->Bus.Zone==1&&Netz->Bus.Reise<0){
   FahrIn=FVector2D::ZeroVector;Pruefe(InMine()&&Zahl()==3&&Eins()&&FMath::IsNearlyEqual(Ware(),Fracht,1.e-8)&&S.Fuhre[0][0].M==0&&S.Fuhre[1][0].M>0);
   Pruefe(FVector::Dist(AKzWelt::WagenO[1],Netz->Bus.Ort)<.01);N=3;T=0;
  }else if(N==3&&FMath::Abs(FahrV)<2.5f&&T>.7f){
   Aussteigen(false);Pruefe(!bFahrt&&BusSitz<0&&Zahl()==2);
   Anfang=Netz->Bus.Ort;N=4;T=0;
  }else if(N==4&&BusAktiv()&&Netz->Bus.Ort.Y>Anfang.Y+3){
   Pruefe(!bFahrt&&Eins()&&FVector::Dist2D(Pos,Netz->Bus.Ort)>2);
   N=5;T=0;
  }else if(N==5&&Zahl()==1){
   Pruefe(Netz->Bus.Sitze[0]>=0&&Eins());Anfang=Netz->Bus.Ort;N=6;T=0;
  }else if(N==6&&BusAktiv()&&Netz->Bus.Zone==0&&Netz->Bus.Reise<0){
   Pruefe(Eins()&&S.Fuhre[1][0].M==0&&S.Fuhre[0][0].M>0);N=7;T=0;
  }else if(N==7&&Zahl()==0&&T>2){
   Pruefe(Eins()&&FMath::Abs(Netz->Bus.Tempo)<.01&&FMath::IsNearlyEqual(Ware(),Fracht,1.e-8));End(Pruefung>=9,TEXT("shared-travel-promotions"));
  }
 }else{
  if(N==0&&T>1){
   FParse::Value(FCommandLine::Get(),TEXT("KzBusGuest="),Nummer);if(Nummer<=0)Nummer=1;
   Geh(EKzSchirm::Mehr);O.Name=FString::Printf(TEXT("BusQA%d"),Nummer);N=1;T=0;
  }else if(N==1&&T>3){
   Beitrete(TEXT("127.0.0.1"));N=2;T=0;
  }else if(N==2&&bVerbunden&&BusAktiv()){
   // Approach the actual replicated parked car and let ServerOrt arrive first.
   Pos=AKzWelt::AutoOrt(false,3)+FVector(.2,0,.1);VZ=0;bBoden=true;
   Fracht=Ware();N=3;T=0;
  }else if(N==3&&T>.7f){Einsteigen();N=4;T=0;}
  else if(N==4&&BusSitz>0&&Zahl()==3){
   Pruefe(bFahrt&&Eins());Anfang=Netz->Bus.Ort;
   // A passenger attempting to override driver's controls is ignored by host.
   ServerBusEingabe(-1,1,false);FahrIn=FVector2D(-1,1);N=5;T=0;
  }else if(N==5&&BusAktiv()&&Netz->Bus.Zone==1&&Netz->Bus.Reise<0){
   Pruefe(bFahrt&&InMine()&&Eins()&&Zahl()==3&&FMath::IsNearlyEqual(Ware(),Fracht,1.e-8));
   FahrIn=FVector2D::ZeroVector;N=6;T=0;
  }else if(N==6&&BusSitz==0&&Zahl()<=2){
   Pruefe(InMine()&&bFahrt&&Eins());Anfang=Netz->Bus.Ort;FahrIn=FVector2D(1,0);
   N=Zahl()==2?7:9;if(N==9)FahrIn=FVector2D(-1,0);T=0;
  }else if(N==7&&Netz->Bus.Ort.Y>Anfang.Y+5.5){
   Pruefe(Eins()&&Zahl()==2&&FMath::IsNearlyEqual(Ware(),Fracht,1.e-8));
   FahrIn=FVector2D::ZeroVector;
   // Actual driver disconnect while passenger remains seated. Host elects
   // lowest occupied slot instead of spawning or resetting the vehicle.
   End(Pruefung>=4,TEXT("driver-disconnect"));
  }else if(N==9&&Netz->Bus.Zone==0&&Netz->Bus.Reise<0){
   Pruefe(Eins()&&Zahl()==1&&!InMine()&&FMath::IsNearlyEqual(Ware(),Fracht,1.e-8)&&S.Fuhre[1][0].M==0&&S.Fuhre[0][0].M>0);FahrIn=FVector2D::ZeroVector;N=10;T=0;
  }else if(N==10&&T>1&&FMath::Abs(FahrV)<2.5f){
   Aussteigen(false);N=11;T=0;
  }else if(N==11&&!bFahrt&&BusSitz<0&&BusAktiv()&&Netz->Bus.Revision>=BusMinRevision&&Zahl()==0&&T>.15f){
   // Reliable exit RPC can arrive before the matching authoritative seat snapshot.
   // Verify the settled replicated state and render; the timeout still fails if it never arrives.
   Pruefe(Eins()&&Zahl()==0&&!InMine()&&Netz->Bus.Zone==0&&FVector::Dist2D(Pos,Netz->Bus.Ort)<=6.0);End(Pruefung>=5,TEXT("promoted-returned-and-exited"));
  }
 }
 if(N<99&&T>50){if(N==11)UE_LOG(LogTemp,Warning,TEXT("KZBUSNET exit timeout seat=%d driving=%d count=%d revision=%d minRevision=%d mine=%d"),BusSitz,bFahrt?1:0,Zahl(),BusAktiv()?Netz->Bus.Revision:-1,BusMinRevision,InMine()?1:0);End(false,TEXT("phase-timeout"));}
}
