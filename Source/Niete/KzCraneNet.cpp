#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzTurm.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/World.h"

void AKzSteuerung::ServerKranInput_Implementation(FVector A)
{
 AKzSteuerung* C=Chef();
 if(!C||!C->Netz||C->Netz->KranBediener!=MeineId()||A.ContainsNaN()||A.GetAbsMax()>1.001)return;
 KranNetAxes=A;KranNetInputTime=FPlatformTime::Seconds();
}
void AKzSteuerung::ClientKranSitz_Implementation(bool bAccepted)
{
 if(!bKran){if(bAccepted)Senden(TuKranSitz,0);return;}
 bKranSitzOK=bAccepted;
 if(!bAccepted){KranAn(false);Melde(TEXT("Kran gerade nicht frei"),TEXT("Warte, bis der Mitspieler ausgestiegen ist."),3);}
}
void AKzSteuerung::KranNetHost(float Dt)
{
 if(!Netz||!Welt)return;
 if(bKran){Netz->KranBediener=MeineId();Welt->bKranAn=true;return;}
 const int32 BedienerId=Netz->KranBediener;
 AKzSteuerung* Fahrer=nullptr;
 if(BedienerId>=0&&BedienerId!=MeineId())
  for(FConstPlayerControllerIterator I=GetWorld()->GetPlayerControllerIterator();I;++I)
   if(AKzSteuerung* C=Cast<AKzSteuerung>(I->Get());C&&C!=this&&C->MeineId()==BedienerId){Fahrer=C;break;}
 if(!Fahrer||S.Steht()||FVector::Dist2D(Fahrer->Fern.Ort,FVector::ZeroVector)>25||FMath::Abs(Fahrer->Fern.Ort.Z-Welt->LiftOben())>12){
  if(BedienerId>=0){Netz->KranBediener=-1;if(!Welt->KH.bHaengt&&!bSteg&&LiftT<0)S.bKranSelbst=false;StandT=0;}
  Welt->bKranAn=false;return;
 }
 Welt->bKranAn=true;
 const FVector A=FPlatformTime::Seconds()-Fahrer->KranNetInputTime<=.4?Fahrer->KranNetAxes:FVector::ZeroVector;
 Welt->KranSteuer(A.X,A.Y,A.Z,Dt);
}
void AKzWelt::KranFernSetzen(const FKzCraneNet& Pose)
{
 const int32 All=FKzTurm::Get().Teile.Num();
 if(Pose.Turm<0||Pose.Placed<0||Pose.Placed>All||Pose.Module>=All||Pose.Module < -1||Pose.Load.ContainsNaN()||Pose.Velocity.ContainsNaN())return;
 bKranSpiegel=true;KranFern=Pose;
 KH.G=Pose.G;KH.R=Pose.R;KH.Z=Pose.Z;KH.vG=Pose.Velocity.X;KH.vR=Pose.Velocity.Y;KH.vZ=Pose.Velocity.Z;
 KH.Sk=Pose.Scale;KH.bHaengt=Pose.Module>=0;
 if(KH.bHaengt){KH.M=ModulVon(Pose.Module);KH.Pend=FVector2D(Pose.Load-HakenP3());}else{KH.M=FModul();KH.Pend=FVector2D::ZeroVector;}
 KranM.B=Pose.Placed;KranH=Pose.Height;Setzort=Pose.Placement;
}
void AKzWelt::ZeigKranLast(const FModul& M,const FVector& Ort,float Sk)
{
 for(int32 I=0;I<2;++I)KranLastStart[I]=FreiT[I].Num();
 ZeigModul(M,M.B,0,Ort,Sk);
 for(int32 I=0;I<2;++I)KranLastCount[I]=FreiT[I].Num()-KranLastStart[I];
}
void AKzWelt::KranSpiegel(const FKzStand& S,float Dt)
{
 KranFernSetzen(KranFern);
 if(KranFern.bManual){KranHand(S,Dt);return;}
 const float Sz=100/W;
 const int32 Alle=FKzTurm::Get().Teile.Num(), N=FMath::Clamp((int32)(S.Anteil()*Alle+1e-6),0,Alle);
 const FModul Arb=ModulVon(FMath::Clamp(KranFern.AutoNext,0,Alle));
 const FVector Bo(52,0,.3);
 if(Arb.B>Arb.A && (KranFern.Phase<0||(KranFern.Phase>.2f&&N>=Arb.A))){
  const int32 Bis=FMath::Clamp(N,Arb.A,Arb.B);
  ZeigModul(Arb,Bis,(float)FMath::Clamp(S.Anteil()*Alle-Bis,0.,1.),Bo,Arb.Gr);
  const FKzTeil& Q=FKzTurm::Get().Teile[FMath::Min(Bis,Arb.B-1)];
  Ziel=Bo*Sz+((Q.bPlatte?Q.A:(Q.A+Q.B)/2)-Arb.Pv)*Arb.Gr;
 }else Ziel=(Bo+FVector(0,0,1))*Sz;
 bZielH=false;
 if(KH.bHaengt)ZeigKranLast(KH.M,KranFern.Load,KH.Sk);
 const FVector H=HakenP3();KranZeig(FVector2D(H),H.Z,KH.bHaengt,KranFern.Load,KH.M,KH.Sk,KranFern.bHidden);
}
bool AKzWelt::KranRenderProbe(uint32& Digest) const
{
 Digest=0;
 const FKzCraneNet& P=bKranSpiegel?KranFern:KranBild;
 if(P.Turm<0||P.bHidden||KTeil.Num()<3||!KTeil[0]||!KTeil[1]||!KTeil[2])return false;
 const float Sz=100/W,G=P.G,Rad=FMath::DegreesToRadians(G);
 const FVector2D Q(FMath::Cos(Rad)*FMath::Max(2.4f,P.R),FMath::Sin(Rad)*FMath::Max(2.4f,P.R));
 bool OK=FMath::Abs(FMath::FindDeltaAngleDegrees(KTeil[0]->GetRelativeRotation().Yaw,(double)G))<.05
 &&KTeil[2]->GetRelativeLocation().Equals(FVector(Q,P.Z)*Sz,.15f);
 if(P.Module>=0){
  OK&=KranLastCount[0]+KranLastCount[1]>0;
  for(int32 Art=0;Art<2;++Art)for(int32 J=0;J<KranLastCount[Art];++J){
   FTransform X;const int32 I=KranLastStart[Art]+J;
   if(!Frei.IsValidIndex(Art)||!Frei[Art]||!Frei[Art]->GetInstanceTransform(I,X,false)||!FreiT[Art].IsValidIndex(I)){OK=false;continue;}
   OK&=X.Equals(FreiT[Art][I],.05f);
   const FVector L=X.GetLocation();const FRotator R=X.Rotator();const FVector S=X.GetScale3D();
   const int32 V[]={Art,(int32)FMath::RoundToInt(L.X*10),(int32)FMath::RoundToInt(L.Y*10),(int32)FMath::RoundToInt(L.Z*10),(int32)FMath::RoundToInt(R.Pitch*10),(int32)FMath::RoundToInt(R.Yaw*10),(int32)FMath::RoundToInt(R.Roll*10),(int32)FMath::RoundToInt(S.X*1000),(int32)FMath::RoundToInt(S.Y*1000),(int32)FMath::RoundToInt(S.Z*1000)};
   Digest=FCrc::MemCrc32(V,sizeof(V),Digest);
  }
 }
 return OK;
}

// Isolated host+guest test: actual host pickup, moving crane, guest late join while
// load held, actual rendered transforms at both peers, guest control and placement.
bool AKzSteuerung::KranNetTest(float Dt)
{
 static int32 N=0,Checks=0,Motion=0;static float T=0,Total=0,LastG=0;static bool OK=true,LateJoinSeen=false;static uint32 HeldDigest=0;T+=Dt;Total+=Dt;
 auto Step=[&](int32 A){N=A;T=0;};
 auto End=[&](bool Pass,const TCHAR* Why){
  const FString Report=FString::Printf(TEXT("KZCRANENET %s checks=%d motion=%d held_digest=%08x placed=%d owner=%d reason=%s FINAL %s"),bHostTest?TEXT("HOST"):TEXT("GUEST"),Checks,Motion,HeldDigest,S.Gesetzt,Netz?Netz->KranBediener:-1,Why,OK&&Pass?TEXT("PASS"):TEXT("FAIL"));
  UE_LOG(LogTemp,Display,TEXT("%s"),*Report);FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/(bHostTest?TEXT("CraneNetHostQA.txt"):TEXT("CraneNetGuestQA.txt"))));N=99;FPlatformMisc::RequestExitWithStatus(false,OK&&Pass?0:1);
 };
 if(N==99)return true;
 if(Total>100){End(false,TEXT("timeout"));return true;}
 if(bHostTest){
  if(N==0&&T>1){
   Loesche(0);Starte(0);S.Tut=0;S.Offen=0;S.Wahl.Reset();S.Turm=0;S.Teile=S.Soll()*.30;S.Gesetzt=0;S.bKranFrei=false;S.Ger[Kz::GKran]=1;S.bKranSelbst=true;Welt->Neu(S);Welt->Zeige(S,.05f);
   KranTurm=S.Turm;KranAn(true);
   const FVector Slot=AKzWelt::SlotOrt(0);auto& H=Welt->KH;H.G=FMath::RadiansToDegrees(FMath::Atan2(Slot.Y,Slot.X));H.R=Slot.Size2D();H.Z=3;bool Point=false;
   for(int32 I=0;I<40&&!H.bHaengt;++I,H.Z+=1)Welt->KranGreif(S,Point);OK&=H.bHaengt;
   H.Z=FMath::Max(25.f,H.M.Hoch*H.Sk+12);OK&=Horche(FString());++Checks;Step(1);
  }else if(N==1&&Netz&&Netz->Leute.Num()>=2){Step(2);}
  else if(N==2){Welt->KranSteuer(1,.2f,.2f,FMath::Min(Dt,.1f));uint32 D=0;OK&=Welt->KranRenderProbe(D)&&D!=0;++Motion;if(T>3){KranAn(false);auto& H=Welt->KH;H.G=37;H.R=61;H.Z=35;H.vG=H.vR=H.vZ=0;H.Pend=H.PV=H.HV=FVector2D::ZeroVector;Step(3);}}
  else if(N==3&&T>.3f){uint32 D=0;OK&=Welt->KranRenderProbe(D)&&D!=0;HeldDigest=D;++Checks;Step(4);}
  else if(N==4&&Netz&&Netz->KranBediener>=0&&Netz->KranBediener!=MeineId()){Step(5);}
  else if(N==5){uint32 D=0;OK&=Welt->KranRenderProbe(D)&&D!=0;if(Welt->KH.G>49&&Welt->KH.R>62){++Checks;Step(6);}}
  else if(N==6&&T>1.5f){ // fixture moves held module to the exact legal drop point, guest must invoke real RPC.
   if(S.Gesetzt>0){++Checks;Step(7);return true;} auto& H=Welt->KH;const FVector Q=H.M.Pv*AKzWelt::W/100;H.G=FMath::RadiansToDegrees(FMath::Atan2(Q.Y,Q.X));H.R=Q.Size2D();H.Sk=1;H.Z=Q.Z+H.M.Hoch*H.Sk+2.2f;H.vG=H.vR=H.vZ=0;H.Pend=H.PV=H.HV=FVector2D::ZeroVector;
  }else if(N==7){ // Guest now picks up the next completed module through the real action RPC.
   auto& H=Welt->KH;if(H.bHaengt&&H.M.A==S.Gesetzt){++Checks;Step(8);}
   else{const FVector Q=AKzWelt::SlotOrt(S.Gesetzt);H.G=FMath::RadiansToDegrees(FMath::Atan2(Q.Y,Q.X));H.R=Q.Size2D();H.Z=3;H.vG=H.vR=H.vZ=0;H.Pend=H.PV=H.HV=FVector2D::ZeroVector;}
  }// Keep the host alive until the guest has checked the released seat and disconnected.
  else if(N==8&&Netz&&Netz->KranBediener<0&&Netz->Leute.Num()==1&&T>2){End(Checks>=5&&Motion>10&&S.Gesetzt>0&&Welt->KH.bHaengt,TEXT("placed-picked-and-released"));}
 }else{
  if(N==0&&T>1){Geh(EKzSchirm::Mehr);O.Name=TEXT("CraneQA");Beitrete(TEXT("127.0.0.1"));Step(1);}
  else if(N==1&&bVerbunden&&Netz&&Welt->bKranSpiegel){
   if(!LateJoinSeen){LateJoinSeen=true;OK&=Welt->KranFern.Module>=0&&Welt->KranFern.Placed==0&&Welt->KranFern.bManual;}uint32 D=0;if(Welt->KranFern.Module>=0){OK&=Welt->KranRenderProbe(D)&&D!=0;if(FMath::Abs(Welt->KH.G-LastG)>.1f)++Motion;LastG=Welt->KH.G;}
   if(Netz->KranBediener<0&&FMath::IsNearlyEqual(Welt->KH.G,37.f,.05f)&&FMath::IsNearlyEqual(Welt->KH.R,61.f,.05f)&&D){HeldDigest=D;Pos=Welt->StegOrt(.1f,-5.05f);KranTurm=S.Turm;++Checks;Step(2);}
  }else if(N==2&&T>.5f){KranAn(true);Step(3);}
  else if(N==3&&bKranSitzOK){++Checks;KranTat();Step(9);}
  else if(N==9&&KranResultNr>0){OK&=KranResultLast==0&&Welt->KH.bHaengt;++Checks;Step(4);}
  else if(N==4){
   KranInputT=100;ServerKranInput(FVector(1,.3,0));uint32 D=0;OK&=Welt->KranRenderProbe(D)&&D!=0;
   if(Welt->KH.G>49.5f&&Welt->KH.R>62.2f){ServerKranInput(FVector::ZeroVector);++Checks;Step(5);}
  }else if(N==5){
   KranInputT=100;ServerKranInput(FVector::ZeroVector);float W,H;
   if(Welt->KH.bHaengt&&Welt->KranNah(S,W,H)){KranTat();Step(6);}
  }else if(N==6&&S.Gesetzt>0&&!Welt->KH.bHaengt&&KranResultLast>0){++Checks;Step(10);}
  else if(N==10){
   float W,H;if(!Welt->KH.bHaengt&&Welt->KranNah(S,W,H)){KranTat();Step(11);}
  }else if(N==11&&KranResultLast<0&&Welt->KH.bHaengt&&Welt->KH.M.A==S.Gesetzt){++Checks;KranAn(false);Step(7);}
  else if(N==7&&Netz&&Netz->KranBediener<0&&T>2&&S.Gesetzt>0&&Welt->KH.bHaengt&&Welt->KH.M.A==S.Gesetzt){uint32 D=0;End(Checks>=6&&Motion>2&&LateJoinSeen&&Welt->KranRenderProbe(D)&&D!=0,TEXT("placed-picked-and-released"));}
 }
 return true;
}
