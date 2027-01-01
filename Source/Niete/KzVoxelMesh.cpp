#include "KzWelt.h"
#include "KzLogik.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

// Sparse surface nets. The gameplay still stores exact solid/air cells; this
// mesh only rounds their rendering at sampled boundaries. No new terrain space.
namespace
{
constexpr int32 MineGridWidth=FKzStand::MineWidthCells,Depth=FKzStand::MineDepthCells;
constexpr float H=.5f;
constexpr int64 EdgeBudget=160000;
using FAir=TArray<TArray<FIntPoint>>;
const TArray<FIntPoint> EmptyAir;

const TArray<FIntPoint>& Spans(const FAir& Air,int32 I,int32 J)
{
	return I>=0&&I<MineGridWidth&&J>=0&&J<MineGridWidth?Air[J*MineGridWidth+I]:EmptyAir;
}
bool Solid(const FAir& Air,int32 I,int32 J,int32 D)
{
	if(D<0)return false;if(D>=Depth)return true;
	for(const FIntPoint& Q:Spans(Air,I,J)){if(D<Q.X)break;if(D<Q.Y)return false;}
	return true;
}
// Enumerate A\B using sorted spans. Each emitted range is a real solid/air
// boundary, so cost scales with exposed surface instead of the full 500 m grid.
template<typename F>
void Difference(const TArray<FIntPoint>& A,const TArray<FIntPoint>& B,F Emit)
{
	int32 StartB=0;
	for(const FIntPoint& Q:A)
	{
		int32 Start=Q.X;while(StartB<B.Num()&&B[StartB].Y<=Start)++StartB;
		for(int32 I=StartB;I<B.Num();++I)
		{
			const FIntPoint& E=B[I];if(E.X>=Q.Y)break;
			if(E.X>Start)Emit(Start,FMath::Min(E.X,Q.Y));
			Start=FMath::Max(Start,E.Y);if(Start>=Q.Y)break;
		}
		if(Start<Q.Y)Emit(Start,Q.Y);
	}
}
// Axial boundary edge => 4 active dual cubes. For +X and +Y the order
// is clockwise looking down the positive axis; d grows downward, not up.
template<typename F>
void Edges(const FAir& Air,F Emit)
{
	for(int32 J=0;J<MineGridWidth;++J)for(int32 I=0;I<MineGridWidth;++I)
	{
		const auto& R=Spans(Air,I,J);
		if(R.IsEmpty()||R[0].X>0)Emit(I,J,-1,2,-1,0,false);
		for(const FIntPoint& Q:R)
		{
			if(Q.X>0)Emit(I,J,Q.X-1,2,Q.X-1,Q.X,true);
			Emit(I,J,Q.Y-1,2,Q.Y-1,Q.Y,false);
		}
	}
	for(int32 Axis=0;Axis<2;++Axis)
	for(int32 A=-1;A<MineGridWidth;++A)for(int32 B=0;B<MineGridWidth;++B)
	{
		const int32 I=Axis==0?A:B,J=Axis==0?B:A;
		const auto& R=Spans(Air,I,J);
		const auto& T=Spans(Air,I+(Axis==0),J+(Axis==1));
		Difference(R,T,[&](int32 Lo,int32 Hi){Emit(I,J,Lo,Axis,Lo,Hi,false);});
		Difference(T,R,[&](int32 Lo,int32 Hi){Emit(I,J,Lo,Axis,Lo,Hi,true);});
	}
}
FVector Sample(int32 I,int32 J,int32 D)
{
	return FVector(Kz::GX0+(I+.5)*H,Kz::GY0+(J+.5)*H,-(D+.5)*H);
}
// Surface-net averaging may bridge a concave corner into logical air. Every
// emitted quad is owned by a particular solid voxel, so its shared dual vertex
// must belong to ALL occupied sample voxels incident on that vertex. Project
// into their common closed intersection; convex edges can still bevel while
// concave/ambiguous corners cannot leave a visible but undiggable wedge.
FVector SurfaceVertex(int32 I,int32 J,int32 D,const bool (&S2)[8])
{
    FVector Sum=FVector::ZeroVector;int32 Crossings=0;
    const FVector Mid=Sample(I,J,D)+FVector(.25,.25,-.25);
    FVector Lo=Mid-FVector(.25),Hi=Mid+FVector(.25);
    for(int32 C=0;C<8;++C)
    {
        const FVector A=Sample(I+(C&1),J+((C>>1)&1),D+((C>>2)&1));
        if(S2[C])for(int32 Axis=0;Axis<3;++Axis)
        {
            Lo[Axis]=FMath::Max(Lo[Axis],A[Axis]-.25);
            Hi[Axis]=FMath::Min(Hi[Axis],A[Axis]+.25);
        }
        for(int32 Ax=0;Ax<3;++Ax)
        {
            const int32 Mask=1<<Ax;
            if((C&Mask)||S2[C]==S2[C|Mask])continue;
            const int32 E=C|Mask;
            const FVector B=Sample(I+(E&1),J+((E>>1)&1),D+((E>>2)&1));
            Sum+=(A+B)*.5;++Crossings;
        }
    }
    // Mixed occupancy always has a crossing, but preserve a finite fallback.
    FVector O=Crossings?Sum/Crossings:Mid;
    for(int32 Axis=0;Axis<3;++Axis)O[Axis]=FMath::Clamp(O[Axis],Lo[Axis],Hi[Axis]);
    return O;
}
uint32 CubeKey(int32 I,int32 J,int32 D)
{
	return uint32(I+1)|(uint32(J+1)<<6)|(uint32(D+1)<<12);
}
struct FMesh
{
	TArray<FVector> P,Normals;TArray<int32> Ind;TArray<FVector2D> UV;
	TArray<FLinearColor> Color;TArray<FProcMeshTangent> Ta;
	int32 Add(const FVector& V){const int32 Id=P.Add(V);Normals.Add(FVector::ZeroVector);return Id;}
	void Tri(int32 A,int32 B,int32 C)
	{
		const FVector Normal=FVector::CrossProduct(P[B]-P[A],P[C]-P[A]);
		if(Normal.SizeSquared()<1e-12)return;
		Normals[A]+=Normal;Normals[B]+=Normal;Normals[C]+=Normal;
		// UE procedural mesh uses clockwise front-facing triangles.
		Ind.Append({A,C,B});
	}
	void Quad(int32 A,int32 B,int32 C,int32 D)
	{
		if(FVector::DistSquared(P[A],P[C])<=FVector::DistSquared(P[B],P[D])){Tri(A,B,C);Tri(A,C,D);}
		else {Tri(A,B,D);Tri(B,C,D);}
	}
	void Finish()
	{
		UV.Reserve(P.Num());Color.Reserve(P.Num());Ta.Reserve(P.Num());
		for(int32 I=0;I<P.Num();++I)
		{
			const FVector Q=P[I];FVector Norm=Normals[I].GetSafeNormal();if(Norm.IsNearlyZero())Norm=FVector::UpVector;Normals[I]=Norm;
			// Gentle layered soil colours, shaded consistently across common vertices.
			const float Z=(float)-Q.Z,Noise=FMath::PerlinNoise3D(Q*.83f);
			const FLinearColor Soil(.45f,.32f,.20f),Clay(.57f,.44f,.31f),Stone(.49f,.455f,.395f),Grass(.435f,.651f,.306f);
			const float Layer=FMath::Clamp((Z+.10f*Noise-.45f)/1.2f,0.f,1.f);
			FLinearColor C=FMath::Lerp(Soil,Clay,Layer);
			C=FMath::Lerp(C,Stone,FMath::Clamp((Z-1.2f+.18f*Noise)/1.4f,0.f,1.f));
			const float G=FMath::Clamp((.11f-Z)/.12f,0.f,1.f)*FMath::Clamp(((float)Norm.Z-.50f)/.45f,0.f,1.f);
			C=FMath::Lerp(C,Grass,G);C*=.91f+.19f*Noise;C.A=1.f;Color.Add(C);
			// Continuous oblique UVs avoid per-quad diagonal discontinuities. The
			// garden material additionally employs world-space detail textures.
			UV.Add(FVector2D(Q.X+Q.Z*.39,Q.Y+Q.Z*.53));
			FVector Tangent=(FVector::ForwardVector-Norm*Norm.X).GetSafeNormal();
			if(Tangent.IsNearlyZero())Tangent=(FVector::RightVector-Norm*Norm.Y).GetSafeNormal();
			Ta.Add(FProcMeshTangent(Tangent,false));
			P[I]*=100;
		}
	}
};
}

void AKzWelt::GartenVoxelNetz(const FKzStand& S)
{
	FAir Air;Air.SetNum(MineGridWidth*MineGridWidth);for(int32 C=0;C<MineGridWidth*MineGridWidth;++C)S.MineAirSpans(C,Air[C]);
	int64 Count=0;Edges(Air,[&](int32,int32,int32,int32,int32 Lo,int32 Hi,bool){Count+=Hi-Lo;});
	FMesh M;
	if(Count<=EdgeBudget)
	{
		TMap<uint32,int32> Verts;Verts.Reserve((int32)FMath::Max<int64>(Count,16));
		M.P.Reserve((int32)FMath::Max<int64>(Count,16));M.Normals.Reserve((int32)FMath::Max<int64>(Count,16));
		M.Ind.Reserve((int32)(Count*6));
		auto Vertex=[&](int32 I,int32 J,int32 D)
		{
			const uint32 Key=CubeKey(I,J,D);if(const int32* Found=Verts.Find(Key))return *Found;
			bool S2[8];for(int32 C=0;C<8;++C)S2[C]=Solid(Air,I+(C&1),J+((C>>1)&1),D+((C>>2)&1));
			const FVector O=SurfaceVertex(I,J,D,S2);
			const int32 Id=M.Add(O);Verts.Add(Key,Id);return Id;
		};
		Edges(Air,[&](int32 I,int32 J,int32 D,int32 Ax,int32 Lo,int32 Hi,bool bSolid)
		{
			for(int32 Z=Lo;Z<Hi;++Z)
			{
				int32 A,B,C,E;
				if(Ax==0){A=Vertex(I,J-1,Z-1);B=Vertex(I,J,Z-1);C=Vertex(I,J,Z);E=Vertex(I,J-1,Z);}
				else if(Ax==1){A=Vertex(I-1,J,Z-1);B=Vertex(I-1,J,Z);C=Vertex(I,J,Z);E=Vertex(I,J,Z-1);}
				else {A=Vertex(I-1,J-1,Z);B=Vertex(I,J-1,Z);C=Vertex(I,J,Z);E=Vertex(I-1,J,Z);}
				// Winding always points into the actual air region.
				if(bSolid)Swap(B,E);
				M.Quad(A,B,C,E);
			}
		});
	}
	else
	{
		// Pathological saved excavation: long, thousands of alternating spans.
		// Retain the same solid boundaries via merged faces rather than allocate
		// an unbounded smooth vertex graph. Normal saves remain in the smooth path.
		auto Quad=[&](const FVector& O,const FVector& U,const FVector& V)
		{
			const int32 A=M.Add(O-U-V),B=M.Add(O+U-V),C=M.Add(O+U+V),D=M.Add(O-U+V);M.Quad(A,B,C,D);
		};
		Edges(Air,[&](int32 I,int32 J,int32 D,int32 Ax,int32 Lo,int32 Hi,bool bSolid)
		{
			const float X=Kz::GX0+(I+.5f)*H,Y=Kz::GY0+(J+.5f)*H;
			if(Ax==2){Quad(FVector(X,Y,-(D+1)*H),FVector(H*.5f,0,0),FVector(0,H*.5f*(bSolid?-1:1),0));return;}
			const float Z=-(Lo+Hi)*H*.5f,Zh=(Hi-Lo)*H*.5f;
			if(Ax==0)Quad(FVector(X+H*.5f,Y,Z),FVector(0,H*.5f*(bSolid?1:-1),0),FVector(0,0,Zh));
			else Quad(FVector(X,Y+H*.5f,Z),FVector(H*.5f*(bSolid?-1:1),0,0),FVector(0,0,Zh));
		});
	}
	M.Finish();
	Garten->CreateMeshSection_LinearColor(0,M.P,M.Ind,M.Normals,M.UV,M.Color,M.Ta,false,false);
	Garten->SetMaterial(0,ArtMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/KZ/M_Garten.M_Garten"))));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKzMineSurfaceOwnershipQA,"Niete.MineSurfaceOwnership",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::ProductFilter)
bool FKzMineSurfaceOwnershipQA::RunTest(const FString&)
{
    // All possible mixed dual cubes and all 65,536 occupancy patterns around
    // an axial solid/air edge. Rotation/reflection symmetry covers other axes.
    FVector V[256];int32 OwnershipFailures=0,Degenerate=0;
    for(int32 Mask=1;Mask<255;++Mask)
    {
        bool SolidCorner[8];for(int32 C=0;C<8;++C)SolidCorner[C]=(Mask&(1<<C))!=0;
        V[Mask]=SurfaceVertex(0,0,0,SolidCorner);
        for(int32 C=0;C<8;++C)if(SolidCorner[C])
        {
            const FVector Q=V[Mask]-Sample(C&1,(C>>1)&1,(C>>2)&1);
            if(FMath::Abs(Q.X)>.250001||FMath::Abs(Q.Y)>.250001||FMath::Abs(Q.Z)>.250001)++OwnershipFailures;
        }
    }
    TestEqual(TEXT("Every dual vertex belongs to every incident solid voxel"),OwnershipFailures,0);
    int32 Variable[2][3][3],B=0;
    for(int32 I=0;I<2;++I)for(int32 J=0;J<3;++J)for(int32 D=0;D<3;++D)
        Variable[I][J][D]=J==1&&D==1?-1:B++;
    const int32 JJ[4]={-1,0,0,-1},DD[4]={-1,-1,0,0};
    const FVector Owner=Sample(0,0,0);
    for(uint32 Pattern=0;Pattern<65536;++Pattern)
    {
        FVector Q[4];
        for(int32 K=0;K<4;++K)
        {
            int32 Mask=0;
            for(int32 C=0;C<8;++C)
            {
                const int32 I=C&1,J=JJ[K]+((C>>1)&1)+1,D=DD[K]+((C>>2)&1)+1;
                const int32 Bit=Variable[I][J][D];
                if(Bit<0?I==0:(Pattern&(1u<<Bit))!=0)Mask|=1<<C;
            }
            Q[K]=V[Mask]+FVector(0,JJ[K]*H,-DD[K]*H);
            FVector Delta=Q[K]-Owner;
            if(FMath::Abs(Delta.X)>.250001||FMath::Abs(Delta.Y)>.250001||FMath::Abs(Delta.Z)>.250001)++OwnershipFailures;
        }
        auto Nondegenerate=[&](int32 A,int32 B,int32 C){return FVector::CrossProduct(Q[B]-Q[A],Q[C]-Q[A]).SizeSquared()>1.e-12;};
        if(FVector::DistSquared(Q[0],Q[2])<=FVector::DistSquared(Q[1],Q[3]))
        {if(!Nondegenerate(0,1,2)||!Nondegenerate(0,2,3))++Degenerate;}
        else if(!Nondegenerate(0,1,3)||!Nondegenerate(1,2,3))++Degenerate;
    }
    TestEqual(TEXT("All axial face triangles stay in the actual owning voxel"),OwnershipFailures,0);
    TestEqual(TEXT("All axial face triangles retain nonzero area"),Degenerate,0);
    return true;
}
#endif
