// Both sides run the same minigame. The server awards/persists only replayed
// input, and only the owning connection receives its private progress.
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzNetz.h"
#include "KzKlang.h"
#include "Engine/World.h"
#include "Engine/NetConnection.h"
#include "NetDriverEOS.h"
#include "IPAddress.h"
#include "Misc/SecureHash.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"

FString AKzSteuerung::TrainingToken()
{
 // An opaque installation capability is needed only for LAN (no account ID).
 // It is never shown or logged and is not included in the world snapshot.
 static FString Token;if(!Token.IsEmpty())return Token;
 const FString Datei=Ordner()/TEXT("TrainingIdentity.txt");
 if(FFileHelper::LoadFileToString(Token,*Datei)){
    Token=Token.TrimStartAndEnd().ToLower();if(FKzPlayerTraining::HexKey(Token,32))return Token;
 }
 Token=FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower();
 IFileManager::Get().MakeDirectory(*Ordner(),true);
 if(!FFileHelper::SaveStringToFile(Token,*Datei,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))Token.Empty();
 return Token;
}

void AKzSteuerung::ServerTrainingIdentity_Implementation(const FString& Token)
{
 AKzSteuerung* C=Chef();if(!C||C==this||!C->Offen()||C->Platz<0)return;
 if(bTrainIdentityReady){TrainingReply(TrainRemoteSession,TrainRemoteFrame,true);return;}
 FString Ident;
 const UNetDriverEOS* Fahrer=Cast<UNetDriverEOS>(GetWorld()->GetNetDriver());
 if(Fahrer&&!Fahrer->bIsPassthrough){
   // The transport's authenticated peer address, not a self-reported player name.
   if(UNetConnection* Conn=GetNetConnection())if(const TSharedPtr<const FInternetAddr> Addr=Conn->GetRemoteAddr();Addr.IsValid()){
      const FString A=Addr->ToString(false);
      if(A.StartsWith(TEXT("EOS:"))&&FKzPlayerTraining::HexKey(A.Mid(4),32))Ident=TEXT("EOS:")+A.Mid(4).ToLower();
   }
 }else if(FKzPlayerTraining::HexKey(Token,32))Ident=TEXT("LAN:")+Token.ToLower();
 if(!Ident.IsEmpty()){
   const FTCHARToUTF8 Bytes(*(TEXT("BTE.training.v1/")+Ident));
   TrainGuestKey=FSHA1::HashBuffer(Bytes.Get(),Bytes.Length()).ToString().ToLower();
   // Never share an active identity between two different current connections.
   for(FConstPlayerControllerIterator I=GetWorld()->GetPlayerControllerIterator();I;++I)
      if(AKzSteuerung* Other=Cast<AKzSteuerung>(I->Get());Other&&Other!=this&&Other->bTrainIdentityReady&&Other->TrainGuestKey==TrainGuestKey){TrainGuestKey.Empty();break;}
   if(!TrainGuestKey.IsEmpty()){
      if(const FKzPlayerTraining* Saved=C->S.GuestTrain.Find(TrainGuestKey))TrainRemoteProgress=*Saved;
      else if(C->S.GuestTrain.Num()>=FKzPlayerTraining::MaxGuests)TrainGuestKey.Empty();
   }
 }
 bTrainIdentityReady=true;TrainCreditAt=FPlatformTime::Seconds();TrainCredit=.25;
 TrainingReply(0,0,true);
}
void AKzSteuerung::TrainingReply(int32 Session,int32 Frame,bool bAccepted)
{
 ClientTrainingProgress(TrainRemoteProgress.Level[0],TrainRemoteProgress.XP[0],TrainRemoteProgress.Level[1],TrainRemoteProgress.XP[1],Session,Frame,bAccepted);
}

void AKzSteuerung::ClientTrainingProgress_Implementation(int32 L0,int32 X0,int32 L1,int32 X1,int32 Session,int32 Frame,bool bAccepted)
{
 if(!Gast())return;
 FKzPlayerTraining P;P.Level[0]=L0;P.XP[0]=X0;P.Level[1]=L1;P.XP[1]=X1;if(!P.Valid())return;
 bTrainIdentityReady=true;
 TrainPredicted.RemoveAll([&](const FTrainPred& V){return V.Session<Session||(V.Session==Session&&(V.Frame<=Frame||!bAccepted));});
 // Keep unacknowledged, locally predicted hits responsive. They can never
 // enter the host's save without the host's separate authoritative replay.
 for(const FTrainPred& V:TrainPredicted)P.Award(V.Art,V.XP);
 bool Changed=false;for(int32 I=0;I<2;++I){Changed|=S.Train[I]!=P.Level[I]||S.TrainXP[I]!=P.XP[I];S.Train[I]=P.Level[I];S.TrainXP[I]=P.XP[I];}
 if(!bAccepted&&TrainActiveSession==Session){Training.Cancel();TrainArt=-1;TrainFrames.Reset();TrainActiveSession=0;Ton((int32)EKzTon::Nein);Melde(TEXT("Training unterbrochen"),FString(),2);}
 else if(Training.Aktiv()){const int32 Art=Training.Laufband()?1:0;Training.SetProgress(S.Train[Art],S.TrainXP[Art],S.TrainXPGoal(Art));}
 if(Changed)++UIStand;
}
void AKzSteuerung::TrainingSaveRemote(AKzSteuerung* C,bool bForce)
{
 if(!C||C==this||!C->Offen()||TrainGuestKey.IsEmpty())return;
 if(!C->S.GuestTrain.Contains(TrainGuestKey)&&C->S.GuestTrain.Num()>=FKzPlayerTraining::MaxGuests){TrainGuestKey.Empty();bTrainDirty=false;return;}
 C->S.GuestTrain.FindOrAdd(TrainGuestKey)=TrainRemoteProgress;bTrainDirty=true;
 if(bForce&&C->Sichern())bTrainDirty=false;
}
void AKzSteuerung::ServerTrainingBegin_Implementation(int32 Session,int32 Art)
{
 AKzSteuerung* C=Chef();if(!C||C==this||!C->Offen()||!bTrainIdentityReady)return;
 if(Session<=TrainRemoteSession||Session<=0||Art<0||Art>=2||TrainRemote.Aktiv()||TrainRemoteProgress.Level[Art]>=25||Fern.Hand==16||FVector::Dist(Fern.Ort,AKzWelt::TrainOrt(Art))>=5){
    TrainingReply(Session,0,false);return;
 }
 TrainRemote=FKzTraining();TrainRemote.Start(Art==1,TrainRemoteProgress.Level[Art]);
 TrainRemote.SetProgress(TrainRemoteProgress.Level[Art],TrainRemoteProgress.XP[Art],FKzPlayerTraining::Goal(TrainRemoteProgress.Level[Art]));
 TrainRemoteSession=Session;TrainRemoteFrame=0;TrainRemoteArt=Art;TrainRemoteStart=FPlatformTime::Seconds();TrainRemoteElapsed=0;
 // Accrue real elapsed-time credit across sessions rather than resetting it at
 // every button press. This bounds repeated starts and burst input.
 TrainCredit=FMath::Min(2.,TrainCredit+FMath::Max(0.,TrainRemoteStart-TrainCreditAt));TrainCreditAt=TrainRemoteStart;
 TrainingReply(Session,0,true);
}

void AKzSteuerung::ServerTrainingFrames_Implementation(int32 Session,int32 Erst,const TArray<int32>& Frames)
{
 AKzSteuerung* C=Chef();if(!C||C==this||!C->Offen()||Session!=TrainRemoteSession||TrainRemoteArt<0)return;
 const int32 Art=TrainRemoteArt;
 auto Stop=[&](){TrainRemote.Cancel();TrainRemoteArt=-1;if(bTrainDirty)TrainingSaveRemote(C,true);TrainingReply(Session,TrainRemoteFrame,false);};
 if(Erst!=TrainRemoteFrame||Frames.IsEmpty()||Frames.Num()>KzTrainWire::MaxFrames||TrainRemoteFrame>10000000||Fern.Hand==16||FVector::Dist(Fern.Ort,AKzWelt::TrainOrt(Art))>=5){Stop();return;}
 double Summe=0;
 for(int32 F:Frames){float D;uint8 B;if(!KzTrainWire::Decode(F,D,B)){Stop();return;}Summe+=D;}
 const double Jetzt=FPlatformTime::Seconds();TrainCredit=FMath::Min(2.,TrainCredit+FMath::Max(0.,Jetzt-TrainCreditAt));TrainCreditAt=Jetzt;
 if(TrainRemoteElapsed+Summe>Jetzt-TrainRemoteStart+.40||Summe>TrainCredit+.10){Stop();return;}
 TrainCredit-=Summe;TrainRemoteElapsed+=Summe;
 for(int32 F:Frames){
   float D;uint8 B;KzTrainWire::Decode(F,D,B);
   TrainRemote.SetProgress(TrainRemoteProgress.Level[Art],TrainRemoteProgress.XP[Art],FKzPlayerTraining::Goal(TrainRemoteProgress.Level[Art]));
   TrainRemote.Tick(D,B&1,B&2,B&4,B&8,B&16);++TrainRemoteFrame;
   const int32 XP=TrainRemote.TakeXP();if(XP>0){const int32 Up=TrainRemoteProgress.Award(Art,XP);TrainingSaveRemote(C,Up>0);}
 }
 TrainingReply(Session,TrainRemoteFrame,true);
}
void AKzSteuerung::ServerTrainingEnd_Implementation(int32 Session)
{
 AKzSteuerung* C=Chef();if(!C||C==this||Session!=TrainRemoteSession)return;
 TrainRemote.Cancel();TrainRemoteArt=-1;if(bTrainDirty)TrainingSaveRemote(C,true);TrainingReply(Session,TrainRemoteFrame,true);
}

void AKzSteuerung::TrainingFrame(float Dt,bool W,bool SKey,bool Lift,bool Escape,bool Allowed)
{
 if(bTrainQAInput){
   static float QAClock=0;QAClock+=Dt;
   W=Training.Laufband()&&FMath::Fmod(QAClock,.32f)>.15f;
   SKey=false;Lift=!Training.Laufband()&&FMath::Abs(Training.Marke()-Training.ZielMitte())<.045f;
   Escape=false;Allowed=true;
 }
 if(Gast()&&TrainActiveSession>0){
    const int32 F=KzTrainWire::Frame(Dt,W,SKey,Lift,Escape,Allowed);float D;uint8 B;KzTrainWire::Decode(F,D,B);
    TrainFrames.Add(F);++TrainFrameNext;Training.Tick(D,B&1,B&2,B&4,B&8,B&16);
 }else Training.Tick(Dt,W,SKey,Lift,Escape,Allowed);
}
void AKzSteuerung::TrainingSendFrames(bool bForce)
{
 if(!Gast()||TrainActiveSession<=0||TrainFrames.IsEmpty())return;
 int32 Zeit=0;for(int32 F:TrainFrames)Zeit+=F&KzTrainWire::TimeMask;
 if(!bForce&&TrainFrames.Num()<8&&Zeit<50000)return;
 while(!TrainFrames.IsEmpty()){
    const int32 N=FMath::Min(TrainFrames.Num(),KzTrainWire::MaxFrames);
    TArray<int32> Paket;Paket.Append(TrainFrames.GetData(),N);
    ServerTrainingFrames(TrainActiveSession,TrainFrameSent,Paket);TrainFrameSent+=N;TrainFrames.RemoveAt(0,N);
 }
}
void AKzSteuerung::TrainingFinishLocal()
{
 if(!Gast()||TrainActiveSession<=0)return;
 TrainingSendFrames(true);ServerTrainingEnd(TrainActiveSession);TrainActiveSession=0;TrainFrames.Reset();
}


void AKzSteuerung::TrainingNetQA(float Dt)
{
 static int32 N=0,Checks=0,GuestStrength=0,GuestRun=0,HostStrength=0,HostRun=0;
 static bool Ok=true,HostTrained=false;
 static float T=0;T+=Dt;
 auto Pruef=[&](bool B){++Checks;Ok&=B;if(!B)UE_LOG(LogTemp,Warning,TEXT("KZTRAINNET check failed stage=%d check=%d"),N,Checks);};
 auto End=[&](bool B,const TCHAR* Grund){
   const bool Fine=Ok&&B;const FString Report=FString::Printf(TEXT("KZTRAINNET %s host_strength=%d host_run=%d guest_strength=%d guest_run=%d checks=%d phase=%d reason=%s FINAL %s"),bHostTest?TEXT("HOST"):TEXT("GUEST"),HostStrength,HostRun,GuestStrength,GuestRun,Checks,N,Grund,Fine?TEXT("PASS"):TEXT("FAIL"));
   UE_LOG(LogTemp,Display,TEXT("%s"),*Report);FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/(bHostTest?TEXT("TrainingNetHostQA.txt"):TEXT("TrainingNetGuestQA.txt"))));N=99;FPlatformMisc::RequestExitWithStatus(false,Fine?0:1);
 };
 auto Total=[](int32 Level,int32 XP){return 90*Level+10*Level*(Level-1)+XP;};
 auto Summe=[&](int32 Art){return Total(S.Train[Art],S.TrainXP[Art]);};
 auto Gehe=[&](int32 Art){Pos=AKzWelt::TrainOrt(Art)+FVector(1,0,.1);VZ=0;bBoden=true;Nah=Art?Laufband:Hantel;};
 auto Start=[&](int32 Art){Nah=Art?Laufband:Hantel;bTrainQAInput=true;TrainingStart(Nah);};
 auto Fertig=[&](){if(Training.Aktiv())Zurueck();TrainingFinishLocal();bTrainQAInput=false;};
 auto Other=[&]()->AKzSteuerung*{
   if(!GetWorld())return nullptr;
   for(FConstPlayerControllerIterator I=GetWorld()->GetPlayerControllerIterator();I;++I)
      if(AKzSteuerung* C=Cast<AKzSteuerung>(I->Get());C&&C!=this&&C->bTrainIdentityReady)return C;
   return nullptr;
 };
 if(N==99)return;
 if(bHostTest){
   if(N==0&&T>1){
      Loesche(0);Starte(0);S.Offen=0;S.Wahl.Reset();S.Tut=0;S.Train[0]=4;S.TrainXP[0]=S.TrainXPGoal(0)-12;S.Train[1]=7;S.TrainXP[1]=13;
      HostStrength=Summe(0);HostRun=Summe(1);Ok&=Horche(FString());N=1;T=0;
   }else if(N==1&&Other()){
      AKzSteuerung* G=Other();Pruef(G->TrainRemoteProgress.Level[0]==0&&G->TrainRemoteProgress.Level[1]==0&&!G->TrainGuestKey.IsEmpty());
      Gehe(0);Start(0);N=2;T=0;
   }else if(N==2&&S.Train[0]>=5){
      Fertig();HostTrained=true;Pruef(Summe(0)>HostStrength&&Summe(1)==HostRun);HostStrength=Summe(0);
      N=3;T=0;
   }else if(N==3&&Other()){
      AKzSteuerung* G=Other();const auto& P=G->TrainRemoteProgress;
      if(Total(P.Level[0],P.XP[0])>=95&&Total(P.Level[1],P.XP[1])>=10){
         GuestStrength=Total(P.Level[0],P.XP[0]);GuestRun=Total(P.Level[1],P.XP[1]);
         Pruef(Summe(0)==HostStrength&&Summe(1)==HostRun&&HostTrained);
         Pruef(S.GuestTrain.Contains(G->TrainGuestKey));N=4;T=0;
      }
   }else if(N==4&&!Other()){
      // The real guest has disconnected. Its own values survive host save,
      // not a connection ID or a display name.
      Pruef(S.GuestTrain.Num()==1);if(S.GuestTrain.Num()==1)for(const auto& P:S.GuestTrain){GuestStrength=Total(P.Value.Level[0],P.Value.XP[0]);GuestRun=Total(P.Value.Level[1],P.Value.XP[1]);}
      Pruef(Sichern());PlaetzeLesen();Pruef(Plaetze[0].bDa&&Plaetze[0].S.GuestTrain.Num()==1&&Total(Plaetze[0].S.Train[0],Plaetze[0].S.TrainXP[0])==HostStrength);N=5;T=0;
   }else if(N==5&&Other()&&T>2){
      const auto& P=Other()->TrainRemoteProgress;Pruef(Total(P.Level[0],P.XP[0])==GuestStrength&&Total(P.Level[1],P.XP[1])==GuestRun);Pruef(Summe(0)==HostStrength&&Summe(1)==HostRun);N=6;T=0;
   }else if(N==6&&!Other()&&T>2)End(Checks>=8,TEXT("separate-host-guest-save-rejoin"));
 }else{
   if(N==0&&T>1){Geh(EKzSchirm::Mehr);O.Name=TEXT("TrainingQA");N=1;T=0;}
   else if(N==1&&T>3){Beitrete(TEXT("127.0.0.1"));N=2;T=0;}
   else if(N==2&&bVerbunden&&bTrainIdentityReady){
      Pruef(Summe(0)==0&&Summe(1)==0);Pruef(FMath::IsNearlyEqual(S.HandTempo(),1.0,1.e-6)&&FMath::IsNearlyEqual(S.GehTempo(),1.0,1.e-6));
      Gehe(1);N=3;T=0;
   }else if(N==3&&T>.8f){Start(1);Pruef(Training.Aktiv());N=4;T=0;}
   else if(N==4&&Summe(1)>=10){Fertig();N=5;T=0;}
   else if(N==5&&T>1&&TrainPredicted.IsEmpty()){
      GuestRun=Summe(1);Pruef(GuestRun>=10&&Summe(0)==0);Gehe(0);N=6;T=0;
   }else if(N==6&&T>.8f){Start(0);Pruef(Training.Aktiv());N=7;T=0;}
   else if(N==7&&Summe(0)>=95){Fertig();N=8;T=0;}
   else if(N==8&&T>1&&TrainPredicted.IsEmpty()){
      GuestStrength=Summe(0);Pruef(GuestStrength>=95&&Summe(1)==GuestRun);
      Senden(TuTrainStart,0);Senden(TuTrain,0,100);N=9;T=0;
   }else if(N==9&&T>1.5f){
      Pruef(Summe(0)==GuestStrength&&Summe(1)==GuestRun);ZumHaupt();N=10;T=0;
   }else if(N==10&&!Gast()&&T>4){Geh(EKzSchirm::Mehr);N=11;T=0;}
   else if(N==11&&T>1){Beitrete(TEXT("127.0.0.1"));N=12;T=0;}
   else if(N==12&&bVerbunden&&bTrainIdentityReady&&T>4){
      Pruef(Summe(0)==GuestStrength&&Summe(1)==GuestRun);Pruef(S.Train[0]==1&&S.Train[1]==0&&S.HandTempo()>1.0);
      N=13;T=0;
   }else if(N==13&&T>3){End(Checks>=8,TEXT("own-points-restored-after-rejoin"));}
 }
 if(N<99&&T>45)End(false,TEXT("phase-timeout"));
}
