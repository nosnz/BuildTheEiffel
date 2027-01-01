#include "KzLogik.h"
#include "Misc/Base64.h"
#include "Misc/Crc.h"

// Vertical spans are half-open depth-cell ranges [X,Y), combined with the old
// top-connected shaft on demand. Uniform 50 cm voxel units, no allocated solid blocks.
namespace
{
constexpr int32 W=FKzStand::MineWidthCells, Depth=FKzStand::MineDepthCells;
constexpr float H=.5f;
void Merge(TArray<FIntPoint>& R, int32 A,int32 B)
{
	if(A>=B)return;
	int32 I=0;while(I<R.Num()&&R[I].Y<A)++I;
	int32 J=I;while(J<R.Num()&&R[J].X<=B){A=FMath::Min(A,R[J].X);B=FMath::Max(B,R[J].Y);++J;}
	if(J>I)R.RemoveAt(I,J-I,EAllowShrinking::No);
	R.Insert(FIntPoint(A,B),I);
}
int32 DCell(float Z){return FMath::FloorToInt(-Z/H);}
// Enumerate every voxel column touched by the circular body footprint, including
// corners that the old nine-point sampling could miss. Exact tangency is not overlap.
template<class F> bool BodyColumns(float X,float Y,float Radius,F&& Visit)
{
	const int32 X0=FMath::FloorToInt((X-Radius-Kz::GX0)/H),X1=FMath::FloorToInt((X+Radius-Kz::GX0)/H);
	const int32 Y0=FMath::FloorToInt((Y-Radius-Kz::GY0)/H),Y1=FMath::FloorToInt((Y+Radius-Kz::GY0)/H);
	for(int32 J=Y0;J<=Y1;++J)for(int32 I=X0;I<=X1;++I){
		const float CX=Kz::GX0+I*H,CY=Kz::GY0+J*H;
		const float DX=X-FMath::Clamp(X,CX,CX+H),DY=Y-FMath::Clamp(Y,CY,CY+H);
		if(DX*DX+DY*DY>=Radius*Radius)continue;
		const int32 C=I>=0&&I<W&&J>=0&&J<W?J*W+I:-1;
		if(!Visit(C,CX+H*.5f,CY+H*.5f))return false;
	}return true;
}
}
int32 FKzStand::MineColumn(float X,float Y) const
{
	if(!FMath::IsFinite(X)||!FMath::IsFinite(Y))return -1;
	const int32 I=FMath::FloorToInt((X-Kz::GX0)/H),J=FMath::FloorToInt((Y-Kz::GY0)/H);
	return I>=0&&I<W&&J>=0&&J<W?J*W+I:-1;
}

void FKzStand::MineAirSpans(int32 C,TArray<FIntPoint>& Air) const
{
	Air.Reset();if(C<0||C>=W*W)return;
	if(const auto* Data=MineAir.Find(C))Air=*Data;
	const int32 I=C%W,J=C/W;
	// Four neighbouring vertices define the original surface. Conversion is
	// conservative: preserve intact terrain unless the column was actually excavated.
	const int32 Base=FMath::Clamp(FMath::RoundToInt((Tief[J*Kz::GN+I]+Tief[J*Kz::GN+I+1]+Tief[(J+1)*Kz::GN+I]+Tief[(J+1)*Kz::GN+I+1])/40.f),0,Depth);
	if(Base>0)Merge(Air,0,Base);
}
bool FKzStand::MineSolid(float X,float Y,float Z) const
{
	if(Z>=0)return false; if(Z< -500.f)return true;
	const int32 C=MineColumn(X,Y);if(C<0)return true;
	if(!MineVoxelMode())return Z<GartenZ(X,Y);
	const int32 D=FMath::Clamp(DCell(Z),0,Depth-1);
	TArray<FIntPoint> R; MineAirSpans(C,R);
	for(const FIntPoint& Q:R){if(Q.X>D)break;if(D<Q.Y)return false;}return true;
}
float FKzStand::MineSurface(float X,float Y) const
{
	const int32 C=MineColumn(X,Y);if(C<0)return 0.f;
	TArray<FIntPoint> R;MineAirSpans(C,R);
	return R.Num()&&R[0].X==0?-H*R[0].Y:0.f;
}
float FKzStand::MineFloor(float X,float Y,float RefZ) const
{
	if(!MineVoxelMode())return GartenZ(X,Y);
	const int32 C=MineColumn(X,Y);if(C<0)return 0.f;
	TArray<FIntPoint> R;MineAirSpans(C,R);
	if(RefZ>=0)return R.Num()&&R[0].X==0?-H*R[0].Y:0.f;
	const int32 D=FMath::Clamp(DCell(RefZ),0,Depth-1);
	for(const FIntPoint& Q:R)
	{
		if(D<Q.X)break;
		if(D<Q.Y)return -H*Q.Y;
	}
	// In rock: nearest walkable floor on top of the solid span. This is used
	// only for step-up/recovery; MineFits rejects positions within rock.
	float Floor=0.f;
	for(const FIntPoint& Q:R)if(Q.Y<=D)Floor=-H*Q.Y;else break;
	return Floor;
}
float FKzStand::MineCeiling(float X,float Y,float RefZ) const
{
	if(!MineVoxelMode()||RefZ>=0)return 10000.f;
	const int32 C=MineColumn(X,Y);if(C<0)return 10000.f;
	const int32 D=FMath::Clamp(DCell(RefZ),0,Depth-1);
	TArray<FIntPoint> R;MineAirSpans(C,R);
	for(const FIntPoint& Q:R)if(D>=Q.X&&D<Q.Y)return Q.X>0?-H*Q.X:10000.f;
	return RefZ;
}
bool FKzStand::MineFits(float X,float Y,float Feet,float Height,float Radius) const
{
	if(!MineVoxelMode())return true;
	if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||!FMath::IsFinite(Feet)||Feet< -500.001f)return false;
	// Whole body must fit into one contiguous air interval in EACH touched column.
	// Exact floor contact is allowed; the small contact tolerance is not a step or a teleport.
	const float Low=Feet+.005f,High=Feet+Height-.005f;
	if(Low>=0)return true;
	return BodyColumns(X,Y,Radius,[&](int32 C,float,float){
		if(C<0)return false;TArray<FIntPoint> Air;MineAirSpans(C,Air);
		for(const FIntPoint& Q:Air){const float Floor=-H*Q.Y,Ceil=Q.X?-H*Q.X:10000.f;
			if(Low>=Floor&&High<=Ceil)return true;}
		return false;
	});
}
float FKzStand::MineBodyFloor(float X,float Y,float Feet,float Radius) const
{
	if(!MineVoxelMode())return GartenZ(X,Y);
	float Floor=-500.f;
	BodyColumns(X,Y,Radius,[&](int32 C,float CX,float CY){
		Floor=FMath::Max(Floor,C<0?0.f:MineFloor(CX,CY,Feet+.01f));return true;
	});return Floor;
}
float FKzStand::MineSweepHeight(float X,float Y,float From,float To,float Height,float Radius) const
{
	if(!MineVoxelMode()||FMath::IsNearlyEqual(From,To))return To;
	const int32 Steps=FMath::Max(1,FMath::CeilToInt(FMath::Abs(To-From)/.10f));float A=From;
	for(int32 I=1;I<=Steps;++I){const float B=FMath::Lerp(From,To,float(I)/Steps);
		if(MineFits(X,Y,B,Height,Radius)){A=B;continue;}
		float Safe=A,Blocked=B;for(int32 J=0;J<10;++J){const float M=(Safe+Blocked)*.5f;if(MineFits(X,Y,M,Height,Radius))Safe=M;else Blocked=M;}return Safe;
	}return To;
}
bool FKzStand::MineRecoverBody(FVector& P,float Height,float Radius) const
{
	if(MineFits(P.X,P.Y,P.Z,Height,Radius))return false;
	// Characters previously placed inside a voxel can otherwise never move again.
	// Prefer the nearest valid pose within the SAME local cavity, not the surface.
	const FVector Start=P;float Best=MAX_flt;
	for(int32 Z=-8;Z<=8;++Z)for(int32 Y=-4;Y<=4;++Y)for(int32 X=-4;X<=4;++X){
		const FVector Q=Start+FVector(X*.125,Y*.125,Z*.125);const float D=FVector::DistSquared(Q,Start);
		if(D>=Best||!MineFits(Q.X,Q.Y,Q.Z,Height,Radius))continue;Best=D;P=Q;
	}
	if(Best==MAX_flt){
		// Only for genuinely invalid poses (e.g. old save/refilled soil), use safe support.
		P=Start;P.Z=MineBodyFloor(P.X,P.Y,0.f,Radius);
		if(!MineFits(P.X,P.Y,P.Z,Height,Radius))P.Z=0;
	}
	return true;
}
bool FKzStand::MineSky(float X,float Y,float Z) const
{
	if(!MineVoxelMode())return true;
	return Z>=MineSurface(X,Y)-.075f;
}
bool FKzStand::MineBodySky(float X,float Y,float Feet,float Radius) const
{
	if(!MineVoxelMode()||Feet>=0)return true;
	return BodyColumns(X,Y,Radius,[&](int32 C,float CX,float CY){return C>=0&&MineSky(CX,CY,Feet);});
}
bool FKzStand::MineHoistLanding(const FVector& Local,FVector& Landing,FVector& Base) const
{
	// The portable winch is placed on an actual solid rim; never release the
	// player over an open column or carry them diagonally to the garden gate.
	auto Rim=[&](const FVector2D& Q,float Radius){
		if(Q.X<-14.f+Radius||Q.X>8.3f-Radius||FMath::Abs(Q.Y)>10.75f-Radius)return false;
		if(!MineSolid(Q.X,Q.Y,-.08f))return false;
		for(int32 I=0;I<16;++I){const float T=I*PI/8;const FVector2D P=Q+FVector2D(FMath::Cos(T),FMath::Sin(T))*Radius;
			if(!MineSolid(P.X,P.Y,-.08f))return false;}
		return true;
	};
	const FVector2D A(Local);float Best=MAX_flt;
	for(float D=.6f;D<=26.f;D+=.35f){
		if(D>Best+.5f)break;
		for(int32 I=0;I<32;++I){const float T=I*2*PI/32;const FVector2D Dir(FMath::Cos(T),FMath::Sin(T)),Q=A+Dir*D,B=Q+Dir*1.10;
			if(!Rim(Q,.38f)||!Rim(B,.92f))continue;
			const float Z=MineVoxelMode()?MineBodyFloor(Q.X,Q.Y,0):GartenZ(Q.X,Q.Y);
			if(Z<-.09f||!MineFits(Q.X,Q.Y,Z))continue;
			if(D<Best){Best=D;Landing=FVector(Q,Z);Base=FVector(B,0);}
		}
	}return Best<MAX_flt;
}
bool FKzStand::MineRay(const FVector& Origin,const FVector& Direction,float Reach,FVector& Hit,float& Distance) const
{
 if(Origin.ContainsNaN()||Direction.ContainsNaN()||Reach<=0)return false;const FVector Dir=Direction.GetSafeNormal();if(Dir.IsNearlyZero())return false;
 // Legacy surface: small continuous steps; voxel mode traverses actual grid planes,
 // so even a thin/grazed voxel cannot disappear between ray samples.
 if(!MineVoxelMode()){for(float T=.025f;T<=Reach;T+=.025f){const FVector Q=Origin+Dir*T;if(MineSolid(Q.X,Q.Y,Q.Z)){Hit=Q;Distance=T;return true;}}return false;}
 const FVector G((Origin.X-Kz::GX0)/H,(Origin.Y-Kz::GY0)/H,-Origin.Z/H),V(Dir.X/H,Dir.Y/H,-Dir.Z/H);
 double T=.015;for(int32 Step=0;Step<64&&T<Reach;++Step){const FVector Q=G+V*(T+1e-6);const FIntVector Cell(FMath::FloorToInt(Q.X),FMath::FloorToInt(Q.Y),FMath::FloorToInt(Q.Z));double End=Reach;
  for(int32 Axis=0;Axis<3;++Axis)if(FMath::Abs(V[Axis])>1.e-9){const double B=(Cell[Axis]+(V[Axis]>0?1:0)-G[Axis])/V[Axis];if(B>T+1.e-7)End=FMath::Min(End,B);}
  const FVector Centre(Kz::GX0+(Cell.X+.5)*H,Kz::GY0+(Cell.Y+.5)*H,-(Cell.Z+.5)*H);
  if(MineSolid(Centre.X,Centre.Y,Centre.Z)){Hit=Centre;Distance=(float)T;return true;}
  if(End>=Reach)break;T=End+1.e-6;
 }return false;
}
bool FKzStand::MineDigProtected(const FVector& Hit) const
{
 const int32 C=MineColumn(Hit.X,Hit.Y);return C<0||Hit.Z< -500.f||C%W<2||C%W>=W-2||C/W<2||C/W>=W-2;
}
bool FKzStand::MineCanWalk(const FVector& P,float Reach) const
{
 if(!MineFits(P.X,P.Y,P.Z))return false;
 for(int32 I=0;I<16;++I){const float T=I*PI/8;const FVector2D D(FMath::Cos(T),FMath::Sin(T));bool bClear=true;float Feet=P.Z;FVector2D Prev(P);const int32 Steps=FMath::Max(1,FMath::CeilToInt(Reach/.12f));
  for(int32 N=1;N<=Steps;++N){const FVector2D Q=FVector2D(P)+D*(Reach*N/Steps);const float Floor=MineBodyFloor(Q.X,Q.Y,Feet);if(MineFits(Q.X,Q.Y,Feet)&&Floor<=Feet+.015f){Prev=Q;continue;}const float StepUp=FMath::Max(Feet,MineBodyFloor(Q.X,Q.Y,Feet+.51f));if(StepUp<=Feet+.01f||StepUp>Feet+.52f||!MineFits(Q.X,Q.Y,StepUp)||MineSweepHeight(Prev.X,Prev.Y,Feet,StepUp)<StepUp-.005f){bClear=false;break;}Feet=StepUp;Prev=Q;}
  if(bClear)return true;
 }return false;
}
bool FKzStand::MineRescue(FVector& Local,bool& bEntrance) const
{
 bEntrance=false;if(!MineVoxelMode()||Local.ContainsNaN()||Local.X>8.3f||Local.Z>=.5f)return false;
 const FVector Start=Local;
 auto OffenerAusgang=[&](const FVector& Q){if(Q.Z>=-.09f)return true;FVector Land,Base;return MineBodySky(Q.X,Q.Y,Q.Z)&&MineHoistLanding(Q,Land,Base);};
 // A roofed tunnel has no usable exit by winch even if sideways walking is possible.
 // Do not shortcut a functional open shaft: use the normal F interaction there.
 if(MineFits(Start.X,Start.Y,Start.Z)&&OffenerAusgang(Start)&&(Start.Z<-.09f||MineCanWalk(Start)))return false;
 // Invalid or roofed poses may recover to a nearby actual exit, never another roofed pocket.
 double Best=TNumericLimits<double>::Max();for(int32 Z=-8;Z<=8;++Z)for(int32 Y=-8;Y<=8;++Y)for(int32 X=-8;X<=8;++X){FVector Q=Start+FVector(X*.25,Y*.25,Z*.25);if(Q.X< -13.6||Q.X>8.3||FMath::Abs(Q.Y)>10.6)continue;const float Floor=MineBodyFloor(Q.X,Q.Y,Q.Z);if(FMath::Abs(Floor-Q.Z)>.26f)continue;Q.Z=Floor;const double Dist=FVector::DistSquared(Start,Q);if(Dist>=Best||Dist<.04||!MineFits(Q.X,Q.Y,Q.Z)||!MineCanWalk(Q,.75f)||!OffenerAusgang(Q))continue;Best=Dist;Local=Q;}
 if(Best<TNumericLimits<double>::Max())return true;Local=FVector(9.75,-5.6,0);bEntrance=true;return true;
}
bool FKzStand::MineCarve(float X,float Y,float Z)
{
	if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||!FMath::IsFinite(Z)||Z< -500.f||Z>.1f)return false;
	const int32 C=MineColumn(X,Y);if(C<0)return false;
	if(C%W<2||C%W>=W-2||C/W<2||C/W>=W-2)return false;
	// Real 3D spherical brush around the hit point. No removal of blocks above the brush.
	const float Radius=.92f*(float)MineDigRadius()*(1+.085f*Ger[Kz::GSchaufel]);
	const int32 CX=C%W,CY=C/W,CD=FMath::Clamp(DCell(Z),0,Depth-1);
	const int32 R=FMath::CeilToInt(Radius/H)+1;
	bool Changed=false;int32 Count=0;for(const auto& Pair:MineAir)Count+=Pair.Value.Num();
	struct FEdit{int32 Col,Delta;TArray<FIntPoint> Next;};TArray<FEdit> Edits;
	for(int32 J=FMath::Max(2,CY-R);J<=FMath::Min(W-3,CY+R);++J)
	for(int32 I=FMath::Max(2,CX-R);I<=FMath::Min(W-3,CX+R);++I)
	{
		const float DX=Kz::GX0+(I+.5f)*H-X,DY=Kz::GY0+(J+.5f)*H-Y;
		const float Rem=Radius*Radius-DX*DX-DY*DY;if(Rem<=0)continue;
		const float ZR=FMath::Sqrt(Rem);int32 A=Depth,B=0;
		const int32 Col=J*W+I;
		TArray<FIntPoint> Existing;MineAirSpans(Col,Existing);
		for(int32 D=FMath::Max(0,CD-R);D<=FMath::Min(Depth-1,CD+R);++D)
		{
			if(FMath::Abs(-(D+.5f)*H-Z)>ZR)continue;
			bool bAlready=false;for(const FIntPoint& Q:Existing)if(D>=Q.X&&D<Q.Y){bAlready=true;break;}
			if(!bAlready){A=FMath::Min(A,D);B=FMath::Max(B,D+1);}
		}
		if(A>=B)continue;
		TArray<FIntPoint> Next;if(const auto* Old=MineAir.Find(Col))Next=*Old;
		const int32 Prev=Next.Num();Merge(Next,A,B);
		Edits.Add({Col,Next.Num()-Prev,MoveTemp(Next)});
	}
	Edits.Sort([C](const FEdit& A,const FEdit& B){if((A.Delta<=0)!=(B.Delta<=0))return A.Delta<=0;if(A.Col==C||B.Col==C)return A.Col==C&&B.Col!=C;return A.Col<B.Col;});for(FEdit& E:Edits){if(Count+E.Delta>MineMaxSpans)continue;Count+=E.Delta;MineAir.Add(E.Col,MoveTemp(E.Next));Changed=true;}
	if(Changed){++GNr;++Griffe;Sacken();}
	return Changed;
}
bool FKzStand::Frei(const FKzKnolle& K) const
{
	if(K.N<=0)return false;
	if(!MineVoxelMode())return GartenZ(K.X,K.Y)<K.Z+K.Gr*.45f;
	// Ore embedded in a wall is revealed as soon as its visible face has air.
	if(!MineSolid(K.X,K.Y,K.Z))return true;
	for(const FVector& V:{FVector(K.Gr*.8f,0,0),FVector(-K.Gr*.8f,0,0),FVector(0,K.Gr*.8f,0),FVector(0,-K.Gr*.8f,0),FVector(0,0,K.Gr*.8f),FVector(0,0,-K.Gr*.8f)})
		if(!MineSolid(K.X+V.X,K.Y+V.Y,K.Z+V.Z))return true;
	return false;
}
FString FKzStand::MineAirPack() const
{
	TArray<uint8> Buf;TArray<int32> Keys;MineAir.GetKeys(Keys);Keys.Sort();
	auto Word=[&](int32 V){Buf.Add(uint8(V&255));Buf.Add(uint8((V>>8)&255));};
	for(int32 C:Keys)for(const FIntPoint& Q:MineAir.FindChecked(C)){Word(C);Word(Q.X);Word(Q.Y);}
	return Buf.Num()?FBase64::Encode(Buf):FString();
}
bool FKzStand::MineAirLoad(const FString& Text)
{
	if(Text.Len()>MineMaxSpans*8+8)return false;
	TArray<uint8> Buf;if(!FBase64::Decode(Text,Buf)||Buf.Num()%6||Buf.Num()/6>MineMaxSpans)return false;
	auto Word=[&](int32 I){return int32(Buf[I])+(int32(Buf[I+1])<<8);};
	TMap<int32,TArray<FIntPoint>> Next;
	for(int32 I=0;I<Buf.Num();I+=6)
	{
		const int32 C=Word(I),A=Word(I+2),B=Word(I+4);if(C<0||C>=W*W||C%W<2||C%W>=W-2||C/W<2||C/W>=W-2||A<0||A>=B||B>Depth)return false;
		Merge(Next.FindOrAdd(C),A,B);
	}
	MineAir=MoveTemp(Next);++GNr;Sacken();return true;
}
uint32 FKzStand::MineAirHash() const
{
	uint32 Hh=0;for(const auto& Q:MineAir)Hh^=FCrc::MemCrc32(Q.Value.GetData(),Q.Value.Num()*sizeof(FIntPoint),uint32(Q.Key)+1);
	return Hh;
}