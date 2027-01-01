// Die Fabrik: frei gestellte Maschinen auf einem Raster von 2 m, Foerderbaender, Weichen und der Warenfluss dazwischen
#include "KzLogik.h"
#include "KzFabrikPorts.h"
#include "Misc/Crc.h"
#include "Algo/Reverse.h"
using namespace Kz;
static double Lg(double X) { return FMath::LogX(10.0, X); }
static FKzZahl Klein(const FKzZahl& A, const FKzZahl& B) { return A >= B ? B : A; }
static constexpr int32 DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 };
namespace Kz
{
const int32 AderX = 27, AderY[4] = { 4, 10, 38, 32 }; // Erz, Erz, Kohle, Kohle
double Bedarf(int32 T, int32 W) // Ware W je Einheit an Maschine T: 0 Eisen 1 Nieten 2 Platten 3 Traeger 4 Erz 5 Kohle
{
	switch (T) { case WOfen: return W == 4 ? 1 : W == 5 ? .5 : 0; case WNiete: return W == 0 ? .105 : 0; case WPlatte: return W == 0 ? .30 : 0; case WTraeger: return W == 0 ? .595 : 0; case WMontage: return W == 1 ? .5 : W >= 2 && W <= 3 ? 1 : 0; default: return 0; }
}
int32 WareVon(int32 T) { return T < 4 ? T : T == WErz ? 4 : T == WKohle ? 5 : -1; }
bool Gesperrt(int32 X, int32 Y) // Eingang, Feldschmiede, Werkbank und Rampen
{
	if (X >= 24 && FMath::Abs(Y - 21) <= 5) return true; for (int32 A : AderY) if (FMath::Abs(X - AderX) <= 1 && FMath::Abs(Y - A) <= 1) return true; return false;
}
const TCHAR* WarenName[6] = { TEXT("Eisen"), TEXT("Nieten"), TEXT("Platten"), TEXT("Träger"), TEXT("Erz"), TEXT("Kohle") };
const FBauArt BauArt[BauZahl] = { { WNiete, 1 }, { WPlatte, 3 }, { WTraeger, 5 }, { WOfen, 8 }, { BaBand, 9 }, { BaWeiche, 9 }, { WErz, 10 }, { WKohle, 13 }, { BaSchieb, 1 }, { BaWeg, 1 }, { BaDampf, 0 }, { BaHandOfen, 0 }, { BaHandBank, 0 } };
FString BauName(int32 B) { return B==BaHandOfen?TEXT("Feldschmiede"):B==BaHandBank?TEXT("Werkbank"):B == BaBand ? TEXT("Förderband") : B == BaWeiche ? TEXT("Weiche") : B == BaSchieb ? TEXT("Verschieben") : B == BaWeg ? TEXT("Abreißen") : B == BaDampf ? TEXT("Dampfmaschine") : Werk[B].N; }
FString BauText(int32 B) { return IstHandBau(B)?TEXT("Handwerkstation aufstellen. Erster Ersatz kostenlos. Mit R drehen; Personal im Skilltree zuweisen."):B == BaBand ? TEXT("Verbindet Maschinen und Lagerausgänge. Klick auf Anfang, dann Ziel. Den Weg findet das Band selbst.") : B == BaWeiche ? TEXT("Verteilt ein Band auf mehrere Bänder.") : B == BaSchieb ? TEXT("Werkbank, Schmiede oder Maschine anklicken, dann kostenlos neu abstellen. R dreht frei platzierbare Maschinen um 90 Grad. Rechte Maustaste bricht ab.") : B == BaWeg ? TEXT("Alles Bezahlte kommt zurück.") : B == BaDampf ? TEXT("Alle Maschinen bis 6 Meter daneben laufen 50 % schneller. Zwei wirken zusammen.") : Werk[B].T; }
}
FVector FKzStand::AktOrt(int32 I) const { if(I>=0&&I<=3)return HandWerkOrt(HandWerkErstes(I>0)); static const FVector O[]={FVector(73,0,0),FVector(122,-22,0),FVector(122,22,0)}; return O[FMath::Clamp(I-4,0,2)]; }
int32 FKzStand::HandWerkBei(int32 C) const { if(C<0||C>=BX*BY)return -1; for(int32 I=0;I<HandWerkMax;++I) if(HatHandWerk(I)&&FMath::Abs(C%BX-WerkZelle[I]%BX)<=1&&FMath::Abs(C/BX-WerkZelle[I]/BX)<=1)return I; return -1; }
bool FKzStand::Gesperrt(int32 X,int32 Y,int32 Ohne) const { if(Kz::Gesperrt(X,Y))return true; for(int32 H=0;H<HandWerkMax;++H)if(H!=Ohne&&HatHandWerk(H)&&FMath::Abs(X-WerkZelle[H]%BX)<=1&&FMath::Abs(Y-WerkZelle[H]/BX)<=1)return true;return false; }
bool FKzStand::PasstHandWerk(int32 I,int32 C) const { if(I<0||I>=HandWerkMax||C<0||C>=BX*BY)return false; for(int32 X=C%BX-1;X<=C%BX+1;++X)for(int32 Y=C/BX-1;Y<=C/BX+1;++Y){if(X<0||X>=BX||Y<0||Y>=BY||Gesperrt(X,Y,I)||Band[Y*BX+X]||Dampf.Contains(Y*BX+X)||MaschineBei(Y*BX+X)>=0)return false;} return true; }
bool FKzStand::Frei(int32 B) const { if(B==BaSchieb||B==BaWeg||IstHandBau(B))return true; if (B == BaDampf) return NeuDa(1); if (Turm > 0 || Ausstellungen > 0 || Abschnitt > 0) return true; for (const FBauArt& A : BauArt) if (A.B == B) return Teile >= FKzZahl(A.Ab); return true; }
int32 FKzStand::MaschineBei(int32 C) const { const int32 X = C % BX, Y = C / BX; for (int32 I = 0; I < Masch.Num(); ++I) if (FMath::Max(FMath::Abs(Masch[I].X - X), FMath::Abs(Masch[I].Y - Y)) <= HalbM(Masch[I].T)) return I; return -1; }
int32 FKzStand::Zahl(int32 T) const { int32 N = 0; for (const FKzMaschine& M : Masch) N += M.T == T; return N; }
bool FKzStand::PasstM(int32 T, int32 C, int32 Ohne) const
{
	if (C < 0) return false; const int32 X = C % BX, Y = C / BX; if (T == WErz || T == WKohle) { bool b = false; for (int32 A = 0; A < 4; ++A) b |= X == AderX && Y == AderY[A] && (A < 2) == (T == WErz); if (!b) return false; }
	for (int32 I = -1; I < 2; ++I) for (int32 J = -1; J < 2; ++J) { const int32 A = X + I, B = Y + J; if (A < 0 || B < 0 || A >= BX || B >= BY || Band[B * BX + A] || Dampf.Contains(B * BX + A)) return false; if (T < WErz && Gesperrt(A, B)) return false; const int32 M = MaschineBei(B * BX + A); if (M >= 0 && M != Ohne) return false; } return true;
}
FKzZahl FKzStand::PreisNeu(int32 T) const { return FKzZahl::P10(Lg(Werk[T].Preis) + Zahl(T) * Lg(8) + KRabatt); }
bool FKzStand::BaueM(int32 T, int32 C, int32 Dreh)
{
	if (Dreh<0||Dreh>3||T < 0 || T >= WerkZahl || T == WMontage || Masch.Num() > 60 || !Frei(T) || !PasstM(T, C)) return false; const FKzZahl P = PreisNeu(T); if (!(Geld >= P)) return false; Geld = Geld - P; FKzMaschine M; M.T = T; M.X = C % BX; M.Y = C / BX; M.L = 1; M.Wert = P; M.Dreh = T < WMontage ? FMath::Clamp(Dreh,0,3) : 0; Masch.Add(M); Netz(); return true;
}
bool FKzStand::Schieb(int32 A, int32 B, int32 Dreh) { if(A<0||A>=BX*BY||B<0||B>=BX*BY||Dreh < -1||Dreh > 3)return false; const int32 H=HandWerkBei(A); if(H>=0){if(!PasstHandWerk(H,B))return false;const bool bUmzug=WerkZelle[H]!=B;WerkZelle[H]=B;if(Dreh>=0)WerkDreh[H]=Dreh;if(bUmzug)Netz();return true;} const int32 I = MaschineBei(A); if (I < 1 || !PasstM(Masch[I].T, B, I)) return false; const bool bUmzug=Masch[I].X!=B%BX||Masch[I].Y!=B/BX; Masch[I].X = B % BX; Masch[I].Y = B / BX; if(Dreh>=0&&Masch[I].T<WMontage)Masch[I].Dreh=Dreh; if(bUmzug)Netz(); return true; }
bool FKzStand::Reiss(int32 C)
{
	if (C < 0 || C >= BX * BY) return false; const int32 H=HandWerkBei(C);if(H>=0)return ReissHandWerk(H); if (const int32 Dn = Dampf.Find(C); Dn != INDEX_NONE) { /* genau das Bezahlte zurueck, nach der Weltausstellung also nichts */ if (DampfWert.IsValidIndex(Dn)) { Geld = Geld + DampfWert[Dn]; DampfWert.RemoveAt(Dn); } Dampf.RemoveAt(Dn); Netz(); return true; } if (Band[C]) { Geld = Geld + FKzZahl(Band[C] == 5 ? WeichenPreis : BandPreis); Band[C] = 0; for(int32 Art=0;Art<2;++Art)if(C==RohEinlass(Art))RohAus[Art]=false; Netz(); return true; }
	const int32 I = MaschineBei(C); if (I < 1) return false; const FKzMaschine& M = Masch[I]; Geld = Geld + M.Wert; const int32 W = WareVon(M.T); if (W >= 0) Lager[W] = Lager[W] + M.Aus; for (int32 K = 0; K < 6; ++K) Lager[K] = Lager[K] + M.Ein[K]; Masch.RemoveAt(I); Netz(); return true;
}
bool FKzStand::Weg(int32 A, int32 B, TArray<int32>& Z) const // kuerzester Weg von A nach B, Eintrag = Zelle * 8 + Richtung + 1 (5 = Weiche)
{
	Z.Reset(); const int32 Roh=IstRohQuelle(A)?A-RohQuelle0:-1; if(Roh>=0)A=RohEinlass(Roh); if (A < 0 || B < 0 || A >= BX*BY || B >= BX*BY) return false; const int32 Ma = MaschineBei(A), Mb = MaschineBei(B); if(Roh>=0&&(Ma>=0||A==B||(!RohAus[Roh]&&Band[A])||(Mb>=0&&Bedarf(Masch[Mb].T,4+Roh)<=0)))return false; if (Ma >= 0 && (Ma == Mb || WareVon(Masch[Ma].T) < 0)) return false; if(Ma>=0&&Mb>=0&&Bedarf(Masch[Mb].T,WareVon(Masch[Ma].T))<=0)return false;
	auto Leer = [this](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < BX && Y < BY && !Band[Y * BX + X] && !Dampf.Contains(Y * BX + X) && !Gesperrt(X, Y) && MaschineBei(Y * BX + X) < 0; };
	const bool bBandA = Ma < 0 && Band[A]; if (Ma < 0 && !bBandA && !Leer(A % BX, A / BX)) return false; if (Mb < 0 && !Band[B] && !Leer(B % BX, B / BX)) return false; if (A == B) { if (Band[A]) return false; Z.Add(A * 8 + 3); return true; }
	TArray<float> K; K.Init(1e9f, BX * BY * 4); TArray<int32> Vor; Vor.Init(-1, BX * BY * 4); TArray<TPair<float, int32>> H; auto Weniger = [](const TPair<float, int32>& P, const TPair<float, int32>& Q) { return P.Key < Q.Key; };
	auto Rein = [&](int32 X, int32 Y, int32 D, float W, int32 V) { const int32 S = (Y * BX + X) * 4 + D; if (W < K[S]) { K[S] = W; Vor[S] = V; H.HeapPush({ W, S }, Weniger); } }; // Zustand: Zelle und Richtung, aus der man kam
	auto Ziel = [&](int32 X, int32 Y, int32 D) { if (X < 0 || Y < 0 || X >= BX || Y >= BY) return false; const int32 C = Y * BX + X; if (Mb >= 0) return MaschineBei(C) == Mb; return C == B && Band[C] && (Band[C] == 5 || Band[C] - 1 != (D + 2) % 4); };
	const int32 Ausgang = Ma>=0?KzPorts::GewaehlteSeite(Masch[Ma],A):-1;
	if (Ma >= 0) { const FKzMaschine& M = Masch[Ma]; const int32 R = HalbM(M.T) + 1; for (int32 D = 0; D < 4; ++D) for (int32 Q = 1 - R; Q < R; ++Q) { if(Ausgang>=0&&(D!=Ausgang||Q!=0))continue; const int32 X = M.X + DX[D] * R + DY[D] * Q, Y = M.Y + DY[D] * R + DX[D] * Q; if (Leer(X, Y)) Rein(X, Y, D, 1 + .7f * FMath::Abs(Q), -1); } }
	else if (bBandA) { const uint8 Ein=KzPorts::WeichenEinlaesse(*this,A); for (int32 D = 0; D < 4; ++D) if (Band[A] == 5 ? !(Ein&(1u<<D)) : D != (Band[A] - 1 + 2) % 4) if (Leer(A % BX + DX[D], A / BX + DY[D])) Rein(A % BX + DX[D], A / BX + DY[D], D, 1, -1); }
	else if(Roh>=0)Rein(A%BX,A/BX,2,0,-1); else for (int32 D = 0; D < 4; ++D) Rein(A % BX, A / BX, D, 0, -1);
	int32 Ende = -1, Raus = 0; while (H.Num())
	{
		TPair<float, int32> P; H.HeapPop(P, Weniger); const int32 S = P.Value, D = S % 4, C = S / 4, X = C % BX, Y = C / BX; if (P.Key > K[S] + 1e-4f) continue; if (Mb < 0 && !Band[B] && C == B) { Ende = S; Raus = D; break; }
		const bool bGerade = Vor[S]<0&&(Ausgang>=0||(bBandA&&Band[A]==5));
		bool bDa = false; for (int32 E = 0; E < 4 && !bDa; ++E) if ((!bGerade||E==D)&&(E != (D + 2) % 4 || (Ma < 0 && !bBandA && Vor[S] < 0))) if (Ziel(X + DX[E], Y + DY[E], E)) { Ende = S; Raus = E; bDa = true; } if (bDa) break;
		for (int32 E = 0; E < 4; ++E) if ((!bGerade||E==D) && E != (D + 2) % 4 && Leer(X + DX[E], Y + DY[E])) Rein(X + DX[E], Y + DY[E], E, P.Key + 1 + (E == D ? 0 : .7f), S);
	}
	if (Ende < 0) return false; for (int32 S = Ende, D = Raus; S >= 0; D = S % 4, S = Vor[S]) Z.Add(S / 4 * 8 + D + 1); Algo::Reverse(Z);
	if (bBandA && Band[A] != 5) { const int32 C = Z[0] / 8, D = C - A == 1 ? 0 : C - A == BX ? 1 : C - A == -1 ? 2 : 3, O = Band[A] - 1, Nx = A % BX + DX[O], Ny = A / BX + DY[O]; if (D != O) Z.Insert(A * 8 + (Leer(Nx, Ny) || Nx < 0 || Ny < 0 || Nx >= BX || Ny >= BY ? D + 1 : 5), 0); }
	return true;
}
FKzZahl FKzStand::PreisWeg(const TArray<int32>& Z) const { double P = 0; for (int32 Q : Z) { const int32 Alt = Band[Q / 8]; P += (Q % 8 == 5 ? WeichenPreis : BandPreis) - (Alt == 5 ? WeichenPreis : Alt ? BandPreis : 0); } return FKzZahl(P); }
bool FKzStand::BaueBand(int32 A, int32 B) { TArray<int32> Z; if (!Frei(BaBand) || A < 0 || B < 0 || (A >= BX * BY&&!IstRohQuelle(A)) || B >= BX * BY || !Weg(A, B, Z)) return false; const FKzZahl P = PreisWeg(Z); if (!(Geld >= P)) return false; Geld = Geld - P; for (int32 Q : Z) Band[Q / 8] = Q % 8; if(IstRohQuelle(A))RohAus[A-RohQuelle0]=true; Netz(); return true; }
bool FKzStand::BaueWeiche(int32 C) { if (!Frei(BaWeiche) || !PasstWeiche(C)) return false; const FKzZahl P(WeichenPreis - (Band[C] ? BandPreis : 0)); if (!(Geld >= P)) return false; Geld = Geld - P; Band[C] = 5; Netz(); return true; }
bool FKzStand::PasstWeiche(int32 C) const { return C >= 0 && C < BX * BY && Band[C] != 5 && !Dampf.Contains(C) && !Gesperrt(C % BX, C / BX) && MaschineBei(C) < 0; }
bool FKzStand::PasstDampf(int32 C) const { return C >= 0 && C < BX * BY && !Band[C] && !Dampf.Contains(C) && !Gesperrt(C % BX, C / BX) && MaschineBei(C) < 0; }
FKzZahl FKzStand::PreisDampf() const { return FKzZahl::P10(Lg(4e6) + Dampf.Num() * Lg(30) + KRabatt); }
bool FKzStand::BaueDampf(int32 C) { if (!Frei(BaDampf) || Dampf.Num() >= 24 || !PasstDampf(C)) return false; const FKzZahl P = PreisDampf(); if (!(Geld >= P)) return false; Geld = Geld - P; DampfWert.SetNum(Dampf.Num()); Dampf.Add(C); DampfWert.Add(P); Netz(); return true; }

void FKzStand::Netz() // verfolgt jedes Band von der Maschine bis zu den Abnehmern
{
	if (!Knollen.Num()) GartenNeu(GSaat); if (!Masch.Num() || Masch[0].T != WMontage) { FKzMaschine M; M.T = WMontage; M.X = 2; M.Y = 21; M.L = L[WMontage]; Masch.Insert(M, 0); }
	Linien.Reset(); auto In = [](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < BX && Y < BY; };
    struct FStart{int32 Von,X,Y,D;};TArray<FStart> Starts;
	for (int32 I = 1; I < Masch.Num(); ++I)
	{
		const FKzMaschine& M = Masch[I]; const int32 R = HalbM(M.T) + 1; for (int32 D = 0; D < 4; ++D) for (int32 Q = 1 - R; Q < R; ++Q)
		{
			const int32 X = M.X + DX[D] * R + DY[D] * Q, Y = M.Y + DY[D] * R + DX[D] * Q; if (!In(X, Y)) continue; const int32 B = Band[Y * BX + X]; if (B != D + 1 && B != 5) continue;
			if (B == 5) { bool bRaus = true; for (int32 E = 0; E < 4; ++E) { const int32 A = X + DX[E], C = Y + DY[E]; if (In(A, C) && Band[C * BX + A] == (E + 2) % 4 + 1) bRaus = false; } if (!bRaus) continue; } // Weiche, die schon anderswoher beliefert wird
            Starts.Add({I,X,Y,D});
        }
    }
    for(int32 Art=0;Art<2;++Art)if(RohAus[Art]){const int32 C=RohEinlass(Art);if(Band[C]&&Band[C]!=1&&MaschineBei(C)<0)Starts.Add({-1-Art,C%BX,C/BX,2});else RohAus[Art]=false;}
    for(const FStart& Start:Starts){const int32 I=Start.Von,X=Start.X,Y=Start.Y,D=Start.D;
        FKzLinie Li; Li.Von = I; TSet<int32> Da; TArray<TPair<int32, int32>> Off; Off.Add({ Y * BX + X, D }); TArray<int32> Tiefe; Tiefe.Add(0); Da.Add(Y * BX + X);
			for (int32 K = 0; K < Off.Num(); ++K)
			{
				const int32 C = Off[K].Key, Her = Off[K].Value, V = Band[C]; Li.Zellen.Add({ C, Her, Tiefe[K] }); for (int32 E = 0; E < 4; ++E)
				{
					if (V != 5 ? E != V - 1 : E == (Her + 2) % 4) continue; const int32 A = C % BX + DX[E], U = C / BX + DY[E]; if (!In(A, U)) continue; const int32 N = U * BX + A, Mn = MaschineBei(N); if (Mn >= 0) { if (Mn != I) Li.Nach.AddUnique(Mn); continue; }
					const int32 W = Band[N]; if (!W || Da.Contains(N) || (V == 5 && W != 5 && W != E + 1) || (W != 5 && W == (E + 2) % 4 + 1)) continue; Da.Add(N); Off.Add({ N, E }); Tiefe.Add(Tiefe[K] + 1);
				}
			}
						// Reverse reachability through this line: a cargo model may enter only
			// cells that can actually carry the source's material to a consumer.
			// Build from the same directed topology as the search above. Splitters,
			// converging paths and cycles remain possible; every cell is marked once.
			const int32 Ware=LinienWare(Li);
			TMap<int32,int32> ZelleIndex;ZelleIndex.Reserve(Li.Zellen.Num());
			for(int32 J=0;J<Li.Zellen.Num();++J)ZelleIndex.Add(Li.Zellen[J].C,J);
			TArray<TArray<int32,TInlineAllocator<4>>> Eltern;Eltern.SetNum(Li.Zellen.Num());
			TArray<int32> Rueck;Rueck.Reserve(Li.Zellen.Num());
			for(int32 J=0;J<Li.Zellen.Num();++J)
			{
				FKzLinie::FZelle& Z=Li.Zellen[J];const int32 C=Z.C,V=Band[C];
				for(int32 E=0;E<4;++E)
				{
					if(V!=5?E!=V-1:E==(Z.Her+2)%4)continue;
					const int32 NachX=C%BX+DX[E],NachY=C/BX+DY[E];if(!In(NachX,NachY))continue;
					const int32 N=NachY*BX+NachX,Mn=MaschineBei(N);
					if(Mn>=0)
					{
						if(Mn!=I&&Ware>=0&&Bedarf(Masch[Mn].T,Ware)>0&&!Z.bNutzbar){Z.bNutzbar=true;Rueck.Add(J);}
						continue;
					}
					const int32 W=Band[N];if(!W||(V==5&&W!=5&&W!=E+1)||(W!=5&&W==(E+2)%4+1))continue;
					if(const int32* Ziel=ZelleIndex.Find(N))Eltern[*Ziel].Add(J);
				}
			}
			for(int32 J=0;J<Rueck.Num();++J)for(int32 ElternIdx:Eltern[Rueck[J]])
			{
				if(!Li.Zellen[ElternIdx].bNutzbar){Li.Zellen[ElternIdx].bNutzbar=true;Rueck.Add(ElternIdx);}
			}
			Linien.Add(MoveTemp(Li));
	}
	NetzNr = FCrc::MemCrc32(WerkZelle,sizeof(WerkZelle),FCrc::MemCrc32(Band, sizeof(Band))); NetzNr=FCrc::MemCrc32(RohAus,sizeof(RohAus),NetzNr); for (const FKzMaschine& M : Masch) { const int32 Q[3] = { M.T, M.X, M.Y }; NetzNr = FCrc::MemCrc32(Q, sizeof(Q), NetzNr); } if (Dampf.Num()) NetzNr = FCrc::MemCrc32(Dampf.GetData(), Dampf.Num() * 4, NetzNr);
	for (int32 I = 0; I < Masch.Num(); ++I) { FKzMaschine& M = Masch[I]; M.Dampf = 0; if (I) for (int32 C : Dampf) M.Dampf += FMath::Max(FMath::Abs(C % BX - M.X), FMath::Abs(C / BX - M.Y)) <= DampfWeit; M.Dampf = FMath::Min(2, M.Dampf); } Zaehl();
}
void FKzStand::Zaehl() { for (int32& Q : L) Q = 0; for (const FKzMaschine& M : Masch) L[M.T] = FMath::Max(L[M.T], M.L); }
void FKzStand::Uebernimm(const FKzStand& A) { if (NetzNr != A.NetzNr || Masch.Num() != A.Masch.Num() || Linien.Num() != A.Linien.Num()) return; for (int32 I = 0; I < Linien.Num(); ++I) { Linien[I].Lauf = A.Linien[I].Lauf; Linien[I].An = A.Linien[I].An; } for (int32 I = 0; I < Masch.Num(); ++I) Masch[I].Ist = A.Masch[I].Ist; }
FKzZahl FKzStand::Puffer(const FKzMaschine& M) const { return M.T == WMontage ? Platz() : FKzZahl(1) + RateM(M) * 8 + Griff(M.T) * 2; }
FKzZahl FKzStand::BandKraft() const { return FKzZahl::P10(Lg(.25) + Ger[GBand] * Lg(8)); }
int32 FKzStand::LinienWare(const FKzLinie& Li) const {return Li.Von<0?3-Li.Von:Masch.IsValidIndex(Li.Von)?WareVon(Masch[Li.Von].T):-1;}
void FKzStand::Fliess(double Dt)
{
	if (Dt <= 0) return; if (!Masch.Num()) Netz(); const FKzZahl Kraft = BandKraft() * Dt; const double Al = 1 - FMath::Exp(-Dt / 3);
	for (FKzLinie& Li : Linien)
	{
		const int32 W=LinienWare(Li); if(W<0||W>=6)continue; FKzZahl& Quelle=Li.Von<0?Lager[W]:Masch[Li.Von].Aus; const FKzZahl QuellRate=Li.Von<0?BandKraft():RateM(Masch[Li.Von]); const int32 N=Li.Nach.Num(); TArray<FKzZahl,TInlineAllocator<8>> Frei_; Frei_.SetNum(N); FKzZahl Su; Li.bFalsch = N > 0;
		for (int32 I = 0; I < N; ++I) { FKzMaschine& M = Masch[Li.Nach[I]]; const double Bd = Bedarf(M.T, W); if (Bd <= 0) continue; Li.bFalsch = false; Frei_[I] = Puffer(M) * Bd - M.Ein[W]; Su = Su + Frei_[I]; }
		FKzZahl X = Klein(Quelle, Klein(Kraft, Su)); Li.bVoll = Quelle >= Kraft && Su >= Kraft && X.M > 0; const bool bZieht = X.M > 0 && X.Log() > QuellRate.Log() + Lg(Dt) - 3; Li.An = FMath::FInterpTo(Li.An, bZieht ? 1.f : 0.f, (float)Dt, 2.5f); Li.Lauf += Li.An * (float)Dt; if (X.M <= 0) continue; Quelle = Quelle - X;
		for (int32 I = 0; I < N; ++I) if (Frei_[I].M > 0) { FKzMaschine& M = Masch[Li.Nach[I]]; M.Ein[W] = M.Ein[W] + X * FMath::Pow(10.0, Frei_[I].Log() - Su.Log()); }
	}
	for (int32 I = 0; I < WerkZahl; ++I) if (I != WMontage || L[I] > 0) Stau[I] = 0;
	for (int32 I = 0; I < Masch.Num(); ++I)
	{
		FKzMaschine& M = Masch[I]; M.Stau = 0; M.Fehlt = -1; if (M.L <= 0) continue; const FKzZahl Voll = RateM(M) * Dt; FKzZahl X = Voll; const int32 W = WareVon(M.T);
		if (W >= 0) { const FKzZahl R = Puffer(M) - M.Aus; if (!(R >= X)) { X = R; M.Stau = 2; for (const FKzLinie& Li : Linien) if (Li.Von == I && Li.bVoll) M.Stau = 3; } }
		for (int32 K = 0; K < 6; ++K) if (const double Bd = Bedarf(M.T, K); Bd > 0) { const FKzZahl E = M.Ein[K] * (1 / Bd); if (!(E >= X)) { X = E; M.Stau = 1; M.Fehlt = K; } }
		if (X.M > 0) { if (M.T == WMontage) X = Montiere(X); else { for (int32 K = 0; K < 6; ++K) if (const double Bd = Bedarf(M.T, K); Bd > 0) M.Ein[K] = M.Ein[K] - X * Bd; M.Aus = M.Aus + X; } if (X.M > 0 && X.Log() > Voll.Log() - .7) { M.Stau = 0; M.Fehlt = -1; } }
		M.Ist = M.Ist * (1 - Al) + X * (Al / Dt); if (M.Stau) Stau[M.T] = M.Stau;
	}
}
bool FKzStand::Fuell(int32 I) // von Hand: Fertiges in den Vorrat, Zutaten aus dem Vorrat hinein
{
	if (!Masch.IsValidIndex(I)) return false; FKzMaschine& M = Masch[I]; bool b = false; const int32 W = WareVon(M.T); if (W >= 0 && M.Aus.M > 0) { const FKzZahl R = Platz() * (W == 0 || W > 3 ? 2 : 1) - Lager[W], X = Klein(R, M.Aus); if (X.M > 0) { M.Aus = M.Aus - X; Lager[W] = Lager[W] + X; b = X >= FKzZahl(.01); } }
	for (int32 K = 0; K < 6; ++K) if (const double Bd = Bedarf(M.T, K); Bd > 0) { const FKzZahl X = Klein(Lager[K], Puffer(M) * Bd - M.Ein[K]); if (X.M > 0) { Lager[K] = Lager[K] - X; M.Ein[K] = M.Ein[K] + X; b |= X >= FKzZahl(.01); } } return b;
}
FKzZahl FKzStand::Fluss() const { return Masch.Num() ? Masch[0].Ist : FKzZahl(); }

// ---------------------------------------------------------------- Bauplan: eine fertige Musterfabrik, Stueck fuer Stueck oder auf einmal
struct FPlanBand { int32 P[8]; int32 N, D; };
static const FPlanBand PlanB[] = { { { 25, 4, 21, 4, 21, 20 }, 3, 1 }, { { 25, 38, 21, 38, 21, 22 }, 3, 3 }, { { 21, 21 }, 1, 2 }, { { 17, 21, 16, 21 }, 2, 2 }, { { 15, 21 }, 1, 4 }, { { 14, 21 }, 1, 2 }, { { 15, 20, 15, 13, 14, 13 }, 3, 2 }, { { 15, 22, 15, 29, 14, 29 }, 3, 2 }, { { 10, 21, 5, 21 }, 2, 2 }, { { 10, 13, 8, 13, 8, 20, 5, 20 }, 4, 2 }, { { 10, 29, 8, 29, 8, 22, 5, 22 }, 4, 2 } };
struct FPlan { int32 T, X, Y, Von, Bis; }; // Maschine oder Baender Von..Bis
static const FPlan Plan[] = { { WNiete, 12, 13 }, { WPlatte, 12, 21 }, { WTraeger, 12, 29 }, { WOfen, 19, 21 }, { BaBand, 0, 0, 3, 7 }, { BaBand, 0, 0, 8, 10 }, { WMontage, 2, 21 }, { WErz, 27, 4 }, { WKohle, 27, 38 }, { BaBand, 0, 0, 0, 2 } };
static void Zellen(const FPlanBand& Q, TArray<int32>& Z)
{
	for (int32 I = 0; I < Q.N; ++I) { int32 X = Q.P[I * 2], Y = Q.P[I * 2 + 1]; if (I == Q.N - 1) { Z.Add((Y * BX + X) * 8 + Q.D + 1); break; } const int32 U = Q.P[I * 2 + 2], V = Q.P[I * 2 + 3], D = U > X ? 0 : V > Y ? 1 : U < X ? 2 : 3; while (X != U || Y != V) { Z.Add((Y * BX + X) * 8 + D + 1); X += DX[D]; Y += DY[D]; } }
}
int32 FKzStand::PlanNaechstes(FKzZahl& P) const // -1 = alles steht, -2 = Platz ist belegt; wird oft gefragt, darum gemerkt
{
	const uint32 K = HashCombine(HashCombine(NetzNr, GetTypeHash(KRabatt)), L[WMontage] > 0 ? 1u : 2u); if (K != PlanK) { PlanK = K; PlanI = PlanSuche(PlanP); } P = PlanP; return PlanI;
}
int32 FKzStand::PlanSuche(FKzZahl& P) const
{
	for (int32 I = 0; I < UE_ARRAY_COUNT(Plan); ++I)
	{
		const FPlan& Q = Plan[I]; if (Q.T == BaBand) { double Su = 0; bool bZu = false; for (int32 B = Q.Von; B <= Q.Bis; ++B) { TArray<int32> Z; Zellen(PlanB[B], Z); for (int32 C : Z) if (const int32 A = Band[C / 8]; A != C % 8) { bZu |= A != 0 || MaschineBei(C / 8) >= 0 || Dampf.Contains(C / 8) || Gesperrt((C/8)%BX,(C/8)/BX); Su += C % 8 == 5 ? WeichenPreis : BandPreis; } } if (Su <= 0) continue; if (bZu) return -2; P = FKzZahl(Su); return I; }
		if (Q.T == WMontage) { if (L[WMontage] > 0) continue; P = Preis(WMontage, 1); return I; } const int32 M = MaschineBei(Q.Y * BX + Q.X); if (M >= 0 && Masch[M].T == Q.T && Masch[M].X == Q.X && Masch[M].Y == Q.Y) continue; if (!PasstM(Q.T, Q.Y * BX + Q.X)) return -2; P = PreisNeu(Q.T); return I;
	}
	return -1;
}
FString FKzStand::PlanName(int32 I) const { static const TCHAR* N[3] = { TEXT("Bänder vom Hochofen"), TEXT("Bänder zum Montageplatz"), TEXT("Bänder von den Rampen") }; if (I < 0) return FString(); return Plan[I].T == BaBand ? N[I == 4 ? 0 : I == 5 ? 1 : 2] : FString(Werk[Plan[I].T].N); }
bool FKzStand::PlanFrei(int32 I) const { return I >= 0 && Frei(Plan[I].T); }
bool FKzStand::NachPlan()
{
	FKzZahl P; const int32 I = PlanNaechstes(P); if (I < 0 || !PlanFrei(I) || !(Geld >= P)) return false; const FPlan& Q = Plan[I]; if (Q.T == WMontage) return Kaufe(WMontage, 1); if (Q.T != BaBand) return BaueM(Q.T, Q.Y * BX + Q.X);
	Geld = Geld - P; for (int32 B = Q.Von; B <= Q.Bis; ++B) { TArray<int32> Z; Zellen(PlanB[B], Z); for (int32 C : Z) Band[C / 8] = C % 8; } Netz(); return true;
}
void FKzStand::MusterAus(const int32* Stufen) // ganze Musterfabrik geschenkt, fuer alte Spielstaende und Pruefungen
{
	const int32 St[WerkZahl] = { Stufen[0], Stufen[1], Stufen[2], Stufen[3], Stufen[4], FMath::Max(Stufen[5], Stufen[0]), FMath::Max(Stufen[6], Stufen[0]) }; Masch.Reset(); FMemory::Memzero(Band); L[WMontage] = St[4];
	Netz(); for (const FPlan& Q : Plan) if (Q.T == BaBand) for (int32 B = Q.Von; B <= Q.Bis; ++B) { TArray<int32> Z; Zellen(PlanB[B], Z); for (int32 C : Z) Band[C / 8] = C % 8; } else if (Q.T != WMontage && St[Q.T] > 0) { FKzMaschine M; M.T = Q.T; M.X = Q.X; M.Y = Q.Y; M.L = St[Q.T]; M.Wert = FKzZahl(Werk[Q.T].Preis); Masch.Add(M); } Netz();
	for (FKzMaschine& M : Masch) { const FKzZahl P = Puffer(M) * .6; M.Aus = P; for (int32 K = 0; K < 6; ++K) if (const double Bd = Bedarf(M.T, K); Bd > 0) M.Ein[K] = P * Bd; }
}
