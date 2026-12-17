#pragma once
#include "NoonPaint.h"
#include "NoonMatch.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

namespace Noon
{
namespace Vfx
{
using namespace Paint;
constexpr double Tau=2*UE_DOUBLE_PI;
constexpr double Hit=FMatch::ImpactTime;
inline double Ramp(double T,double Start,double End)
{
    return FMath::SmoothStep(0.,1.,(T-Start)/(End-Start));
}
inline C Tint(uint32 Hex,double Alpha)
{
    C Out=Color(Hex);
    Out.A=FMath::Clamp(Alpha,0.,1.);
    return Out;
}
inline V Rad(double A,double X,double Y) {return {X*FMath::Cos(A),Y*FMath::Sin(A)};}

struct FBrush : FPaint
{
    using FPaint::FPaint;
    void Shade(V A,V B,V D,C CA,C CB,C CD)
    {
        Tri(A,B,D,CA);
        Tris.Last().V1_Color=CB;
        Tris.Last().V2_Color=CD;
    }
    void Fade(V A,V B,V D,V E,C CA,C CB,C CD,C CE)
    {
        Shade(A,B,D,CA,CB,CD);
        Shade(D,E,A,CD,CE,CA);
    }
    void Stroke(V A,V B,double W,C Col)
    {
        const V N=V(B.Y-A.Y,A.X-B.X).GetSafeNormal()*(W*.5);
        Quad(A-N,B-N,B+N,A+N,Col);
    }
    void Ring(V O,double W,double H,double Width,C Col,double Start=0,double Span=Tau)
    {
        const int Num=FMath::Max(6,FMath::CeilToInt(Span*12));
        V Prev=O+Rad(Start,W,H);
        for(int I=1;I<=Num;++I)
        {
            const V Next=O+Rad(Start+Span*I/Num,W,H);
            Stroke(Prev,Next,Width,Col);
            Prev=Next;
        }
    }
    void Halo(V O,double W,double H,C Col)
    {
        const C Blank(Col.R,Col.G,Col.B,0);
        for(int I=0;I<32;++I)
            Shade(O,O+Rad(Tau*I/32,W,H),O+Rad(Tau*(I+1)/32,W,H),Col,Blank,Blank);
    }
    void Star(V O,double Size,C Col)
    {
        for(int I=0;I<4;++I)
        {
            const V D=Rad(Tau*I/4,Size*.72,Size),N(-D.Y,D.X);
            Tri(O-N*.18,O+D,O+N*.18,Col);
        }
    }
};

}
}
