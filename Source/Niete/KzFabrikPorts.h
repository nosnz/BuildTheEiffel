#pragma once
#include "KzLogik.h"

// Port presentation is derived from the existing machine/line grid. No save data,
// machine dimensions or network command format is changed by these helpers.
namespace KzPorts
{
    static constexpr int32 DX[4]={1,0,-1,0}, DY[4]={0,1,0,-1};

    inline int32 Nachbar(int32 C,int32 D,int32 Dist=1)
    {
        if(C<0||C>=Kz::BX*Kz::BY||D<0||D>3)return -1;
        const int32 X=C%Kz::BX+Dist*DX[D],Y=C/Kz::BX+Dist*DY[D];
        return X<0||X>=Kz::BX||Y<0||Y>=Kz::BY?-1:Y*Kz::BX+X;
    }
    inline FVector2D Vorn(int32 D){return FVector2D(DX[D],DY[D]);}
    inline bool Frei(const FKzStand& S,int32 C)
    {
        return C>=0&&C<Kz::BX*Kz::BY&&!S.Band[C]&&!S.Dampf.Contains(C)&&
            !S.Gesperrt(C%Kz::BX,C/Kz::BX)&&S.MaschineBei(C)<0;
    }
    struct FAuslass
    {
        int32 Innen=-1,Aussen=-1,D=0;
        bool bVerbunden=false,bFrei=false;
        FVector2D Mitte()const{return Kz::ZellOrt(Innen)+Vorn(D)*.70;}
    };
    using FAuslaesse=TArray<FAuslass,TInlineAllocator<4>>;

    inline FAuslaesse MaschinenAuslaesse(const FKzStand& S,int32 I)
    {
        FAuslaesse A;
        if(!S.Masch.IsValidIndex(I)||I<=0)return A;
        const FKzMaschine& M=S.Masch[I];
        if(Kz::WareVon(M.T)<0)return A;
        // Already connected factories keep every real outlet, even old off-axis
        // layouts, corner ports, and connections built before machine rotation.
        for(const FKzLinie& L:S.Linien)
        {
            if(L.Von!=I||!L.Zellen.Num())continue;
            const auto& Z=L.Zellen[0];
            const int32 D=Z.Her;
            if(D<0||D>3)continue;
            const int32 Innen=Nachbar(Z.C,(D+2)%4);
            if(Innen<0||S.MaschineBei(Innen)!=I)continue;
            if(!A.ContainsByPredicate([&](const FAuslass& P){return P.Innen==Innen&&P.D==D;}))
                A.Add({Innen,Z.C,D,true,false});
        }
        if(A.Num())return A;
        // +X is the actual front tap/collection/roller direction in fein.py;
        // the fixed raw bunkers normally send toward the works to the west.
        const int32 Soll=M.T>=Kz::WErz?2:FMath::Clamp(M.Dreh,0,3);
        const int32 C=M.Y*Kz::BX+M.X,Halb=Kz::HalbM(M.T);
        FAuslass Blockiert;
        for(int32 Q:{0,1,3,2})
        {
            const int32 D=(Soll+Q)%4,Innen=Nachbar(C,D,Halb),Aussen=Nachbar(C,D,Halb+1);
            if(Innen<0)continue;
            if(Frei(S,Aussen)){A.Add({Innen,Aussen,D,false,true});return A;}
            // Never stamp an output arrow on an already-connected input.
            if(Blockiert.Innen<0&&(Aussen<0||!S.Band[Aussen]))Blockiert={Innen,Aussen,D,false,false};
        }
        if(Blockiert.Innen>=0)A.Add(Blockiert);
        return A;
    }
    inline int32 GewaehlteSeite(const FKzMaschine& M,int32 A)
    {
        // The middle cell on a footprint face is an explicit exit selection.
        // Old centre picks and corner picks still use the existing automatic route.
        const int32 Halb=Kz::HalbM(M.T),C=M.Y*Kz::BX+M.X;
        for(int32 D=0;D<4;++D)if(A==Nachbar(C,D,Halb))return D;
        return -1;
    }

    inline uint8 WeichenEinlaesse(const FKzStand& S,int32 C)
    {
        if(C<0||C>=Kz::BX*Kz::BY||S.Band[C]!=5)return 0;
        uint8 E=0;
        // Mark every actual incoming side, including old merging paths. A
        // disconnected splitter already knows the direction of an adjacent belt.
        for(const FKzLinie& L:S.Linien)
            for(const auto& Z:L.Zellen)if(Z.C==C&&Z.Her>=0&&Z.Her<4)E|=uint8(1u<<((Z.Her+2)%4));
        for(int32 D=0;D<4;++D)
        {
            const int32 N=Nachbar(C,D);
            if(N>=0&&S.Band[N]==(D+2)%4+1)E|=uint8(1u<<D);
        }
        return E?E:uint8(1u<<2);  // isolated distributor: conventional west inlet
    }
}
