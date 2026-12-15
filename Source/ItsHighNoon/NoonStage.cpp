#include "NoonStage.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"

namespace Noon
{
namespace
{
    using V = FVector2D;
    using C = FLinearColor;

    C Color(uint32 Rgb)
    {
        return C::FromSRGBColor(FColor((Rgb >> 16) & 255, (Rgb >> 8) & 255, Rgb & 255));
    }

    struct FPaint
    {
        const FStageView& View;
        TArray<FCanvasUVTri> Tris;
        explicit FPaint(const FStageView& In) : View(In) { Tris.Reserve(1300); }
        V Screen(V P) const { return V(View.Ox, View.Oy) + P * View.Scale; }
        void Tri(V A, V B, V D, C Tint)
        {
            auto& T = Tris.AddDefaulted_GetRef();
            T.V0_Pos = Screen(A);
            T.V1_Pos = Screen(B);
            T.V2_Pos = Screen(D);
            T.V0_UV = T.V1_UV = T.V2_UV = V::ZeroVector;
            T.V0_Color = T.V1_Color = T.V2_Color = Tint;
        }
        void Quad(V A, V B, V D, V E, C Tint)
        {
            Tri(A, B, D, Tint);
            Tri(D, E, A, Tint);
        }
        void Band(double X, double Y, double W, double H, C Tint)
        {
            Quad({X,Y},{X+W,Y},{X+W,Y+H},{X,Y+H},Tint);
        }
        void Oval(double X, double Y, double W, double H, C Tint, int32 N = 24)
        {
            V P(X+W, Y);
            for (int32 I=1; I<=N; ++I)
            {
                const double A = 2 * UE_DOUBLE_PI * I / N;
                const V Q(X + W * FMath::Cos(A), Y + H * FMath::Sin(A));
                Tri({X,Y}, P, Q, Tint);
                P = Q;
            }
        }
        void Flush()
        {
            FCanvasTriangleItem Item(FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector, GWhiteTexture);
            Item.TriangleList = MoveTemp(Tris);
            Item.BlendMode = SE_BLEND_Translucent;
            View.Canvas->DrawItem(Item);
        }
    };
}

void FStageView::DrawFloor(EPhase Phase, FLinearColor Ground, FLinearColor Horizon) const
{
    FPaint P(*this);
    const bool Night = Phase == EPhase::Midnight;
    const C Sand = Color(Night ? 0x59547C : Phase == EPhase::HighNoon ? 0xDD965B :
                         Phase == EPhase::Dawn ? 0xCF8164 : 0xBE6346);
    const C Shade = FMath::Lerp(Ground, Sand, .29f);
    const C Edge = FMath::Lerp(Sand, Horizon, .48f);
    const C Light = FMath::Lerp(Edge, Color(0xFFE1AC), Night ? .10f : .32f);
    const C Stone = FMath::Lerp(Ground, Sand, .64f);
    const C Deep = Color(Night ? 0x121126 : 0x2F192B);
    const C Face = FMath::Lerp(Sand, Ground, .21f);

    // The top of the terrace and the chipped front face sit on different planes.
    P.Band(0, 398, 1200, 80, Shade);
    P.Band(0, 399, 1200, 51, Face);
    P.Band(0, 400, 1200, 19, Sand);
    FRandomStream Details(3931);
    const auto Rand = [&](float Min, float Max) { return double(Details.FRandRange(Min, Max)); };
    double X = 0;
    while (X < 1200)
    {
        const double End = FMath::Min(1200., X + Rand(32, 112));
        const double Y = Rand(388, 397);
        P.Quad({X,Y},{End,Y+1},{End,405},{X,405},Edge);
        P.Tri({X,Y},{End,Y+1},{X+(End-X)*.25,Y+3},Light);
        const double Lip = Rand(436,449);
        P.Quad({X,Lip},{End,Lip-3},{End,452},{X,452},Stone);
        P.Quad({X,Lip},{End,Lip-3},{End-7,Lip+2},{X+10,Lip+6},Sand);
        P.Quad({X,451},{End,449},{End-9,Rand(462,478)},{X,465},Ground);
        P.Tri({X,451},{X+13,453},{X,462},Stone);
        X = End;
    }
    P.Band(0, 478, 1200, 9, Ground);
    for (int32 I=0; I<146; ++I)
    {
        const double A = Rand(5,1150), B = Rand(401,442), W = Rand(4,41);
        P.Tri({A,B},{A+W,B-.6},{A+W*.21,B+Rand(1,3)}, I%3 ? Stone : Edge);
    }
    const auto Rock = [&](double A, double B, double W, double H)
    {
        P.Oval(A, B+1, W*.68, H*.17, Shade, 8);
        P.Quad({A-W*.5,B},{A-W*.27,B-H},{A+W*.19,B-H*.86},{A+W*.53,B},Ground);
        P.Tri({A-W*.5,B},{A-W*.27,B-H},{A+W*.09,B-H*.57},Stone);
        P.Tri({A-W*.27,B-H},{A+W*.19,B-H*.86},{A+W*.09,B-H*.57},Edge);
    };
    for (int I=0; I<18; ++I)
    {
        const double A = Rand(10,1190);
        const double B = Rand(402,438);
        Rock(A,B,Rand(6,20),Rand(3,7));
    }
    for (double A : { 34., 128., 423., 780., 1075., 1162. })
    {
        const double B = A > 200 && A < 1000 ? 399 : 416;
        const double Size = B == 399 ? .49 : 1.;
        for (int I=-4; I<=4; ++I)
        {
            const double H = Size * Rand(17,43);
            P.Tri({A-4,B},{A+4,B},{A+Size*I*8,B-H*(1.-FMath::Abs(I)*.13)},I%2 ? Ground : Shade);
        }
        Rock(A-17*Size,B,32*Size,16*Size);
        Rock(A+4*Size,B+2,22*Size,9*Size);
    }
    // Local grounding shadows keep both sets of boots on the same ledge.
    for (double A : { 265., 935. })
    {
        const double Dx = Phase == EPhase::Dusk ? -52. : Phase == EPhase::Dawn ? 52. : 0.;
        P.Oval(A+Dx, 423, 91+FMath::Abs(Dx), 8, Shade);
        P.Oval(A, 423, 85, 6, Deep);
    }
    // Frame the ledge at the outer corners, clear of the card hit boxes.
    Rock(23,454,111,42);
    Rock(76,459,63,23);
    Rock(1180,452,106,38);
    Rock(1124,460,70,26);
    P.Flush();
}

// Burn position has one source of truth: the round clock. No second timer can drift.
void FStageView::DrawFuse(double Elapsed, double Duration) const
{
    constexpr double Left = 45, Right = 1155, Y = 30;
    const double Tip = FMath::Lerp(Left, Right, FMath::Clamp(Elapsed / Duration, 0., 1.));
    FPaint P(*this);
    const C Ink = Color(0x24182C), Char = Color(0x58404A), Shade = Color(0x864329);
    const C Amber = Color(0xD6863B), Gold = Color(0xFFCB6D), Gleam = Color(0xFFF0BC);
    P.Band(Left,Y-7,Right-Left,15,Ink);
    P.Band(Left,Y-4,Tip-Left,7,Char);
    P.Band(Tip,Y-5,Right-Tip,10,Shade);
    for (double X=Left; X<Right; X+=10)
    {
        const bool Lit = X+5 > Tip;
        if (!Lit)
        {
            P.Tri({X,Y+2},{X+7,Y-3},{X+9,Y-3},Ink);
            continue;
        }
        P.Quad({X-2,Y+4},{X+3,Y-5},{X+11,Y-5},{X+6,Y+5},Amber);
        P.Quad({X-1,Y+2},{X+3,Y-5},{X+10,Y-5},{X+6,Y+2},Gold);
        P.Quad({X+2,Y-2},{X+4,Y-5},{X+9,Y-5},{X+7,Y-2},Gleam);
    }
    // Quarter knots read at a glance, even at low resolution.
    for (int32 I=1; I<4; ++I)
    {
        const double X = Left + (Right-Left) * I / 4.;
        P.Band(X-5,Y-9,10,18,Ink);
        P.Band(X-3,Y-7,6,14,X > Tip ? Amber : Char);
        P.Band(X-2,Y-6,2,10,X > Tip ? Gleam : Ink);
    }
    for (double X : { Left, Right })
    {
        P.Oval(X,Y,14,14,Ink,8);
        P.Oval(X,Y,11,11,Amber,8);
        P.Oval(X,Y,8,8,Shade,8);
        P.Oval(X,Y,5,5,Gold,4);
    }

    const double Pulse = FMath::Sin(Elapsed*24) + .45*FMath::Sin(Elapsed*43);
    const C Red = Color(0xF54826), Fire = Color(0xFF991B), Hot = Color(0xFFEF65);
    for (int32 I=4; I>=1; --I)
    {
        C Glow = Fire;
        Glow.A = .085f;
        P.Oval(Tip,Y-2,10+I*4+Pulse,9+I*3+Pulse,Glow);
    }
    P.Oval(Tip,Y,11+Pulse,10,Red);
    P.Tri({Tip-9,Y},{Tip+5,Y},{Tip-9+Pulse*3,Y-23},Red);
    P.Tri({Tip-6,Y},{Tip+9,Y+2},{Tip+7-Pulse*3,Y-17},Fire);
    P.Oval(Tip,Y,8,8,Fire);
    P.Tri({Tip-6,Y},{Tip+5,Y},{Tip+Pulse*2,Y-17+Pulse*2},Hot);
    P.Oval(Tip,Y,6,6,Hot);
    P.Oval(Tip,Y+1,3.5,4,C::White);
    for (int32 I=0; I<16; ++I)
    {
        const double Life = FMath::Frac(Elapsed*(1.45+.18*(I%5)) + .618*I);
        const double Dx = (I%2 ? -1 : 1) * (10 + I*1.65) * Life;
        const double Dy = (I%4 == 0 ? 1 : -1) * (12+I*.92) * Life;
        const double X = Tip + Dx, B = Y+Dy;
        const double R = 2.1 - 1.6*Life;
        P.Tri({X-R,B},{X+R,B},{X+Dx*.22,B+Dy*.22}, Life < .45 ? Gleam : Fire);
    }
    P.Flush();
}
}
