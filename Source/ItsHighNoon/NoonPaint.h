#pragma once
#include "NoonStage.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"

namespace Noon::Paint {
    using V = FVector2D;
    using C = FLinearColor;

    inline C Color(uint32 Rgb)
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
