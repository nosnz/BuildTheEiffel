// Regeln der Mine im Vorgarten: graben, hacken, laden, fahren; dazu die Regeln fuer den Kran
#include "KzLogik.h"
#include "KzTurm.h"
#include "KzWelt.h"
using namespace Kz;
static FKzZahl Kl(const FKzZahl& A, const FKzZahl& B) { return A >= B ? B : A; }
void FKzStand::GartenNeu(int32 Saat)
{
	// A freshly refilled garden must never bury bought lamps or destroy ore in transit.
	MinenLampen.RemoveAll([](const FVector& P) { const FVector Lokal = P - AKzWelt::MineO(); return Lokal.X >= -14.5 && Lokal.X <= 8 && FMath::Abs(Lokal.Y) <= 11.5; });
	// Reset the hoist to safe surface storage before refilling, retaining every kg of cargo.
    FrachtRest=FrachtDauer=0; FrachtPhase=FrachtOben;
    FrachtOrt=AKzWelt::MineO()+FVector(7.5,-6,0); FrachtBasis=AKzWelt::MineO()+FVector(8.7,-6,0);
	GSaat = Saat; ++GNr; MineAir.Reset(); FMemory::Memzero(Tief); Knollen.Reset(); FRandomStream R((int32)(uint32(Saat)*7919u+13u));
	for (int32 V = 0; V < 900 && Knollen.Num() < 28; ++V)
	{
		const int32 I = Knollen.Num(); FKzKnolle K; K.Gr = R.FRandRange(.42f, .72f); K.X = I < 2 ? R.FRandRange(2.5f, 5.5f) : R.FRandRange(-12.5f, 6.5f); K.Y = I < 2 ? (I ? 3.f : -4.f) + R.FRandRange(-1.f, 1.f) : R.FRandRange(-9.5f, 9.5f); K.Z = I < 2 ? -.12f : -R.FRandRange(.45f, 1.75f); K.W = I % 3 == 1; K.N0 = K.N = FMath::RoundToInt32(8 + 26 * K.Gr);
		bool b = true; for (const FKzKnolle& Q : Knollen) b &= FMath::Square(Q.X - K.X) + FMath::Square(Q.Y - K.Y) > FMath::Square(2.1f); if (b) Knollen.Add(K);
	}
	float X = R.FRandRange(-2.f, 2.f), Y = R.FRandRange(-2.f, 2.f); for (float Z = -4.5f; Z > -497; Z -= 3) // die Ader fuehrt in Schlangenlinien nach unten
	{
		X = FMath::Clamp(X + R.FRandRange(-1.3f, 1.3f), -9.5f, 4.f); Y = FMath::Clamp(Y + R.FRandRange(-1.3f, 1.3f), -7.f, 7.f); FKzKnolle K; K.X = X; K.Y = Y; K.Z = Z + R.FRandRange(-.8f, .8f); K.Gr = R.FRandRange(.5f, .9f); K.W = Knollen.Num() % 3 == 1; K.N0 = K.N = FMath::RoundToInt32(8 + 26 * K.Gr); Knollen.Add(K);
	}
	for (FKzKnolle& K : Knollen) K.Z0 = K.Z;
}
float FKzStand::GartenZ(float X, float Y) const // Bodenhoehe, ausserhalb null
{
	if(MineVoxelMode())return MineSurface(X,Y); const float U = (X - GX0) / GSchritt, V = (Y - GY0) / GSchritt; if (U <= 0 || V <= 0 || U >= GN - 1 || V >= GN - 1) return 0; const int32 I = (int32)U, J = (int32)V; const float A = U - I, C = V - J; auto T = [&](int32 P, int32 Q) { return (float)Tief[Q * GN + P]; };
	return -.05f * FMath::Lerp(FMath::Lerp(T(I, J), T(I + 1, J), A), FMath::Lerp(T(I, J + 1), T(I + 1, J + 1), A), C);
}
bool FKzStand::Grabe(float X, float Y, int32 Bei) // eine Schaufel. Bei: Tiefe der Stelle in 5 cm, wichtig an einer Wand. Oben rutscht Erde nach, darunter bleibt der Fels senkrecht
{
	if(Bei>=0)return MineCarve(X,Y,-.05f*Bei); const float U = (X - GX0) / GSchritt, V = (Y - GY0) / GSchritt; if (U < 1 || V < 1 || U > GN - 2 || V > GN - 2) return false; const float Me = FMath::Min(40.f, 4.6f * FMath::Pow(1.12f, (float)Up[VHand]) * (1 + .4f * Ger[GSchaufel])); bool b = false; TArray<int32> Q; const float Radius=(float)MineDigRadius(); const int32 Reichweite=FMath::CeilToInt(3.f*Radius);
	auto Rand = [](int32 I, int32 J) { const int32 A = FMath::Min(FMath::Min(I, J), FMath::Min(GN - 1 - I, GN - 1 - J)); return A < 3 ? A * 9 : GTief; }; if (Bei < 0) Bei = FMath::RoundToInt32(GartenZ(X, Y) * -20);
	for (int32 J = FMath::Max(1, (int32)V - Reichweite); J <= FMath::Min(GN - 2, (int32)V + Reichweite + 1); ++J) for (int32 I = FMath::Max(1, (int32)U - Reichweite); I <= FMath::Min(GN - 2, (int32)U + Reichweite + 1); ++I)
	{
		const float D2 = FMath::Square(I - U) + FMath::Square(J - V), D = D2 / (3.6f*Radius*Radius); const int32 C = J * GN + I; int32 N = Tief[C]; if (D < 1) N += FMath::CeilToInt32(Me * (1 - D));
		if (D2 < 10*Radius*Radius) N = FMath::Max(N, FMath::RoundToInt32(Bei + Me - 9 * FMath::Sqrt(D2)/Radius)); N = FMath::Min(N, Rand(I, J)); if (N > Tief[C]) { Tief[C] = (uint16)N; b = true; Q.Add(C); } // so bleibt der Schacht drei Meter weit
	}
	while (Q.Num()) { const int32 C = Q.Pop(EAllowShrinking::No), I = C % GN, J = C / GN; for (int32 K = 0; K < 4; ++K) { const int32 A = I + (K == 0) - (K == 1), Z = J + (K == 2) - (K == 3); if (A < 1 || Z < 1 || A > GN - 2 || Z > GN - 2) continue; const int32 N = FMath::Min(FMath::Min(Tief[C] - 9, GErde), Rand(A, Z)); if (uint16& T = Tief[Z * GN + A]; T < N) { T = (uint16)N; Q.Add(Z * GN + A); } } }
	if (b) { Sacken(); ++GNr; ++Griffe; } return b;
}
void FKzStand::Sacken() { for (FKzKnolle& K : Knollen) if (const float G = MineVoxelMode()?MineFloor(K.X,K.Y,K.Z):GartenZ(K.X,K.Y); K.N > 0 && (!MineVoxelMode()||!MineSolid(K.X,K.Y,K.Z)) && G < K.Z - K.Gr * .55f) K.Z = G + K.Gr * .2f; } // freigegrabene Brocken fallen auf den Grund
FKzZahl FKzStand::HackKraft() const { double F = 1; for (int32 I = 0; I < ZeugZahl; ++I) if (Zeug & (1 << I)) F = FMath::Max(F, Kz::Zeug[I].F[0]); return Griff(WErz) * (F * FMath::Pow(1.35, (double)Ger[GHacke])); }
FKzZahl FKzStand::KorbMax() const { FKzStand* T = const_cast<FKzStand*>(this); const double A = Schwung, B = HandRausch; T->Schwung = T->HandRausch = 0; const FKzZahl G = Griff(WErz); T->Schwung = A; T->HandRausch = B; return G * (15 * FMath::Pow(1.3, (double)Ger[GHacke]) * KorbFaktor()); }
FKzZahl FKzStand::AutoMax() const { return KorbMax() * (FMath::Pow(1.3, -(double)Ger[GHacke]) * Nutzlast / .15 * FMath::Pow(1.4, (double)Ger[GAuto]) * (1 + .6 * Ger[GHaenger]) * TransportFaktor() / KorbFaktor()); }
FKzZahl FKzStand::Hacke(int32 I, FKzZahl Rest)
{
	if (!Knollen.IsValidIndex(I) || !Frei(Knollen[I]) || Rest.M <= 0) return FKzZahl(); ++Griffe; Schwung = FMath::Min(1.0, Schwung + .03); --Knollen[I].N; ++GNr; if (!Knollen[I].N && Edel(I)) { EdelFund = (Rate(Engpass()) * 45 + Griff(WMontage) * 60) * Lohn(); Geld = Geld + EdelFund; } return Kl(HackKraft() * HandF() * (1 + 2 * FMath::Clamp(Knollen[I].Z0 / -500., 0., 1.)) * MineFaktor(), Rest); /* ganz unten ist das Erz dreimal so reich */
}
FKzZahl FKzStand::Lade(FKzZahl* Korb) // Korb in die Ente an der Mine
{
	FKzZahl Su; for (int32 W = 0; W < 2; ++W) { const FKzZahl X = Kl(Korb[W], AutoMax() - (Fuhre[1][0] + Fuhre[1][1])); if (X.M <= 0) continue; Korb[W] = Korb[W] - X; if (!(Korb[W] >= FKzZahl(1e-9))) Korb[W] = FKzZahl(); Fuhre[1][W] = Fuhre[1][W] + X; Su = Su + X; } return Su;
}
FKzZahl FKzStand::LadeAus() // ein Arm voll aus der Ente an der Baustelle in den Vorrat
{
	FKzZahl Su; const FKzZahl Je = AutoMax() * (1 / 8.); for (int32 W = 0; W < 2; ++W) { const FKzZahl X = Kl(Kl(Fuhre[0][W], Je - Su), (Platz() * 2 + AutoMax()) - Lager[4 + W]); if (X.M <= 0) continue; Fuhre[0][W] = Fuhre[0][W] - X; if (!(Fuhre[0][W] >= FKzZahl(1e-6))) Fuhre[0][W] = FKzZahl(); Lager[4 + W] = Lager[4 + W] + X; Su = Su + X; } return Su;
}
float FKzStand::GartenRest() const { int32 A = 0, C = 0; for (const FKzKnolle& K : Knollen) { A += K.N; C += K.N0; } return C ? (float)A / C : 0; }
bool FKzStand::Fahre(bool bZurMine) // true: der Garten ist frisch aufgeschuettet
{
	bFrachtAutoMine=bZurMine; if (!bZurMine) { for (int32 W = 0; W < 2; ++W) { Fuhre[0][W] = Fuhre[0][W] + Fuhre[1][W]; Fuhre[1][W] = FKzZahl(); } } return false; // exhausted plots persist until an explicit purchase/switch
}
// ---------------------------------------------------------------- Mine equipment (world coordinates in metres)
bool FKzStand::LampeSetzen(const FVector& P)
{
	if (MinePlotLampTotal() >= FMath::Min(16, Ger[GLampe]) || P.ContainsNaN()) return false;
	FVector Q = P; const bool bM = P.X > 4000;
	if (bM)
	{
		const FVector Lokal = P - AKzWelt::MineO();
		if (Lokal.X < -14.25 || Lokal.X > 25.25 || FMath::Abs(Lokal.Y) > (Lokal.X < 8.7 ? 10.75 : 69.5) || P.Z < -500 || P.Z > 3) return false;
		const float Boden = Lokal.X < 8 ? (MineVoxelMode()?MineBodyFloor(Lokal.X,Lokal.Y,Lokal.Z,.22f):MineFloor(Lokal.X,Lokal.Y,Lokal.Z+.07f)) : Lokal.X > 14 && Lokal.X < 16 ? .14f : 0.f;
		if (FMath::Abs(P.Z - Boden) > .85f || (MineVoxelMode()&&!MineFits(Lokal.X,Lokal.Y,Boden,1.35f,.22f))) return false; Q.Z = Boden;
	}
	else if (FVector2D(P).Size() > 265 || P.Z < -.5 || P.Z > 5) return false;
	// Prefer one stable, spaced fixture per spot rather than overlapping lights.
	for (const FVector& Standort : MinenLampen) if (FVector::DistSquared(Standort, Q) < FMath::Square(1.25)) return false;
	MinenLampen.Add(Q); return true;
}
// Real two-stage freight interaction: empty cage lowers first; only a nearby player may load it on arrival.
static bool FrachtGrund(const FKzStand& S,const FVector& Lokal,float& Boden)
{
    if(Lokal.ContainsNaN()||Lokal.X< -14||Lokal.X>7.9||FMath::Abs(Lokal.Y)>10.9||Lokal.Z>=-1.8||Lokal.Z< -500) return false;
    Boden=S.MineVoxelMode()?S.MineBodyFloor(Lokal.X,Lokal.Y,Lokal.Z,.62f):S.MineFloor(Lokal.X,Lokal.Y,Lokal.Z+.07f);
    return FMath::Abs(Lokal.Z-Boden)<=.85f&&S.MineBodySky(Lokal.X,Lokal.Y,Boden,.62f);
}
bool FKzStand::FrachtRufen(const FVector& P)
{
    if(Ger[GFrachtLift]<=0||FrachtPhase!=FrachtOben||FrachtRest>0||Fracht[0].M>0||Fracht[1].M>0)return false;
    const FVector M=AKzWelt::MineO(), Lokal=P-M;float Boden=0;
    if(!FrachtGrund(*this,Lokal,Boden))return false;
    // The cage descends beside the player, never visually through the player standing below it.
    for(float R:{.90f,1.10f,1.30f})for(int32 A=0;A<8;++A)
    {
        const float T=A*PI/4;const FVector Q=Lokal+FVector(R*FMath::Cos(T),R*FMath::Sin(T),0);
        float ZielB=0; FVector Land,Basis;
        if(!FrachtGrund(*this,Q,ZielB)||FMath::Abs(ZielB-Boden)>.55f||!MineHoistLanding(FVector(Q.X,Q.Y,ZielB),Land,Basis)||FVector::Dist2D(Q,Basis)>5.f)continue;
        FrachtOrt=M+FVector(Q.X,Q.Y,ZielB);FrachtBasis=M+Basis;
        FrachtDauer=FrachtRest=1.2f+FMath::Abs(ZielB)/4.f;
        FrachtPhase=FrachtRunter;return true;
    }
    return false;
}
bool FKzStand::FrachtNahOben(const FVector& P) const
{
    const FVector Basis=FrachtBasis.X>4000?FrachtBasis:AKzWelt::MineO()+FVector(8.7,-6,0);
    return !P.ContainsNaN()&&P.X>4000&&FMath::Abs(P.Z-Basis.Z)<1.5f&&FVector::Dist2D(P,Basis)<3.f;
}
bool FKzStand::FrachtRueckruf(const FVector& P)
{
    if(Ger[GFrachtLift]<=0||FrachtPhase!=FrachtUnten||FrachtRest>0||!FrachtNahOben(P)||Fracht[0].M>0||Fracht[1].M>0||FrachtBlockiert())return false;
    FrachtPhase=FrachtHoch;FrachtDauer=FrachtRest=1.2f+FMath::Abs(FrachtOrt.Z)/4.f;return true;
}
bool FKzStand::FrachtBlockiert() const
{
    if(FrachtPhase==FrachtOben)return false;
    const FVector Lokal=FrachtOrt-AKzWelt::MineO();
    if(Lokal.ContainsNaN()||Lokal.X< -14||Lokal.X>7.9||FMath::Abs(Lokal.Y)>10.9||Lokal.Z< -500||Lokal.Z>=-1.8)return true;
    const FVector B=FrachtBasis-AKzWelt::MineO();
    return !MineBodySky(Lokal.X,Lokal.Y,Lokal.Z,.62f)||MineSolid(Lokal.X,Lokal.Y,Lokal.Z+.025f)||(FrachtBasis.X>4000&&!MineSolid(B.X,B.Y,B.Z-.08f));
}
float FKzStand::FrachtKorbZ() const
{
    if(FrachtPhase==FrachtOben)return .25f;
    if(FrachtPhase==FrachtUnten)return (float)FrachtOrt.Z;
    const float U=FrachtDauer>0?FMath::Clamp(1.f-FrachtRest/FrachtDauer,0.f,1.f):1.f;
    const float T=U*U*(3.f-2.f*U);
    return FrachtPhase==FrachtRunter?FMath::Lerp(.25f,(float)FrachtOrt.Z,T):FMath::Lerp((float)FrachtOrt.Z,.25f,T);
}
FKzZahl FKzStand::FrachtLaden(FKzZahl* Korb,const FVector& P)
{
    if(!Korb||Ger[GFrachtLift]<=0||FrachtPhase!=FrachtUnten||FrachtRest>0||FrachtBlockiert()||Fracht[0].M>0||Fracht[1].M>0||P.ContainsNaN()||FVector::Dist2D(P,FrachtOrt)>1.65f||FMath::Abs(P.Z-FrachtOrt.Z)>.85f)return FKzZahl();
    float Boden=0;if(!FrachtGrund(*this,P-AKzWelt::MineO(),Boden))return FKzZahl();
    FKzZahl Su;const FKzZahl Max=KorbMax();
    for(int32 I=0;I<2;++I){const FKzZahl X=Kl(Korb[I],Max-Su);if(X.M<=0)continue;Korb[I]=Korb[I]-X;Fracht[I]=Fracht[I]+X;Su=Su+X;}
    if(Su.M>0){FrachtPhase=FrachtHoch;FrachtDauer=FrachtRest=1.2f+FMath::Abs(FrachtOrt.Z)/4.f;}
    return Su;
}
bool FKzStand::FrachtAutoDa() const
{
    if(!bFrachtAutoMine)return false;
    // The mine loading lane beside the garden, not the distant road or building site.
    const FVector Lokal=AKzWelt::WagenO[1]-AKzWelt::MineO();
    return !Lokal.ContainsNaN()&&Lokal.X>=8.3&&Lokal.X<=25.25&&FMath::Abs(Lokal.Y)<=15&&FMath::Abs(Lokal.Z)<1.5;
}
void FKzStand::FrachtTick(float Dt)
{
    if(!FMath::IsFinite(Dt)||Dt<=0)return;
    if(FrachtPhase==FrachtRunter||FrachtPhase==FrachtHoch)
    {
        // Hold the exact current cable length while obstructed; neither teleport nor drop goods.
        if(FrachtBlockiert())return;
        FrachtRest=FMath::Max(0.f,FrachtRest-Dt);
        if(FrachtRest<=0){FrachtPhase=FrachtPhase==FrachtRunter?FrachtUnten:FrachtOben;FrachtDauer=0;}
    }
    if(FrachtPhase==FrachtOben)FrachtEntladen();
}
FKzZahl FKzStand::FrachtEntladen()
{
    if(Ger[GFrachtLift]<=0||FrachtPhase!=FrachtOben||FrachtRest>0||!FrachtAutoDa()||(Fracht[0].M<=0&&Fracht[1].M<=0))return FKzZahl();
    FKzZahl Su;for(int32 I=0;I<2;++I){const FKzZahl X=Kl(Fracht[I],AutoMax()-(Fuhre[1][0]+Fuhre[1][1]));if(X.M<=0)continue;Fracht[I]=Fracht[I]-X;Fuhre[1][I]=Fuhre[1][I]+X;Su=Su+X;}return Su;
}
void FKzStand::FrachtRestore(bool bNeuePhase)
{
    const FVector M=AKzWelt::MineO();
    // Old NIETE 1 saves contain only an ascending loaded cage and remaining time.
    if(!bNeuePhase){FrachtPhase=FrachtRest>0&&(Fracht[0].M>0||Fracht[1].M>0)?FrachtHoch:FrachtOben;bFrachtAutoMine=false;FrachtBasis=FVector::ZeroVector;}
    if(FrachtPhase<FrachtOben||FrachtPhase>FrachtHoch)FrachtPhase=FrachtOben;
    if(FrachtRest<=0){if(FrachtPhase==FrachtRunter)FrachtPhase=FrachtUnten;else if(FrachtPhase==FrachtHoch)FrachtPhase=FrachtOben;}
    if(FrachtPhase==FrachtOben||FrachtPhase==FrachtUnten)FrachtRest=FrachtDauer=0;
    if(FrachtOrt.X<4000||FrachtOrt.ContainsNaN()){FrachtOrt=M+FVector(7.5,-6,0);FrachtPhase=FrachtOben;FrachtRest=FrachtDauer=0;}
    if(FrachtBasis.X<4000||FrachtBasis.ContainsNaN())
    {
        FVector Land,Basis;
        FrachtBasis=MineHoistLanding(FrachtOrt-M,Land,Basis)?M+Basis:M+FVector(8.7,-6,0);
    }
}
// ---------------------------------------------------------------- Kran
int32 FKzStand::KranFertig() const { const TArray<int32>& G = AKzWelt::ModulGrenzen(); const int32 N = (int32)(Anteil() * G.Last() + 1e-6); int32 R = 0; for (int32 E : G) if (E <= N) R = E; else break; return R; }
int32 FKzStand::KranBis() const { const TArray<int32>& G = AKzWelt::ModulGrenzen(); int32 N = 0; for (int32 E : G) if (E > Gesetzt && ++N == 3) return E; return G.Last(); } // auf dem Bauplatz ist Platz fuer drei Grossteile
int32 FKzStand::KranWartet() const { const double X = Anteil() * AKzWelt::ModulGrenzen().Last() + 1e-6; int32 N = 0; for (int32 E : AKzWelt::ModulGrenzen()) { if (E > X) break; N += E > Gesetzt; } return N; }
bool FKzStand::Setze(int32 Ende, bool bPunkt)
{
	const TArray<int32>& G = AKzWelt::ModulGrenzen(); int32 E = -1; for (int32 Q : G) if (Q > Gesetzt) { E = Q; break; } if (E != Ende || E > KranFertig()) return false; const FKzZahl X = TeileBei((double)E / G.Last()) - TeileBei((double)Gesetzt / G.Last()); Gesetzt = E; Geld = Geld + X * Lohn() * (bPunkt ? .6 : .3); return true;
}

// ---------------------------------------------------------------- Hired mining team and automatic logistics
// Same mine deposits, terrain, and pickup inventory as manual mining. A stable priority
// favours accessible deposits, then nearby shallow ones. No manufactured free ore.
bool FKzStand::MineWorkerSet(int32 Slot,int32 Mode)
{
	if(Slot<0||Slot>=FMath::Clamp(SkillLevel(Kz::SKMineWorkers),0,5)||Mode<0||Mode>2)return false;
	MineWorkerModes[Slot]=Mode; return true;
}
void FKzStand::MineWorkerTargets(int32 (&Targets)[5]) const
{
	for(int32& Id:Targets)Id=-1;
	const int32 Crew=FMath::Clamp(SkillLevel(Kz::SKMineWorkers),0,5);
	if(Crew==0)return;
	struct FCandidate { int32 I=-1; float Cost=0; };
	FCandidate Best[2][5]; int32 Count[2]={};
	for(int32 I=0;I<Knollen.Num();++I)
	{
		const FKzKnolle& K=Knollen[I]; if(K.N<=0||K.W>1)continue; if(MineVoxelMode()&&Frei(K)&&!MineSky(K.X,K.Y,K.Z))continue;
		const float Boden=GartenZ(K.X,K.Y), Gap=FMath::Max(0.f,Boden-(K.Z+K.Gr*.45f));
		const float Cost=(Gap<=.00001f?0.f:1000.f)+Gap*10.f+FMath::Abs(K.Z0)*.10f+FMath::Abs(K.X)*.018f+FMath::Abs(K.Y)*.018f;
		const int32 W=K.W; int32 A=0;while(A<Count[W]&&Best[W][A].Cost<=Cost)++A;
		if(A>=Crew)continue;Count[W]=FMath::Min(Count[W]+1,Crew);
		for(int32 J=Count[W]-1;J>A;--J)Best[W][J]=Best[W][J-1];Best[W][A]={I,Cost};
	}
	// Specialists reserve suitable targets before flexible workers. When there are fewer
	// matching deposits than workers, allow sharing only those matching the assignment.
	for(int32 Pass=0;Pass<2;++Pass)for(int32 Slot=0;Slot<Crew;++Slot)
	{
		const int32 Mode=MineWorkerModes[Slot]; if((Mode==0)!=(Pass==1))continue;
		for(int32 Reuse=0;Reuse<2&&Targets[Slot]<0;++Reuse)
		{
			float Cost=1e30f;for(int32 W=0;W<2;++W){if(Mode!=0&&Mode!=W+1)continue;for(int32 J=0;J<Count[W];++J){const FCandidate& C=Best[W][J];bool Used=false;for(int32 Id:Targets)Used|=Id==C.I;if(!Reuse&&Used)continue;if(C.Cost<Cost){Cost=C.Cost;Targets[Slot]=C.I;}}}
		}
	}
}
int32 FKzStand::MineWorkerTarget(int32 Slot) const
{
	if(Slot<0||Slot>=5)return -1;int32 Targets[5];MineWorkerTargets(Targets);return Targets[Slot];
}

void FKzStand::MineAutomationTick(float Dt)
{
	// Multiplayer guests consume snapshots; only the authority changes deposits or inventory.
	if(bSpiegel || !FMath::IsFinite(Dt) || Dt<=0) return;
	Dt=FMath::Min(Dt,10.f);
	const int32 Crew=FMath::Clamp(SkillLevel(Kz::SKMineWorkers),0,5), Blast=FMath::Clamp(SkillLevel(Kz::SKMineBlast),0,3), Haul=FMath::Clamp(SkillLevel(Kz::SKMineHaul),0,3);
	if(Crew<=0){MineWorkClock=MineHaulClock=0;return;}
	if(Knollen.IsEmpty() && GNr==0)GartenNeu(GSaat);

	// Transfer mine stock first, opening room at the existing collection point. Keep
	// the same (larger) hand-delivery capacity of ore/coal, and never discard overflow.
	if(Haul>0)
	{
		MineHaulClock+=Dt;
		for(int32 Cycle=0;Cycle<4&&MineHaulClock>=3.f; ++Cycle)
		{
			MineHaulClock-=3.f;
			FKzZahl Left=AutoMax()*(.10*Haul);
			for(int32 W=0;W<2;++W)
			{
				const FKzZahl X=Kl(Kl(Fuhre[1][W],Left),Platz()*2+AutoMax()-Lager[4+W]);
				if(X.M<=0)continue;
				Fuhre[1][W]=Fuhre[1][W]-X;Lager[4+W]=Lager[4+W]+X;Left=Left-X;
			}
		}
	}
	else MineHaulClock=0;

	MineWorkClock+=Dt;
	constexpr float Arbeitstakt=2.5f;
	for(int32 Cycle=0;Cycle<4 && MineWorkClock>=Arbeitstakt; ++Cycle)
	{
		MineWorkClock-=Arbeitstakt;
		int32 Targets[5];MineWorkerTargets(Targets);
		for(int32 I=0;I<Crew;++I)
		{
			const int32 Id=Targets[I]; if(!Knollen.IsValidIndex(Id))continue;
			FKzKnolle& K=Knollen[Id]; if(K.N<=0||K.W>1||(MineWorkerModes[I]!=0&&MineWorkerModes[I]!=K.W+1))continue;
			const FKzZahl Kraft=HackKraft()*(.50*(1+2*FMath::Clamp(K.Z0/-500.,0.,1.))*MineFaktor());
			if(Kraft.M<=0 || !(AutoMax()-(Fuhre[1][0]+Fuhre[1][1])>=Kraft))continue;
			if(!Frei(K))
			{
				// Autonomous digging uses the existing garden geometry routine, with no
				// player swing/combo/stat credit. The worker keeps at it until accessible.
				const double HandGriffe=Griffe; if(MineVoxelMode()) MineCarve(K.X,K.Y,GartenZ(K.X,K.Y)-.10f); else Grabe(K.X,K.Y); Griffe=HandGriffe; continue;
			}
			// Optional fictional mining upgrade simply grants additional chunk strikes.
			for(int32 N=0;N<1+Blast&&K.N>0;++N)
			{
				const FKzZahl FreiPlatz=AutoMax()-(Fuhre[1][0]+Fuhre[1][1]);
				if(!(FreiPlatz>=Kraft))break;
				--K.N; Fuhre[1][K.W]=Fuhre[1][K.W]+Kraft; ++GNr;
				if(K.N==0&&Edel(Id)){EdelFund=(Rate(Engpass())*45+Griff(WMontage)*60)*Lohn();Geld=Geld+EdelFund;}
			}
		}
	}
}