// Die Ente zum Selberfahren und der Aufzug am Kran. Meter und Grad
#include "KzSpiel.h"
#include "KzWelt.h"
#include "KzParis.h"
#include "KzKlang.h"
#include "KzHoer.h"
void AKzSteuerung::Einsteigen() {
 if(Laeuftweiter()&&(BusAktiv()||Gast())){if(!BusAktiv()||BusSitz>=0)return;ServerBusSitz(true,false);return;}
 const bool bM = InMine(); HandAus(); BauAn(-1); bFahrt = true; FahrV = FahrL = 0; FahrStossRuhe=.5f; FahrIn = FVector2D::ZeroVector; MausRuhe = 9; Pos = AKzWelt::WagenO[bM]; Blick = FRotator(-10, AKzWelt::WagenG[bM], 0); Laut(EKzLaut::Tuer); }
void AKzSteuerung::Aussteigen(bool bSofort)
{
 if(BusAktiv()){if(BusSitz>=0)ServerBusSitz(false,bSofort);return;}
 if(!bFahrt)return;
 if(bSofort){bFahrt=false;FahrV=0;VZ=0;bBoden=true;return;}
 if(FMath::Abs(FahrV)>3||AutoT>=0){Ton((int32)EKzTon::Nein);return;}
 const bool bM=InMine();FVector Q;
 if(!FahrAusOrt(bM,Q)){Ton((int32)EKzTon::Nein);Melde(TEXT("Kein Platz zum Aussteigen"),TEXT("Fahr ein kleines Stück weiter."),2);return;}
 bFahrt=false;FahrV=0;VZ=0;bBoden=true;Pos=Q;Laut(EKzLaut::Tuer);
}
bool AKzSteuerung::FahrAusOrt(bool bM,FVector& Q)
{
 const FVector A=AKzWelt::AutoOrt(bM,2),C=AKzWelt::AutoOrt(bM,3);
 constexpr float Radius=.4f;
 auto Frei=[&](const FVector& Q){
  FVector2D P(Q);const FVector2D V=P;
  if(bM){ // Probe the same walking collision, but do not mutate the actual driver.
   const FVector OldPos=Pos;const float OldV=VZ;const bool OldB=bBoden;float Ground=0;
   MineSchritt(P,Ground);Pos=OldPos;VZ=OldV;bBoden=OldB;
   if(!P.Equals(V,.01)||FMath::Abs(Ground-AKzWelt::WagenO[bM].Z)>.55)return false;
  }else{
   if(Welt->StadtStufe()==0){FKzParis::Get().Schieb(P,.1f,Radius);if(!P.Equals(V,.01))return false;}
   auto Box=[&](FVector2D O,double H){return FMath::Abs(V.X-O.X)<H+Radius&&FMath::Abs(V.Y-O.Y)<H+Radius;};
   for(const FKzMaschine& Ma:S.Masch)if(Ma.T!=Kz::WMontage&&Box(Kz::ZellOrt(Ma.Y*Kz::BX+Ma.X),2.55))return false;
   for(int32 Z:S.Dampf)if(Box(Kz::ZellOrt(Z),.9))return false;
   for(int32 I=0;I<FKzStand::HandWerkMax;++I)if(S.HatHandWerk(I)&&Box(FVector2D(S.HandWerkOrt(I)),1.35))return false;
   if(Box(FVector2D::ZeroVector,1.2)||Welt->ModulBlockiert(Q,Radius,1.35f))return false;
   if(S.Turm||S.Anteil()>.001)for(int32 I=0;I<4;++I)if(Box(FVector2D(I&1?47.07:-47.07,I&2?47.07:-47.07),17))return false;
  }
  if(AKzWelt::LagerSchieb(P,Radius))return false;
  if(AKzWelt::bHaenger){const FVector H=AKzWelt::HaengO[bM];const FVector L=FRotator(0,AKzWelt::HaengG[bM],0).UnrotateVector(Q-H);if(FMath::Abs(L.X)<1.05+Radius&&FMath::Abs(L.Y)<.85+Radius)return false;}
  return true;
 };
 if(Frei(A))Q=A;else if(Frei(C))Q=C;else return false;
 Q.Z=AKzWelt::WagenO[bM].Z+.05;return true;
}
void AKzSteuerung::FahrLauf(float Dt)
{
	auto T = [this](FKey K) { return !bLauf && !bTest && Laeuft() && IsInputKeyDown(K) ? 1.f : 0.f; };
	float Gas = T(O.Tasten[O.KVor]) + T(EKeys::Up) - T(O.Tasten[O.KZurueck]) - T(EKeys::Down), Le = T(O.Tasten[O.KRechts]) + T(EKeys::Right) - T(O.Tasten[O.KLinks]) - T(EKeys::Left); bool bBremse = T(O.Tasten[O.KHoch]) > 0; if (bPad && Laeuft()) { if (FMath::Abs(PadL.X) > .15) Le += PadL.X; if (FMath::Abs(PadL.Y) > .2) Gas += PadL.Y; bBremse |= PadLT > .4f; } if (bTest || bLauf || bBusQAInput) { Gas = FahrIn.X; Le = FahrIn.Y; } if (AutoT >= 0) { Gas = AutoT < 1.1f ? .5f : 0; Le = 0; }
    if(BusAktiv()){BusLokaleEingabe(Dt,Gas,Le,bBremse);return;}
    FahrPhysik(Dt,Gas,Le,bBremse);
}
void AKzSteuerung::FahrPhysik(float Dt,float Gas,float Le,bool bBremse)
{
    const bool bM=InMine();FVector& O_=AKzWelt::WagenO[bM];float& G=AKzWelt::WagenG[bM];
	Gas = FMath::Clamp(Gas, -1.f, 1.f); Le = FMath::Clamp(Le, -1.f, 1.f); const float V0 = FahrV, Vm = 14 + 2.5f * S.Ger[Kz::GMotor], Zug = 1 + .2f * S.Ger[Kz::GMotor]; if (bBremse) FahrV = FMath::FInterpConstantTo(FahrV, 0, Dt, 15); else if (Gas > .05f) FahrV = FMath::Min(FahrV + Gas * (FahrV < 0 ? 13 : 5.2f * Zug * (1 - FahrV / (Vm * 1.36f))) * Dt, Vm); else if (Gas < -.05f) FahrV = FMath::Max(FahrV + Gas * (FahrV > 0 ? 13 : 4) * Dt, -5.f); else FahrV = FMath::FInterpConstantTo(FahrV, 0, Dt, 2.2f);
	FahrL = FMath::FInterpTo(FahrL, Le, Dt, 6); const float Lenk = FahrL * 28 / (1 + FMath::Max(0.f, FMath::Abs(FahrV) - 4) * .26f), Kr = FahrV * FMath::Tan(FMath::DegreesToRadians(Lenk)) / 2.46f, Dg = FMath::RadiansToDegrees(Kr) * Dt; Welt->WagenLenk = Lenk; const float AltG=G; const FVector2D F0(FRotator(0, G, 0).Vector()); G = FRotator::NormalizeAxis(G + Dg); FVector2D F(FRotator(0, G, 0).Vector()); const FVector2D Alt(O_); FVector2D P = Alt - F0 * 1.22 + F0 * FahrV * Dt + F * 1.22; const int32 K = bM ? 0 : Welt->StadtStufe();
	for (int32 E = -1; E < 2; E += 2) // zwei Kreise vorn und hinten halten den Wagen aus allem heraus
	{
		const double Abstand=AKzWelt::bZuk?(E<0?-1.28:.95):E*1.3;const double Rad=AKzWelt::bZuk?.98:1.08; FVector2D Q = P + F * Abstand; const FVector2D V = Q; auto Kiste = [&](double X, double Y, double Hx, double Hy) { const double Dx = Q.X - X, Dy = Q.Y - Y, A = Hx + Rad - FMath::Abs(Dx), C = Hy + Rad - FMath::Abs(Dy); if (A <= 0 || C <= 0) return; if (A < C) Q.X += Dx < 0 ? -A : A; else Q.Y += Dy < 0 ? -C : C; };
		if (bM) { const FVector2D Mo(AKzWelt::MineO()); Q -= Mo; Kiste(21.6, 21, .85, 2.1); Kiste(21.6, -31, .85, 2.1); Kiste(10.6, 3.4, .4, .5); for (float Y = -84; Y < 90; Y += 24) { Kiste(15.3, Y + 8, .1, .1); Kiste(23.8, Y - 4, .1, .1); } Q.X = FMath::Clamp(Q.X, 10.3, 24.6); Q += Mo; }
		else
		{
			for (const FKzMaschine& Ma : S.Masch) if (Ma.T != Kz::WMontage) { const FVector2D C = Kz::ZellOrt(Ma.Y * Kz::BX + Ma.X); Kiste(C.X, C.Y, 2.55, 2.55); } for (int32 Z : S.Dampf) { const FVector2D C = Kz::ZellOrt(Z); Kiste(C.X, C.Y, .9, .9); } for(int32 I=0;I<FKzStand::HandWerkMax;++I)if(S.HatHandWerk(I)){const FVector C=S.HandWerkOrt(I);Kiste(C.X,C.Y,1.35,1.35);} for(int32 I=0;I<2;++I){const FVector D=AKzWelt::TrainOrt(I);Kiste(D.X,D.Y,.9,.9);} if (S.Turm || S.Anteil() > .001) for (int32 I = 0; I < 4; ++I) Kiste(I & 1 ? 47.07 : -47.07, I & 2 ? 47.07 : -47.07, 17, 17); Kiste(1, 0, 2.2, 1.6);
			if (K == 0) FKzParis::Get().Schieb(Q, .1f, Rad);
		}
		if(!bM)Welt->ModulSchieb(Q,FVector(Alt+F0*Abstand,O_.Z),Rad,2.1f); AKzWelt::LagerSchieb(Q,Rad);
		P += Q - V;
	}
	if(S.Ger[Kz::GHaenger]>0)
	{
		// Test the *rendered* trailer footprint, not just the towing van. The shared pose
		// function keeps the axle/hitch connected and leaves the existing articulation intact.
		auto Kontakt=[&](const FVector& Achse,float Winkel){
			const FRotator D(0,Winkel,0); const FVector2D A(Achse);
			TArray<FVector2D> Teile[4]={
				{{-.98,-.727},{.98,-.727},{.98,.727},{-.98,.727}},
				{{-.291,.755},{.291,.755},{.291,.885},{-.291,.885}},
				{{-.291,-.885},{.291,-.885},{.291,-.755},{-.291,-.755}},
				{{1.77,0},{.9,.53},{.9,-.53}}
			};
			double Tiefe=0;
			for(auto& Form:Teile)for(FVector2D& V:Form)V=A+FVector2D(D.RotateVector(FVector(V,0)));
			auto Kiste=[&](FVector2D Mitte,double Hx,double Hy,float Dreh=0){
				if(FVector2D::DistSquared(A,Mitte)>FMath::Square(2.0+FMath::Sqrt(Hx*Hx+Hy*Hy)))return;
				const FRotator R(0,Dreh,0); const FVector2D U(R.Vector()),V(-U.Y,U.X);
				for(const auto& Form:Teile){
					double Abstand=1.e10;
					auto Trenn=[&](const FVector2D& N){
						double Lo=1.e10,Hi=-1.e10; for(const auto& X:Form){const double Q=FVector2D::DotProduct(X-Mitte,N);Lo=FMath::Min(Lo,Q);Hi=FMath::Max(Hi,Q);}
						const double H=Hx*FMath::Abs(FVector2D::DotProduct(U,N))+Hy*FMath::Abs(FVector2D::DotProduct(V,N)); Abstand=FMath::Min(Abstand,FMath::Min(Hi+H,H-Lo));
					};
					Trenn(U);Trenn(V);for(int32 I=0;I<Form.Num()&&Abstand>0;++I){const FVector2D E=Form[(I+1)%Form.Num()]-Form[I];Trenn(FVector2D(-E.Y,E.X).GetSafeNormal());}
					Tiefe=FMath::Max(Tiefe,Abstand);
				}
			};
			if(bM){
				const FVector2D Mo(AKzWelt::MineO());
				Kiste(Mo+FVector2D(21.6,21),.85,2.1);Kiste(Mo+FVector2D(21.6,-31),.85,2.1);Kiste(Mo+FVector2D(10.6,3.4),.4,.5);
				for(float Y=-84;Y<90;Y+=24){Kiste(Mo+FVector2D(15.3,Y+8),.1,.1);Kiste(Mo+FVector2D(23.8,Y-4),.1,.1);}
				// Same driving corridor as the van's 1.08 m circles, expressed as physical edges.
				for(const auto& Form:Teile)for(const auto& X:Form){Tiefe=FMath::Max(Tiefe,9.22-(X.X-Mo.X));Tiefe=FMath::Max(Tiefe,(X.X-Mo.X)-25.68);}
			}else{
				for(const FKzMaschine& Ma:S.Masch)if(Ma.T!=Kz::WMontage)Kiste(Kz::ZellOrt(Ma.Y*Kz::BX+Ma.X),2.55,2.55);
				for(int32 Z:S.Dampf)Kiste(Kz::ZellOrt(Z),.9,.9);
				for(int32 I=0;I<FKzStand::HandWerkMax;++I)if(S.HatHandWerk(I))Kiste(FVector2D(S.HandWerkOrt(I)),1.35,1.35);for(int32 I=0;I<2;++I)Kiste(FVector2D(AKzWelt::TrainOrt(I)),.9,.9);
				if(S.Turm||S.Anteil()>.001)for(int32 I=0;I<4;++I)Kiste(FVector2D(I&1?47.07:-47.07,I&2?47.07:-47.07),17,17);
				Kiste(FVector2D(1,0),2.2,1.6); for(const auto& Teil:Welt->ModulKontakte)if(Teil.Bounds.Min.Z<2.1&&Teil.Bounds.Max.Z>.08){const FVector C=Teil.Bounds.GetCenter(), H=Teil.Bounds.GetExtent();Kiste(FVector2D(C),H.X,H.Y);}
				if(K==0)for(const auto& Form:Teile)for(int32 I=0;I<Form.Num();++I){
					// Paris collision consists of boundary edges; sample each actual trailer edge.
					const auto& X=Form[I];const auto& Y=Form[(I+1)%Form.Num()];const int32 N=FMath::Max(1,FMath::CeilToInt32(FVector2D::Distance(X,Y)/.23));
					for(int32 J=0;J<N;++J){const FVector2D Q=FMath::Lerp(X,Y,double(J)/N);FVector2D Probe=Q;FKzParis::Get().Schieb(Probe,.1f,.14f);Tiefe=FMath::Max(Tiefe,FVector2D::Distance(Probe,Q));}
				}
			}
			for(const AKzWelt::FHind& H:AKzWelt::Hinder)if(!H.bWeg&&FMath::Abs(A.X-H.O.X)<10&&FMath::Abs(A.Y-H.O.Y)<10)Kiste(H.O+FVector2D(FRotator(0,H.G,0).RotateVector(FVector(H.Mi,0))),H.H.X,H.H.Y,H.G);
			return Tiefe;
		};
		FVector FreiO=AKzWelt::HaengO[bM]; float FreiG=AKzWelt::HaengG[bM];
		double Vor=Kontakt(FreiO,FreiG); const float Dreh=FMath::FindDeltaAngleDegrees(AltG,G);
		const int32 N=FMath::Max(1,FMath::Max(FMath::CeilToInt32(FVector2D::Distance(Alt,P)/.15),FMath::CeilToInt32(FMath::Abs(Dreh)/3.f)));
		int32 Frei=0; for(int32 I=1;I<=N;++I){
			const double Alpha=double(I)/N;const FVector2D Neu=FMath::Lerp(Alt,P,Alpha);const float NG=FRotator::NormalizeAxis(AltG+Dreh*Alpha);FVector Anh;float AnhG;
			AKzWelt::HaengPose(FVector(Neu,O_.Z),NG,FreiO,false,Anh,AnhG);const double NeuTiefe=Kontakt(Anh,AnhG);
			// Already intersecting in an older save? Permit escape without increasing overlap.
			if(NeuTiefe>FMath::Max(.0001,Vor+.0001))break;
			Frei=I;FreiO=Anh;FreiG=AnhG;Vor=NeuTiefe;
		}
		if(Frei<N){const double Alpha=double(Frei)/N;P=FMath::Lerp(Alt,P,Alpha);G=FRotator::NormalizeAxis(AltG+Dreh*Alpha);F=FVector2D(FRotator(0,G,0).Vector());}
		AKzWelt::HaengO[bM]=FreiO;AKzWelt::HaengG[bM]=FreiG;
	}
	if(Dt>0){const float Ist=(float)((P-Alt)|F)/Dt;const float Verlust=FMath::Abs(FahrV-Ist);const bool Kontakt=FMath::Abs(Ist)<FMath::Abs(FahrV)-.3f;
		if(Kontakt){if(FahrStossRuhe>=.16f&&Verlust>1.0f&&FMath::Abs(FahrV)>1.0f){const float Wucht=FMath::Clamp((Verlust-1.f)/9.f,0.f,1.f);LautBei(EKzLaut::AutoStoss,FVector(P.X,P.Y,O_.Z+.7),FMath::Lerp(.30f,.88f,Wucht),FMath::Lerp(1.13f,.89f,Wucht));FahrStossRuhe=0;}else if(FahrStossRuhe<.16f)FahrStossRuhe=0;if(Verlust>3&&bPad&&O.bWackeln)PlayDynamicForceFeedback(.5f,.15f,true,true,true,true);FahrV=Verlust>3?-FahrV*.15f:Ist;}
		else FahrStossRuhe=FMath::Min(.5f,FahrStossRuhe+Dt);
	}
	float B = bM ? .02f : K == 0 ? FKzParis::Get().Boden(P) : .1f; O_ = FVector(P.X, P.Y, FMath::FInterpTo((float)O_.Z, B, Dt, 14)); Pos = O_; const float Be = Dt > 0 ? (FahrV - V0) / Dt : 0; Welt->NickZ = FMath::Clamp(Be * .6f, -5.f, 3.5f); Welt->RollZ = FMath::Clamp(-FahrV * Kr * .85f, -7.5f, 7.5f); // die Ente neigt sich kraeftig
	Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + FMath::FindDeltaAngleDegrees(AltG,G)); MausRuhe += Dt; if (MausRuhe > .9f && FMath::Abs(FahrV) > 1.5f) { Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + FMath::FindDeltaAngleDegrees((float)Blick.Yaw, G) * FMath::Min(1.f, Dt * 2.4f)); Blick.Pitch = FMath::FInterpTo(Blick.Pitch, -10., Dt, 1.6f); }
	if (!bBusSim && AutoT < 0 && (bM ? FMath::Abs(P.Y) > 66 : P.Size() > (K < 9 ? 210 : 140))) { const float V = FahrV; Losfahren(); FahrV = V; }
}
FVector AKzSteuerung::FahrKamera() const
{
	const bool bM=InMine();const FVector C=AKzWelt::WagenO[bM];const FVector Anker=C+FVector(0,0,2.1);
    if(bHaube){const FVector Sicht=BusSitz>0?FVector(.65-.42*((BusSitz-1)/2),BusSitz&1?.34:-.34,1.43):FVector(AKzWelt::bZuk?1.70:.85,0,AKzWelt::bZuk?1.48:1.36);const FVector Haube=Welt->WagenT(bM).TransformPosition(Sicht);if(!Welt->KameraHindernis(S,Haube,.20f,bM,false))return Haube;return Welt->KameraSweep(S,Anker,Haube,.20f,bM,false,true);}
    FVector Wunsch=Anker-FRotator(FMath::Clamp(Blick.Pitch,-60.,12.),Blick.Yaw,0).Vector()*6.6;Wunsch.Z=FMath::Max(Wunsch.Z,C.Z+.6);if(bM)Wunsch.X=FMath::Max(Wunsch.X,AKzWelt::MineO().X+5);
    return Welt->KameraSweep(S,Anker,Wunsch,.24f,bM,false,true);
}
FString AKzSteuerung::FahrText(bool bZwei) const
{
    if(BusAktiv()&&BusSitz>=0&&bZwei)return FString::Printf(TEXT("%s  %d/%d"),BusSitz==0?TEXT("Fahrer"):TEXT("Mitfahrer"),KzBusSeats::Occupied(Netz->Bus.Sitze),KzBusSeats::Max);
	// Only show the configured exit key while the car is slow enough to leave.
	return bZwei || FMath::Abs(FahrV) >= 3 || AutoT >= 0 ? FString() : FString(TEXT("[{F}]"));
}
// ---------------------------------------------------------------- Aufzug am Kranmast
void AKzSteuerung::LiftAn(bool bHoch) { HandAus(); BauAn(-1); if (!bHoch) KranSelbst(false); bSteg = false; bLiftHoch = bHoch; LiftT = 0; VZ = 0; if (bHoch) Blick = FRotator(-6, 0, 0); }
void AKzSteuerung::LiftLauf(float Dt)
{
	const float Oben = Welt->LiftOben(), D = FMath::Clamp(Oben / 20, 3.f, 9.f), V = LiftT; LiftT = FMath::Min(1.f, LiftT + Dt / D); const float U = LiftT * LiftT * (3 - 2 * LiftT); Welt->LiftZ = FMath::Lerp(AKzWelt::LiftOrt().Z, (double)Oben, (double)(bLiftHoch ? U : 1 - U)); Pos = FVector(AKzWelt::LiftOrt().X, 0, Welt->LiftZ + .12); (void)V;
	if (LiftT >= 1) { LiftT = -1; if (bLiftHoch) { KranTurm = S.Turm; KranSelbst(true); bSteg = true; StegG = Welt->KH.G; } else { Pos = AKzWelt::PultOrt() + FVector(.6, 0, .1); Blick = FRotator(0, 0, 0); bBoden = true; } }
}
// ---------------------------------------------------------------- Oben auf der Galerie: vom Aufzug zur Kabine gehen
bool AKzSteuerung::StegFrei(const FVector2D& P) const
{
	const FVector L = FRotator(0, -Welt->KH.G, 0).RotateVector(FVector(P, 0)); const double R = P.Size(); if (L.Y < -4.25) return L.X > -.32 && L.X < .62 && L.Y > -5.75; if (L.Y < -3.2 && FMath::Abs(L.X) < .32) return true; // Kabine und Tuer
	return R > 1.6 && R < 3.55 && !(P.X > .9 && P.X < 3.1 && FMath::Abs(P.Y) > .6 && FMath::Abs(P.Y) < 1.05); // Aufzugkorb hat Seitenwaende
}
void AKzSteuerung::StegLauf(float Dt)
{
	if (S.Turm != KranTurm) { AnStart(); return; } if (S.Steht()) { LiftAn(false); return; } const float Dg = FMath::FindDeltaAngleDegrees(StegG, Welt->KH.G); StegG = Welt->KH.G; FVector2D P(Pos); const FVector L = FRotator(0, -StegG + Dg, 0).RotateVector(FVector(P, 0));
	if (L.Y < -3.6) { P = FVector2D(FRotator(0, Dg, 0).RotateVector(FVector(P, 0))); Blick.Yaw = FRotator::NormalizeAxis(Blick.Yaw + Dg); } // in der Kabine dreht man mit
	auto T = [this](FKey K) { return !bLauf && IsInputKeyDown(K) ? 1.f : 0.f; }; const FRotator G(0, Blick.Yaw, 0); const FVector V0 = G.Vector(), Q0 = FRotationMatrix(G).GetScaledAxis(EAxis::Y); FVector R = V0 * (T(O.Tasten[O.KVor]) + T(EKeys::Up) - T(O.Tasten[O.KZurueck]) - T(EKeys::Down)) + Q0 * (T(O.Tasten[O.KRechts]) + T(EKeys::Right) - T(O.Tasten[O.KLinks]) - T(EKeys::Left)); if (bPad && PadL.Size() > .2) R += V0 * PadL.Y + Q0 * PadL.X; R = R.GetClampedToMaxSize(1);
	if (!StegFrei(P)) P = L.Y < -3.9 ? FVector2D(Welt->StegOrt(.1f, -5.05f)) : P.GetSafeNormal() * FMath::Clamp(P.Size(), 1.7, 3.5); const FVector2D Ve(R.X * 3.6 * Dt, R.Y * 3.6 * Dt); double Weg = 0; for (const FVector2D& D : { FVector2D(Ve.X, 0), FVector2D(0, Ve.Y) }) if (StegFrei(P + D)) { P += D; Weg += D.Size(); }
	Pos = FVector(P, Welt->StegOrt(0, 0).Z); Welt->LiftZ = Welt->LiftOben(); VZ = 0; bBoden = true; Welt->Gang += Weg * .8f; if ((Schritt += Weg) > 1.1f) { Schritt = 0; SchrittTon(.5f); }
}
int32 AKzSteuerung::StegNah() const { const FVector L = FRotator(0, -Welt->KH.G, 0).RotateVector(FVector(Pos.X, Pos.Y, 0)); if (L.Y < -2.9 && FMath::Abs(L.X) < 1.1) return 1; return FVector2D::Distance(FVector2D(Pos), FVector2D(AKzWelt::LiftOrt())) < 1.4 ? 2 : 0; }
void AKzSteuerung::StegTat(bool bF) { const int32 N = StegNah(); if (N == 1 && !bF) KranAn(true); else if (N == 2) LiftAn(false); else Ton((int32)EKzTon::Nein); }
FString AKzSteuerung::StegText(bool bZwei) const { const int32 N = StegNah(); if (bZwei) return N == 2 ? FString(TEXT("Zur Kabine: um den Mast herum und durch die rote Tür")) : FString(TEXT("Zurück nach unten geht es mit dem Aufzug")); return N == 1 ? TEXT("[{E}]  an das Pult setzen") : N == 2 ? TEXT("[{E}]  mit dem Aufzug hinunter") : TEXT("Galerie am Kran"); }
