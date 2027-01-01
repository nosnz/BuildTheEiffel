// Foerderbaender, Karren, Schleuder, Drohnen, Strom und der grosse Kran, der die am Boden gebauten Grossteile auf den Turm setzt. Orte in Metern
#include "KzWelt.h"
#include "KzFabrikPorts.h"
#include "KzTurm.h"
#include "KzParis.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraComponent.h"
static constexpr float Sz = 100 / AKzWelt::W; // Meter in Szene
static const FVector2D Bett(52, 0); static constexpr float BettGr = 16;
enum EGk { KBand, KMotor, KWeiche, KKarren, KSchleuder, KRohr, KNest, KStrom, KRad, KHantel, KLauf, KZulage, KDrohne, KKurveL, KKurveR, KKarrenRad };
static TArray<int8> BandHer; // je Bandzelle: Richtung, aus der die Ware kommt, wenn das Band dort eine Kurve macht, sonst -1
static const FVector2D Ri[4] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
static FVector2D Bogen(const FVector2D& M, int32 Her, int32 Raus, float X) { const FVector2D C = M - Ri[Her] + Ri[Raus]; const float A = X * HALF_PI; return C - Ri[Raus] * FMath::Cos(A) + Ri[Her] * FMath::Sin(A); }
static float Drall(int32 Her, int32 Raus) { return (Raus - Her + 4) % 4 == 1 ? 90.f : -90.f; }
static float Weich(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3 - 2 * T); }

// ---------------------------------------------------------------- Foerderbaender
FVector AKzWelt::FBandWeg::Bei(float D, float* Dreh, float* Neig) const
{
	for (int32 I = 1; I < P.Num(); ++I) { const FVector R = P[I] - P[I - 1]; const float L = R.Size(); if (D <= L || I == P.Num() - 1) { if (Dreh) *Dreh = R.Rotation().Yaw; if (Neig) *Neig = R.Rotation().Pitch; return P[I - 1] + R * FMath::Clamp(D / FMath::Max(L, .01f), 0.f, 1.f); } D -= L; } return FVector::ZeroVector;
}
bool AKzWelt::BandBei(const FVector2D& P, FVector2D& Zug) const
{
	Zug = FVector2D::ZeroVector; const int32 C = Kz::ZellBei(P); if (C < 0 || !BandK.IsValidIndex(C) || !BandK[C]) return false; const int32 D = BandK[C] - 1; const FVector2D M = P - Kz::ZellOrt(C);
	if (D < 4 && BandHer.IsValidIndex(C) && BandHer[C] >= 0) { const int32 H = BandHer[C], L = BandLi[C]; const FVector2D V = M + Ri[H] - Ri[D]; const double Ra = V.Size(); if (Ra < .25 || Ra > 1.75) return false; const FVector2D N = V / Ra; FVector2D T(-N.Y, N.X); if ((T | (Ri[H] + Ri[D])) < 0) T = -T; Zug = T * BandV * (LinieAn.IsValidIndex(L) ? LinieAn[L] : 0) - N * (Ra - 1) * (L >= 0 ? .8 : 0); return true; }
	if (D < 4) { const double Q = D % 2 ? M.X : M.Y; if (FMath::Abs(Q) > .75) return false; static const FVector2D R[4] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } }; const int32 L = BandLi[C]; Zug = R[D] * BandV * (LinieAn.IsValidIndex(L) ? LinieAn[L] : 0) - (D % 2 ? FVector2D(M.X, 0) : FVector2D(0, M.Y)) * (L >= 0 ? .8 : 0); } return true;
}
void AKzWelt::Fabrik(const FKzStand& S, float Dt) // Baender und was darauf faehrt
{
	static const FVector2D R[4] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } }; auto Fuell = [this](int32 K, const TArray<FTransform>& T) { auto* C = GK[K].Get(); C->ClearInstances(); if (T.Num()) { C->AddInstances(T, false); for (int32 J = 0; J < T.Num(); ++J) Setz(C, J, FLinearColor(1, 1, 1)); } C->MarkRenderStateDirty(); };
	if (!GK.Num() || !GK[0]) return; const int32 Nl = S.Linien.Num(); BandV = FMath::Min(4.f, 1.8f + .22f * S.Ger[Kz::GBand]);
	// Pure rotation does not rebuild the material graph or its time state.
	uint32 BildNr=S.NetzNr; for(const FKzMaschine& M:S.Masch) BildNr=HashCombine(BildNr,GetTypeHash(M.Dreh));
	if (FabNr != BildNr || !BandK.Num())
	{
		FabNr = BildNr; BandK = TArray<uint8>(S.Band, Kz::BX * Kz::BY); BandLi.Init(-1, BandK.Num()); LinieMax.Init(1, Nl); TArray<int32> Wie; Wie.Init(0, BandK.Num()); TArray<int32> Her; Her.Init(0, BandK.Num()); TArray<uint8> Aus; Aus.Init(0, BandK.Num()); for (const FKzLinie& L : S.Linien) for (const auto& Z : L.Zellen) { ++Wie[Z.C]; Her[Z.C] = Z.Her; Aus[Z.C] |= 1 << Z.Her; } BandHer.Init(-1, BandK.Num()); for (int32 C = 0; C < BandK.Num(); ++C) if (BandK[C] && BandK[C] < 5) { const int32 D = BandK[C] - 1, X = C % Kz::BX, Y = C / Kz::BX; if (!Aus[C]) for (int32 E = 0; E < 4; ++E) { const int32 A = X - (int32)Ri[E].X, U = Y - (int32)Ri[E].Y; if (A >= 0 && U >= 0 && A < Kz::BX && U < Kz::BY && BandK[U * Kz::BX + A] == E + 1) Aus[C] |= 1 << E; } for (int32 E = 0; E < 4; ++E) if (Aus[C] == 1 << E && E != D && E != (D + 2) % 4) BandHer[C] = (int8)E; } for (int32 I = 0; I < Nl; ++I) for (const auto& Z : S.Linien[I].Zellen) { BandLi[Z.C] = I; LinieMax[I] = FMath::Max(LinieMax[I], Wie[Z.C]); }
		TArray<FTransform> Ba, We, Ku[2]; for (int32 C = 0; C < BandK.Num(); ++C) if (BandK[C]) { if(BandK[C]==5)continue; if (BandHer[C] >= 0) { Ku[Drall(BandHer[C], BandK[C] - 1) > 0].Add(FTransform(FRotator(0, BandHer[C] * 90, 0), FVector(Kz::ZellOrt(C), .02) * 100)); continue; } const int32 D = BandK[C] - 1; const FTransform T(FRotator(0, D * 90, 0), FVector(Kz::ZellOrt(C), .02) * 100); Ba.Add(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2, 1, 1)) * T); } // Physical transition sections: the lattice edge alone is not the machine's loading face.
        if(BandKupplung)BandKupplung->ClearInstances();auto Kupplung=[&](const FVector2D& P,int32 D,bool bPort){if(!BandKupplung)return;const FVector2D Q=R[(D+1)%4];const FRotator Rot(0,D*90,0);for(float Sg:{-1.f,1.f}){const FVector2D Pos=P+Q*(Sg*.53f);const int32 I=BandKupplung->AddInstance(FTransform(Rot,FVector(Pos,.39)*100,FVector(bPort?.28f:.16f,.16f,.20f)));Setz(BandKupplung,I,FLinearColor(.35,.38,.40));}const int32 I=BandKupplung->AddInstance(FTransform(Rot,FVector(P,.31)*100,FVector(.12f,1.04f,.05f)));Setz(BandKupplung,I,FLinearColor(.23,.25,.27));};
        for(int32 C=0;C<BandK.Num();++C)if(BandK[C]){const int32 X=C%Kz::BX,Y=C/Kz::BX,V=BandK[C];for(int32 D=0;D<4;++D){const int32 U=X+(int32)R[D].X,Q=Y+(int32)R[D].Y;if(U<0||U>=Kz::BX||Q<0||Q>=Kz::BY)continue;const int32 N=Q*Kz::BX+U,M=S.MaschineBei(N);const bool bOut=V==D+1||V==5;const bool bIn=(V==5||V==(D+2)%4+1)&&M>0&&Kz::WareVon(S.Masch[M].T)>=0;bool bConnected=false;
        if(M>=0){for(const FKzLinie& L:S.Linien){if(L.Von==M&&bIn&&L.Zellen.Num()&&L.Zellen[0].C==C)bConnected=true;if(bOut&&L.Nach.Contains(M)&&L.Zellen.ContainsByPredicate([&](const FKzLinie::FZelle& Z){return Z.C==C;}))bConnected=true;}if(bConnected){Kupplung(Kz::ZellOrt(C)+R[D],D,true);const FVector2D O=Kz::ZellOrt(C)+R[D]*1.30;Ba.Add(FTransform(FRotator(0,D*90,0),FVector(O,.02)*100,FVector(.62,1,1)));}}
        else if(V==5&&BandK[N]&&BandK[N]!=5&&BandK[N]==D+1&&D!=Her[C]&&D!=(Her[C]+2)%4){Kupplung(Kz::ZellOrt(C)+R[D],D,false);}else if(V==D+1&&BandK[N]&&(BandK[N]==5||BandK[N]!=(D+2)%4+1)){Kupplung(Kz::ZellOrt(C)+R[D],D,false);}}}
        // A material outlet stays visible even before a conveyor is bought.
        // Connected routes keep their real attachment and existing couplings.
        auto Block=[&](const FVector2D& P,float H,int32 D,const FVector& Mass,const FLinearColor& Farbe,float Extra=0.f)
        {
            if(!BandKupplung)return;
            const int32 I=BandKupplung->AddInstance(FTransform(FRotator(0,D*90.f+Extra,0),FVector(P,H)*100,Mass));
            Setz(BandKupplung,I,Farbe);
        };
        const FLinearColor Stahl(.25f,.28f,.30f),Deck(.11f,.13f,.15f),Messing(.90f,.57f,.15f),Einlauf(.36f,.56f,.63f),Sperre(.55f,.26f,.13f);
        auto Pfeil=[&](const FVector2D& P,int32 D,const FLinearColor& Farbe)
        {
            // Two raised, bevelled strips form an unambiguous pointing chevron.
            const FVector2D Q=R[(D+1)%4];
            for(float Sg:{-1.f,1.f})Block(P+Q*(Sg*.105f)-R[D]*.06,.485f,D,FVector(.30f,.065f,.025f),Farbe,-Sg*45.f);
        };
        for(int32 I=1;I<S.Masch.Num();++I)
        {
            for(const auto& Port:KzPorts::MaschinenAuslaesse(S,I))
            {
                const int32 D=Port.D;
                const FVector2D O=Kz::ZellOrt(Port.Innen),P=Port.Mitte(),Q=R[(D+1)%4];
                const FKzMaschine& M=S.Masch[I];
                // At high machine levels the concrete plinth is slightly taller
                // than the belt surface. Keep the unconnected mouth above it.
                const float Modell=MaschLage(M.T,Kz::ZellOrt(M.Y*Kz::BX+M.X),M.L,M.Dreh).GetScale3D().Z*W;
                const float ChuteZ=.02f+(M.T<Kz::WMontage?FMath::Max(0.f,.26f*Modell+.038f-.44f):0.f);
                if(!Port.bVerbunden)
                    Ba.Add(FTransform(FRotator(0,D*90,0),FVector(P,ChuteZ)*100,FVector(.60f,1,1)));
                // Link natural press and bunker sockets to the outer mouth;
                // old arbitrary side connections still keep their own short transition.
                const int32 Mitte=M.Y*Kz::BX+M.X, Soll=M.T>=Kz::WErz?2:FMath::Clamp(M.Dreh,0,3);
                if(D==Soll&&Port.Innen==KzPorts::Nachbar(Mitte,D,Kz::HalbM(M.T)))
                {
                    if(M.T==Kz::WNiete)
                        Ba.Add(FTransform(FRotator(0,D*90,0),FVector(O+R[D]*.09f,.02)*100,FVector(.62f,1,1)));
                    if(M.T>=Kz::WErz)
                        Ba.Add(FTransform(FRotator(0,D*90,0),FVector(O-R[D]*.52f,.02)*100,FVector(1.82f,1,1)));
                }
                const FLinearColor Farbe=Port.bFrei||Port.bVerbunden?Messing:Sperre;
                // Reinforced brass collar at the end of the short output chute.
                for(float Sg:{-1.f,1.f})
                {
                    const FVector2D Post=O+R[D]*.84f+Q*(Sg*.65f);
                    Block(Post,.52f,D,FVector(.19f,.21f,.31f),Farbe);
                    Block(Post,.69f,D,FVector(.28f,.29f,.035f),Stahl);
                    for(float Seite:{-1.f,1.f})
                        Block(Post+Q*(Seite*.055f)-R[D]*.035f,.723f,D,FVector(.16f,.038f,.025f),Farbe,-Seite*45.f);
                }
                Pfeil(O+R[D]*.76f,D,Farbe);
            }
        }
        // Low cast-metal distributing table: a central deck and four actual
        // 0.46 m mouths. No decorative gate stands in the lateral belt path.
        for(int32 C=0;C<BandK.Num();++C)if(BandK[C]==5)
        {
            const FVector2D O=Kz::ZellOrt(C);
            const uint8 Ein=KzPorts::WeichenEinlaesse(S,C);
            Block(O,.32f,0,FVector(1.08f,1.08f,.20f),Stahl);
            Block(O,.43f,0,FVector(1.08f,1.08f,.02f),Deck);
            for(float X:{-.41f,.41f})for(float Y:{-.41f,.41f})
                Block(O+FVector2D(X,Y),.16f,0,FVector(.16f,.16f,.30f),Stahl);
            for(int32 D=0;D<4;++D)
            {
                const FVector2D P=O+R[D]*.77f,Q=R[(D+1)%4];
                const bool bEin=(Ein&(1u<<D))!=0;
                const FLinearColor Farbe=bEin?Einlauf:Messing;
                Block(P,.38f,D,FVector(.46f,.92f,.10f),Deck);
                for(float Sg:{-1.f,1.f})
                {
                    Block(P+Q*(Sg*.52f),.39f,D,FVector(.46f,.12f,.18f),Stahl);
                    Block(O+R[D]*.87f+Q*(Sg*.52f),.46f,D,FVector(.18f,.12f,.14f),Farbe);
                }
                Pfeil(O+R[D]*.77f,bEin?(D+2)%4:D,Farbe);
            }
        }
        if(BandKupplung)BandKupplung->MarkRenderStateDirty();
        Fuell(KBand, Ba); Fuell(KWeiche, We); Fuell(KKurveL, Ku[0]); Fuell(KKurveR, Ku[1]);
	}
	LinieAn.SetNumZeroed(Nl); static const int32 Art[6] = { 2, 3, 4, 5, 6, 7 }; static const float Gr[6] = { .075f, .075f, .075f, .075f, .088f, .088f }, Ho[6] = { .56f, .60f, .50f, .53f, .57f, .57f };
	for (int32 I = 0; I < Nl; ++I)
	{
		const FKzLinie& L = S.Linien[I]; LinieAn[I] = L.An; const int32 W0 = S.LinienWare(L), Je = LinieMax.IsValidIndex(I) ? LinieMax[I] : 1; const float Q = L.Lauf * BandV / 2 + (float)(I % Je) / Je; const int32 Ganz = FMath::FloorToInt32(Q); const float f = Q - Ganz;
		for (const auto& Z : L.Zellen)
		{
			if (!BandK.IsValidIndex(Z.C)) continue; const bool bWeiche=BandK[Z.C]==5; int32 Raus=bWeiche?Z.Her:BandK[Z.C]-1;
            // Purely graphical: follow a real compatible outgoing branch through
            // the new distributor. The material amounts still belong to Fliess().
            if(bWeiche&&Z.bNutzbar)
            {
                TArray<int32,TInlineAllocator<3>> Ziele;
                for(int32 E=0;E<4;++E)
                {
                    if(E==(Z.Her+2)%4)continue;
                    const int32 N=KzPorts::Nachbar(Z.C,E);
                    if(N<0)continue;
                    const int32 Mn=S.MaschineBei(N);
                    if(Mn>=0&&Mn!=L.Von&&W0>=0&&Kz::Bedarf(S.Masch[Mn].T,W0)>0&&L.Nach.Contains(Mn))
                        Ziele.Add(E);
                    else if(Mn<0&&L.Zellen.ContainsByPredicate([&](const FKzLinie::FZelle& J){return J.C==N&&J.Her==E&&J.bNutzbar;}))
                        Ziele.Add(E);
                }
                if(Ziele.Num())Raus=Ziele[FMath::Max(0,Ganz-Z.Tief)%Ziele.Num()];
            }
            const FVector2D M = Kz::ZellOrt(Z.C); const bool bKu = (BandHer[Z.C] >= 0 && BandHer[Z.C] == Z.Her)||(bWeiche&&Raus!=Z.Her&&Raus!=(Z.Her+2)%4); const float Dl = bKu ? Drall(Z.Her, Raus) : 0; auto Ort = [&](float X) { if (bKu) return Bogen(M, Z.Her, Raus, X); return X < .5f ? M - R[Z.Her] * (1 - 2 * X) : M + R[Raus % 4] * (2 * X - 1); };
			if (BandLi[Z.C] == I) { const float g = FMath::Frac(Q + .5f); Zeig(0, FTransform(FRotator(0, bKu ? Z.Her * 90 + Dl * g : (g < .5f ? Z.Her : Raus) * 90, 0), FVector(Ort(g), .445) * Sz, FVector(.05f, .84f, .012f) * Sz / 100), FLinearColor(.30f, .31f, .33f, 0)); }
			const int32 Nr = Ganz - Z.Tief; if (!Z.bNutzbar || Nr < 0 || Nr % Je || L.Lauf <= 0 || (L.Von<0&&L.An<.02f)) continue; Zeig(Art[W0], FTransform(FRotator(0, (bKu ? Z.Her * 90 + Dl * f : (f < .5f ? Z.Her : Raus) * 90) + 9 * (Nr % 3 - 1), 0), FVector(Ort(f), Ho[W0]) * Sz, FVector(Gr[W0])), FLinearColor(1, 1, 1, W0 == 0 ? .35f : 0));
		}
	}
}
void AKzWelt::Geist(const FKzStand& S) // durchscheinender Vorschlag beim Bauen, gruen oder rot
{
	const FLinearColor F = bGeistOk ? FLinearColor(.15f, 1, .35f, .55f) : FLinearColor(1, .12f, .08f, .55f); auto Feld = [&](int32 C, float G, const FLinearColor& X) { Zeig(0, FTransform(FQuat::Identity, FVector(Kz::ZellOrt(C), .07) * Sz, FVector(G, G, .04f) * Sz / 100), X); };
	// A near-camera preview can otherwise cover every pixel. Leave the footprint
// visible but omit only the intersecting translucent mesh, never the build target.
auto Sicher=[&](UInstancedStaticMeshComponent* C,const FTransform& T){
    if(!Kamera||!C||!C->GetStaticMesh())return true;
    const FBox WeltBox=C->GetStaticMesh()->GetBoundingBox().TransformBy(T*C->GetComponentTransform());
    return !WeltBox.ExpandBy(35).IsInsideOrOn(Kamera->GetComponentLocation());
};
auto Vorschau=[&](UInstancedStaticMeshComponent* C,bool b,const FTransform& T,float Alpha){
    if(!C)return;
    b=b&&Sicher(C,T);
    if(!b){if(C->GetInstanceCount()){C->ClearInstances();C->MarkRenderStateDirty();}return;}
    if(!C->GetInstanceCount())C->AddInstance(T);else C->UpdateInstanceTransform(0,T,false,true,true);
    Setz(C,0,F,Alpha);
};
for(int32 H=0;H<HandStationGeist.Num();++H)if(auto* C=HandStationGeist[H].Get()){
    const bool b=GeistB==20+H&&GeistC>=0;
    const FTransform T=b?FTransform(FRotator(0,(H?180:0)+GeistDreh*90.f,0),FVector(Kz::ZellOrt(GeistC),.02)*100):FTransform::Identity;
    Vorschau(C,b,T,.30f);
}
if(HandStationDachGeist){const bool b=GeistB==21&&GeistC>=0;const FTransform T=b?FTransform(FRotator(0,GeistDreh*90.f,0),FVector(Kz::ZellOrt(GeistC),0)*100,FVector(.58,.90,1)):FTransform::Identity;Vorschau(HandStationDachGeist.Get(),b,T,.30f);}
for(int32 Typ=0;Typ<7;++Typ)if(auto* C=GeK[Typ].Get()){
    const bool b=GeistB==Typ&&GeistC>=0;
    const FTransform T=b?MaschLage(Typ,Kz::ZellOrt(GeistC),0,GeistDreh):FTransform::Identity;
    Vorschau(C,b,T,.45f);
}
    if (GeistB < 0) return; if (GeistC >= 0) { const int32 X = GeistC % Kz::BX, Y = GeistC / Kz::BX; for (int32 I = -5; I <= 5; ++I) for (int32 J = -5; J <= 5; ++J) if (X + I >= 0 && Y + J >= 0 && X + I < Kz::BX && Y + J < Kz::BY && !S.Gesperrt(X + I, Y + J)) Feld((Y + J) * Kz::BX + X + I, .22f, FLinearColor(.95f, .95f, .9f, .1f)); if (GeistB < 7 || GeistB==20 || GeistB==21) { for (int32 I = -1; I < 2; ++I) for (int32 J = -1; J < 2; ++J) if (X + I >= 0 && Y + J >= 0 && X + I < Kz::BX && Y + J < Kz::BY) Feld((Y + J) * Kz::BX + X + I, 1.9f, F); } else if (!GeistWeg.Num()) Feld(GeistC, 1.8f, F); }
	static const FVector2D R[4] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } }; for (int32 Q : GeistWeg) { Feld(Q / 8, 1.7f, F); if (Q % 8 < 5) { const int32 D = Q % 8 - 1; for (int32 I = 0; I < 2; ++I) Zeig(0, FTransform(FRotator(0, D * 90 + (I ? 45 : -45), 0), FVector(Kz::ZellOrt(Q / 8) + R[D] * .25 + R[(D + 1) % 4] * (I ? -.28 : .28), .14) * Sz, FVector(.85f, .16f, .06f) * Sz / 100), FLinearColor(1, 1, 1, .6f)); } }
	if (GeistB == Kz::BaWeg || GeistB == Kz::BaSchieb) if (GeistC >= 0) if (const int32 M = S.MaschineBei(GeistC); M > 0) for (int32 I = -1; I < 2; ++I) for (int32 J = -1; J < 2; ++J) Feld((S.Masch[M].Y + J) * Kz::BX + S.Masch[M].X + I, 1.95f, F); if((GeistB==Kz::BaSchieb||GeistB==Kz::BaWeg)&&GeistC>=0)if(const int32 H=S.HandWerkBei(GeistC);H>=0){const int32 Q=S.WerkZelle[H];for(int32 X=-1;X<=1;++X)for(int32 Y=-1;Y<=1;++Y)Feld(Q+X+Y*Kz::BX,1.9f,F);} if (GeistA >= 0) Feld(GeistA, 2.f, FLinearColor(1, .8f, .1f, .8f));
}
void AKzWelt::Geraete(const FKzStand& S, float Dt)
{
	if (!GK.Num() || !GK[0]) return; const FVector Weg(0, 0, -900);
	auto Fuell = [this](int32 K, const TArray<FTransform>& T) { auto* C = GK[K].Get(); if (C->GetInstanceCount() != T.Num()) { C->ClearInstances(); C->AddInstances(T, false); for (int32 J = 0; J < T.Num(); ++J) Setz(C, J, FLinearColor(1, 1, 1)); C->MarkRenderStateDirty(); } else if (T.Num()) C->BatchUpdateInstancesTransforms(0, T, false, false, true); };
	bool bNeu = false; for (int32 I = 0; I < Kz::GeraetZahl; ++I) if (GerStufe[I] != S.Ger[I]) { GerStufe[I] = S.Ger[I]; bNeu = true; }
	static const FVector SchleuderP(61, 28, .1f), NestP(61, -28, .1f), StromP(61, 39, .1f);
	if (bNeu || !GK[KZulage]->GetInstanceCount()) // was fest steht
	{
		TArray<FTransform> E; auto Eins = [&](int32 K, bool b, FVector O, float D) { E.Reset(); if (b) E.Add(FTransform(FRotator(0, D, 0), O * 100)); Fuell(K, E); };
		Eins(KSchleuder, S.Ger[Kz::GSchleuder] > 0, SchleuderP, 200); Eins(KNest, S.Ger[Kz::GNest] > 0, NestP, 0); Eins(KStrom, S.Ger[Kz::GStrom] > 0, StromP, 0); Eins(KHantel, true, TrainOrt(0) + FVector(0, 0, .02f), 180); Eins(KLauf, true, TrainOrt(1) + FVector(0, 0, .02f), 180); Eins(KZulage, true, FVector(Bett, .02), 0);
	}
	{ // Karren fahren im Rechteck um die Werke
		TArray<FTransform> T, Raeder; const int32 N = S.Ger[Kz::GKarren] > 0 ? FMath::Clamp(S.Ger[Kz::GKarren], 1, 4) : 0; static FBandWeg R; if (!R.P.Num()) { R.P = { { 129, -44.3f, .1f }, { 129, 44.8f, .1f }, { 66, 44.8f, .1f }, { 66, -44.3f, .1f }, { 129, -44.3f, .1f } }; R.Fertig(); }
		for (int32 I = 0; I < N; ++I) { float D = 0; const float Ort = FMath::Fmod(Uhr * 4.6f + R.Lang * I / N, R.Lang); FVector O = R.Bei(Ort, &D); O.Z = FKzParis::Get().Boden(FVector2D(O)); const FVector Vor = R.Bei(FMath::Fmod(Ort + R.Lang - 1.5f, R.Lang)), Nach = R.Bei(FMath::Fmod(Ort + 1.5f, R.Lang)); if (!Vor.Equals(Nach)) D = (Nach - Vor).Rotation().Yaw; const FRotator KarD(0,D,0); T.Add(FTransform(KarD, O * 100)); const double Roll = FMath::Fmod(Uhr * (4.6 / .30) + R.Lang * I / (N * .30), 2.0 * PI); for(float X : {-.85f,.85f}) for(float Y : {-.62f,.62f}) Raeder.Add(FTransform(KarD.Quaternion() * FQuat(FVector(0,1,0),Roll), (O + KarD.RotateVector(FVector(X,Y,.30))) * 100)); if (Ort < R.Lang * .5f) for (int32 J = 0; J < 3; ++J) Zeig(I % 2 ? 4 : 5, FTransform(FRotator(0, D, 0), (O + FRotator(0, D, 0).RotateVector(FVector(-.35f, (J - 1) * (I % 2 ? 0 : .36f), .72f + (I % 2 ? J * .09f : 0)))) * Sz, FVector(.105f)), FLinearColor(1, 1, 1, 0)); }
		Fuell(KKarren, T); if(GK.IsValidIndex(KKarrenRad) && GK[KKarrenRad]) Fuell(KKarrenRad, Raeder);
	}
	{ // Schleuder zielt auf den Bauplatz, die Drohnen fliegen zum Turm
		TArray<FTransform> T; if (S.Ger[Kz::GSchleuder] > 0) { const FVector O = SchleuderP + FVector(0, 0, 1.5f), D = FVector(Bett, 0) - O; const float Takt = 2.6f / (1 + .12f * FMath::Min(10, S.Ger[Kz::GSchleuder])), f = FMath::Frac(Uhr / Takt); T.Add(FTransform(FRotator(52, D.Rotation().Yaw, 0), (O - FRotator(52, D.Rotation().Yaw, 0).Vector() * .5f * FMath::Square(1 - f)) * 100)); if (!S.Steht() && Dt > 0 && FMath::Frac((Uhr - Dt) / Takt) > f && Ueb < 0) { const FVector M = (O + FRotator(52, D.Rotation().Yaw, 0).Vector() * 2.4f) * Sz; Los(5, M, Ziel, 1.5f, 170, .12f, true); Staub(M, FLinearColor(.85f, .87f, .9f), 6, 120, .12f); } } Fuell(KRohr, T);
		T.Reset(); const int32 N = S.Ger[Kz::GNest] > 0 ? FMath::Clamp(1 + S.Ger[Kz::GNest], 2, 8) : 0; for (int32 I = 0; I < N; ++I) { const float f = FMath::Frac(Uhr * .075f + I * .381f), H = f < .45f ? Weich(.06f, .42f, f) : 1 - Weich(.5f, .92f, f); const FVector A = NestP + FVector(I & 1 ? .95f : -.95f, I & 2 ? .95f : -.95f, I & 4 ? 1.75f : 3.55f), Zi = Setzort + FVector(4 * FMath::Cos(I * 2.f), 4 * FMath::Sin(I * 2.f), 5); FVector O = FMath::Lerp(A, Zi, H); O.Z += FMath::Sin(H * PI) * 14 + FMath::Sin(Uhr * 3 + I) * .15f * H; const float Dr = (Zi - A).Rotation().Yaw + (f > .47f ? 180 : 0); T.Add(FTransform(FRotator(0, Dr, 0), O * 100, FVector(.55f))); if (f < .45f) Zeig(3, FTransform(FRotator(0, Dr, 0), (O - FVector(0, 0, .45f)) * Sz, FVector(.07f)), FLinearColor(1, 1, 1, 0)); } Fuell(KDrohne, T);
		T.Reset(); if (S.Ger[Kz::GStrom] > 0) T.Add(FTransform(FRotator(-Uhr * 300, 0, 0), (StromP + FVector(1.2f, .85f, 1.1f)) * 100)); Fuell(KRad, T);
	}
}

// ---------------------------------------------------------------- Grossteile und Kran
static FBox TeilBox(const FKzTeil& Q) { if (Q.bPlatte) return FBox(Q.A - Q.B / 2, Q.A + Q.B / 2); FBox B(ForceInit); B += Q.A; B += Q.B; return B.ExpandBy(Q.Br / 2); }
const TArray<int32>& AKzWelt::ModulGrenzen() // Enden der Module: hoechstens 28 Teile, 27 m gross, nie ueber einen Abschnitt hinaus
{
	static TArray<int32> G; if (G.Num()) return G; const FKzTurm& T = FKzTurm::Get(); FBox B(ForceInit); int32 A = 0;
	for (int32 I = 0; I < T.Teile.Num(); ++I) { const FBox N = B + TeilBox(T.Teile[I]); if (I > A && (I - A >= (A < 48 ? 4 : A < 120 ? 10 : A < 300 ? 18 : 28) || N.GetSize().GetMax() > 27 * Sz || T.Teile[I].Abschnitt != T.Teile[A].Abschnitt)) { G.Add(I); A = I; B = TeilBox(T.Teile[I]); } else B = N; }
	G.Add(T.Teile.Num()); return G;
}
AKzWelt::FModul AKzWelt::ModulVon(int32 Teil)
{
	FModul M; for (int32 E : ModulGrenzen()) { if (Teil < E) { M.B = E; break; } M.A = E; } if (M.B <= M.A) { M.B = M.A; return M; }
	FBox B(ForceInit); for (int32 I = M.A; I < M.B; ++I) B += TeilBox(FKzTurm::Get().Teile[I]); const FVector C = B.GetCenter(), G = B.GetSize(); M.Pv = FVector(C.X, C.Y, B.Min.Z); M.Hoch = G.Z / Sz; M.Gr = FMath::Min(1.0, BettGr * Sz / FMath::Max(G.X, G.Y)); return M;
}
void AKzWelt::ZeigModul(const FModul& M, int32 Bis, float Rest, const FVector& Ort, float Sk, const FLinearColor* Geist)
{
	const FKzTurm& T = FKzTurm::Get(); const FLinearColor F = TurmFarbe(AnzTurm); for (int32 I = M.A; I < FMath::Min(Bis + 1, M.B); ++I)
	{
		const float L = I < Bis ? 1.f : Rest; if (L < .04f) continue; const FKzTeil& Q = T.Teile[I]; FTransform X = T.Lage(I, L); X.SetLocation(Ort * Sz + (X.GetLocation() - M.Pv) * Sk); X.SetScale3D(X.GetScale3D() * Sk); const bool bFrisch = I == Bis; FLinearColor C = (Q.bPlatte ? .9f : 1.f) * FKzTurm::Farbe(I, F); if (bFrisch) C = FMath::Lerp(F, FLinearColor(1, .32f, .05f), .5f); C.A = bFrisch ? .7f : 0; if (Geist) C = *Geist; const int32 Art=Q.bPlatte?0:1, Vor=FreiT[Art].Num(); Zeig(Art,X,C); if(!Geist&&FreiT[Art].Num()>Vor)ModulKontaktAdd(X,Q.bPlatte);
	}
}
void AKzWelt::Kran(const FKzStand& S, float Dt)
{
	KranLastCount[0]=KranLastCount[1]=0;
 if(bKranSpiegel){if(KranFern.Turm==S.Turm)KranSpiegel(S,Dt);return;}
 if (!S.KranAuto() && KranT < 0) { KranHand(S, Dt); return; } KranBild.bManual=false; if (KH.bHaengt) KH.bHaengt = false; const FKzTurm& T = FKzTurm::Get(); const int32 Alle = T.Teile.Num(); const double X = S.Anteil() * Alle; const int32 N = FMath::Clamp((int32)(X + 1e-6), 0, Alle); const TArray<int32>& G = ModulGrenzen();
	int32 Fertig = 0, Offen = 0; for (int32 E : G) if (E <= N && E > KranM.B) { Fertig = E; ++Offen; } // fertige Module, die noch am Boden liegen
	FModul& Last=KranAutoLast; const FVector Bo(Bett, .3f);
	if (KranT < 0 && Offen > 0) { if (Offen > 1) { int32 Vor = 0; for (int32 E : G) if (E < Fertig) Vor = E; KranM.B = FMath::Max(KranM.B, Vor); } Last = ModulVon(KranM.B); KranT = 0; KranD = FMath::Max(2.2f, 9.f / (1 + .18f * S.Ger[Kz::GKran]) / FMath::Min(2, Offen)); }
	// Modul in Arbeit
	const int32 Ab = KranT >= 0 ? Last.B : KranM.B; const FModul Arb = ModulVon(FMath::Min(Ab, Alle)); const bool bArb = Arb.B > Arb.A;
	if (bArb && KranT < 0 || (bArb && KranT > .2f && N >= Arb.A)) { const int32 Bis = FMath::Clamp(N, Arb.A, Arb.B); ZeigModul(Arb, Bis, (float)FMath::Clamp(X - Bis, 0., 1.), Bo, Arb.Gr); const FKzTeil& Q = T.Teile[FMath::Min(Bis, Arb.B - 1)]; Ziel = Bo * Sz + ((Q.bPlatte ? Q.A : (Q.A + Q.B) / 2) - Arb.Pv) * Arb.Gr; }
	else Ziel = (Bo + FVector(0, 0, 1)) * Sz;
	// Kranhoehe waechst mit dem Turm
	const float Oben = KranM.B > 0 ? T.Gipfel[KranM.B - 1] / Sz : 0, Soll = FMath::Max(50.f, Oben + 38); KranH = KranH < 1 ? Soll : FMath::FInterpConstantTo(KranH, Soll, Dt, 9); const bool bWeg = KranM.B >= Alle && KranT < 0;
	FVector2D P = Bett; float Z = 7, Sk = 1; bool bHaengt = false; FVector Mo = Bo;
	if (KranT >= 0)
	{
		const float V = KranT; KranT += Dt / KranD; const FVector Zi = Last.Pv / Sz; const float Hoch = KranH - 5 - Last.Hoch; const FVector2D Zp(Zi); const float Ra = FMath::Max(3., Zp.Size()); float Wi = FMath::RadiansToDegrees(FMath::Atan2(Zp.Y, Zp.X)); if (Zp.Size() < 1) Wi = 0;
		auto Bahn = [&](float U) { const float R = FMath::Lerp((float)Bett.X, (float)Zp.Size() < 3 ? (float)Zp.Size() : Ra, U), A = FMath::DegreesToRadians(Wi * U); return FVector2D(FMath::Cos(A), FMath::Sin(A)) * R; }; const float U = KranT;
		if (U < .64f) { bHaengt = true; P = Bahn(Weich(.24f, .5f, U)); const float Hb = Weich(0, .26f, U), Hs = Weich(.48f, .64f, U); Mo = FVector(P, FMath::Lerp(FMath::Lerp((float)Bo.Z, Hoch, Hb), (float)Zi.Z, Hs)); Sk = FMath::Lerp(Last.Gr, 1.f, Hb); ZeigKranLast(Last,Mo,Sk); Z = Mo.Z + Last.Hoch * Sk + 2.2f; }
		else
		{
			if (V < .64f) { KranM.B = Last.B; Setzort = Zi + FVector(0, 0, Last.Hoch / 2); Staub(Setzort * Sz, FLinearColor(1, .5f, .12f), 16, 300, .5f); Ruettel = FMath::Max(Ruettel, .22f); if (BeimAufprall) BeimAufprall(.6f); }
			P = Bahn(1 - Weich(.70f, .93f, U)); const float Un = Zi.Z + Last.Hoch + 2.2f; Z = FMath::Lerp(FMath::Lerp(Un, KranH - 5, Weich(.64f, .73f, U)), 7.f, Weich(.88f, 1, U));
		}
		if (KranT >= 1) KranT = -1;
	}
	if (Setzort.IsZero() || KranT < 0) Setzort = KranM.B > 0 ? ModulVon(KranM.B - 1).Pv / Sz : FVector(Bett, 0);
	Z = FMath::Min(Z, KranH - 3.4f); KH.G = P.Size() > .5 ? FMath::RadiansToDegrees(FMath::Atan2(P.Y, P.X)) : 0; KH.R = FMath::Max(4., P.Size()); KH.Z = Z; KranBild.Phase=KranT; KranBild.AutoNext=KranT>=0?Last.B:KranM.B; KranZeig(P, Z, bHaengt, Mo, Last, Sk, bWeg);
}
void AKzWelt::KranZeig(const FVector2D& P, float Z, bool bHaengt, const FVector& Mo, const FModul& Last, float Sk, bool bWeg)
{
	if(!bKranSpiegel){
  KranBild.Turm=AnzTurm; KranBild.Placed=KranM.B; KranBild.Module=bHaengt?Last.A:-1; KranBild.bHidden=bWeg;
  KranBild.G=P.Size()>.5?FMath::RadiansToDegrees(FMath::Atan2(P.Y,P.X)):0; KranBild.R=P.Size(); KranBild.Z=Z; KranBild.Height=KranH; KranBild.Scale=Sk; KranBild.Load=Mo; KranBild.Velocity=FVector(KH.vG,KH.vR,KH.vZ); KranBild.Placement=Setzort;
 }
 if (KTeil.Num() < 3 || !KTeil[0]) return; for (auto& C : KTeil) C->SetVisibility(!bWeg); if (LiftK) { LiftK->SetVisibility(!bWeg); LiftF->SetVisibility(!bWeg); LiftK->SetRelativeLocation(FVector(LiftOrt().X, 0, LiftZ) * Sz); if(LiftRitzel) { LiftRitzel->SetVisibility(!bWeg); LiftRitzel->SetRelativeLocationAndRotation(FVector(LiftOrt().X-.69,0,LiftZ+1.96)*Sz, FQuat(FVector(0,1,0), FMath::Fmod(-LiftZ/.12732395, 2.0*PI))); } }
	const float Gi = P.Size() > .5 ? FMath::RadiansToDegrees(FMath::Atan2(P.Y, P.X)) : 0, Rd = FMath::Max(2.4, P.Size()); const FVector Kz3(FVector2D(FMath::Cos(FMath::DegreesToRadians(Gi)), FMath::Sin(FMath::DegreesToRadians(Gi))) * Rd, KranH + 3.5f);
	KTeil[0]->SetRelativeLocationAndRotation(FVector(0, 0, KranH) * Sz, FRotator(0, Gi, 0)); KabineZeig(bWeg, Gi); KTeil[1]->SetRelativeLocationAndRotation(Kz3 * Sz, FRotator(0, Gi, 0)); KTeil[2]->SetRelativeLocationAndRotation(FVector(Kz3.X, Kz3.Y, Z) * Sz, FRotator(0, Gi, 0));
	auto Seil = [this](FVector A, FVector B, float D) { const FVector R = B - A; Zeig(0, FTransform(FRotationMatrix::MakeFromX(R).ToQuat(), (A + B) / 2 * Sz, FVector(R.Size(), D, D) * Sz / 100), FLinearColor(.12f, .12f, .13f, 0)); };
	if (!bWeg) { const FVector H(Kz3.X, Kz3.Y, Z + 1.37f), Q = FRotator(0, Gi, 0).RotateVector(FVector(0, .34f, 0)), K = Kz3 - FVector(0,0,.42f); Seil(K + Q, H + Q, .09f); Seil(K - Q, H - Q, .09f); }
	if (bHaengt && !bWeg && Last.B > Last.A)
	{
		// These are actual solid plate/flange contacts, transformed exactly like ZeigModul.
		struct FAnschlag { FVector P, Lokal; int32 Teil; };
		TArray<FAnschlag> Kandidaten; FBox Streuung(ForceInit);
		const FKzTurm& Turm = FKzTurm::Get();
		auto Kandidat = [&](int32 I, const FTransform& X, const FVector& Lokal) { const FVector A = X.TransformPosition(Lokal); Kandidaten.Add({ A, Lokal, I }); Streuung += A; };
		for (int32 I = Last.A; I < Last.B; ++I)
		{
			const FTransform X = Turm.Lage(I);
			if (Turm.Teile[I].bPlatte)
				for (int32 A : { -1, 1 }) for (int32 B : { -1, 1 }) Kandidat(I, X, FVector(A * 30, B * 30, 50));
			else
			{
				const float Seite = X.GetRotation().GetAxisZ().Z >= 0 ? 1.f : -1.f;
				for (int32 A : { -1, 1 }) Kandidat(I, X, FVector(A * 38, 0, Seite * 50));
			}
		}
		if (Kandidaten.Num())
		{
			const FVector Mitte = Streuung.GetCenter(), G = Streuung.GetSize();
			const double Breite = FMath::Max(G.X, G.Y);
			const bool bVier = FMath::Min(G.X, G.Y) > Breite * .38 && Breite > Sz * 1.4;
			const bool bX = G.X >= G.Y;
			TArray<int32> Auswahl;
			for (int32 K = 0; K < (bVier ? 4 : 2); ++K)
			{
				const FVector2D Richtung(bVier ? (K & 1 ? .38 : -.38) : bX ? (K ? .38 : -.38) : 0, bVier ? (K & 2 ? .38 : -.38) : !bX ? (K ? .38 : -.38) : 0);
				int32 Beste = INDEX_NONE; double Wert = TNumericLimits<double>::Max();
				for (int32 J = 0; J < Kandidaten.Num(); ++J)
				{
					const FVector A = Kandidaten[J].P - Mitte;
					bool bNah = false; for (int32 V : Auswahl) if (V == J || FVector::Dist(Kandidaten[V].P, Kandidaten[J].P) < FMath::Min(Sz * .65, Breite * .12)) { bNah = true; break; }
					if (bNah) continue;
					const double DX = A.X / FMath::Max(G.X, Sz * .25) - Richtung.X, DY = A.Y / FMath::Max(G.Y, Sz * .25) - Richtung.Y;
					const double Hoehe = (Streuung.Max.Z - Kandidaten[J].P.Z) / FMath::Max(G.Z, Sz * .25);
					const double Bewertung = DX * DX + DY * DY + .62 * Hoehe * Hoehe;
					if (Bewertung < Wert) { Wert = Bewertung; Beste = J; }
				}
				if (Beste != INDEX_NONE) Auswahl.Add(Beste);
			}
			const FVector Haken(Kz3.X, Kz3.Y, Z - .34f); // lower rim of SM_G_Haken ring
			for (int32 J : Auswahl)
			{
				const FAnschlag& A = Kandidaten[J]; const FTransform X = Turm.Lage(A.Teil);
				auto Ort = [&](const FVector& L) { return Mo + (X.TransformPosition(L) - Last.Pv) * Sk / Sz; };
				const FVector Kontakt = Ort(A.Lokal);
				Seil(Haken, Kontakt, .065f);
				if (!Turm.Teile[A.Teil].bPlatte)
				{
					// Sling wraps around the actual beam at the contact station.
					const FVector Ecken[] = { {A.Lokal.X,-52,52}, {A.Lokal.X,52,52}, {A.Lokal.X,52,-52}, {A.Lokal.X,-52,-52} };
					for (int32 E = 0; E < 4; ++E) Seil(Ort(Ecken[E]), Ort(Ecken[(E+1)%4]), .075f);
				}
				else
				{
					// Compact lifting eye on solid plate top.
					const float D = FMath::Min(.24f, .16f * Sk + .04f);
					Zeig(0, FTransform(FQuat::Identity, (Kontakt + FVector(0,0,D*.35f)) * Sz, FVector(D,D,D*.7f) * Sz / 100), FLinearColor(.27f,.25f,.19f,0));
				}
			}
		}
	}
	const int32 M = bWeg ? 0 : FMath::CeilToInt32(KranH / 6); if (KMast->GetInstanceCount() != M) { KMast->ClearInstances(); TArray<FTransform> L; for (int32 I = 0; I < M; ++I) L.Add(FTransform(FVector(0, 0, (KranH - 6 * (I + 1)) * 100))); if (M) { KMast->AddInstances(L, false); for (int32 J = 0; J < M; ++J) Setz(KMast, J, FLinearColor(1, 1, 1)); KMast->MarkRenderStateDirty(); } } else if (M) { TArray<FTransform> L; for (int32 I = 0; I < M; ++I) L.Add(FTransform(FVector(0, 0, (KranH - 6 * (I + 1)) * 100))); KMast->BatchUpdateInstancesTransforms(0, L, false, false, true); }
}

// Physical training presentation: one movable barbell on the rack, hands track the loaded shaft,
// and the treadmill belt moves under the stationary first-person camera. No gameplay position writes.
void AKzWelt::TrainingBild(float Dt)
{
	auto Teil = [this](const TCHAR* N, bool bSchatten)
	{
		auto* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Netz(N)); ArtOberflaechen(C); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->SetCastShadow(bSchatten); C->RegisterComponent(); return C;
	};
	if (!TrainingHantel)
	{
		TrainingHantel = Teil(TEXT("SM_G_HantelStange"), true);
		for (const TCHAR* Name : { TEXT("SM_F_MittBenchGripL"), TEXT("SM_F_ArtBenchArm"), TEXT("SM_F_MittBenchGripR"), TEXT("SM_F_ArtBenchArm") }) { auto* C = Teil(Name, false); C->SetLightingChannels(false, true, false); C->SetVisibility(false); TrainingArme.Add(C); }
		TrainingBand = Schar(TEXT("SM_Block"), false); if (TrainingBand) { TrainingBand->SetRelativeScale3D(FVector(1 / W)); TrainingBand->SetBoundsScale(2); TrainingBand->SetVisibility(false); }
	}
	const bool bBank = bLauf && !bMine && TrainingArt == 0, bBand = bLauf && !bMine && TrainingArt == 1;
	const float Pose = FMath::Clamp(TrainingLiftPose, 0.f, 1.f);
	const FVector HantelOrt = TrainOrt(0) + (bBank ? FVector(FMath::Lerp(.56f, .50f, Pose), 0, FMath::Lerp(1.18f, 1.68f, Pose)) : FVector(.72, 0, 1.30));
	TrainingHantel->SetVisibility(!bMine); TrainingHantel->SetWorldLocationAndRotation(HantelOrt * 100, FRotator(0, 180, 0)); TrainingHantel->SetWorldScale3D(FVector(1));
	for (int32 I = 0; I < 2; ++I)
	{
		auto* GriffMesh = TrainingArme[I * 2].Get(); auto* UnterarmMesh = TrainingArme[I * 2 + 1].Get(); GriffMesh->SetVisibility(bBank); UnterarmMesh->SetVisibility(bBank); if (!bBank) continue;
		const float Seite = I == 0 ? -1.f : 1.f;
		const FVector Schulter = TrainOrt(0) + FVector(.77, Seite * .20, .66); const FVector Griff = HantelOrt + FVector(0, Seite * .38, 0);
		// Sculpted continuous fingers surround the shaft with clearance; scale the sleeve only.
		const FVector Arm = Griff - Schulter; const FVector GriffAchse = FVector(Arm.X, 0, Arm.Z).GetSafeNormal(); const FRotator GriffDreh = GriffAchse.Rotation();
		GriffMesh->SetWorldLocationAndRotation(Griff * 100, GriffDreh); GriffMesh->SetWorldScale3D(FVector(1));
		const FVector Handgelenk = Griff + GriffDreh.RotateVector(FVector(-.137, 0, 0)); const FVector Unterarm = Handgelenk - Schulter;
		UnterarmMesh->SetWorldLocationAndRotation(Handgelenk * 100, Unterarm.Rotation()); UnterarmMesh->SetWorldScale3D(FVector(FMath::Max(.16, Unterarm.Size()), 1, 1));
	}
	if (!TrainingBand) return;
	TrainingBand->SetVisibility(bBand); if (!bBand) { TrainingBandPhase = 0; return; }
	TrainingBandPhase = FMath::Fmod(TrainingBandPhase + FMath::Max(0.f, TrainingBeltSpeed) * Dt, 1.9f);
	constexpr int32 Reihen = 21; TArray<FTransform> T; T.Reserve(Reihen);
	for (int32 I = 0; I < Reihen; ++I) { const float X = 1.045f - FMath::Fmod(TrainingBandPhase + I * 1.9f / Reihen, 1.9f); T.Add(FTransform(FQuat::Identity, (TrainOrt(1) + FVector(X, 0, .391)) * 100, FVector(.016f, .63f, .004f))); }
	if (TrainingBand->GetInstanceCount() != T.Num()) { TrainingBand->ClearInstances(); TrainingBand->AddInstances(T, false); for (int32 I = 0; I < T.Num(); ++I) Setz(TrainingBand, I, FLinearColor(.14f, .15f, .15f)); TrainingBand->MarkRenderStateDirty(); } else TrainingBand->BatchUpdateInstancesTransforms(0, T, false, false, true);
}
