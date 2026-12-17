#pragma once

#include "CoreMinimal.h"
#include "NoonRules.h"

class UCanvas;

namespace Noon
{
    struct FMatch;
    struct FPose { float Offset=0, Flash=0; };
    FPose CombatPose(const FMatch& Game, bool Left);
    // Stage coordinates use the same 1200 x 675 safe area as the HUD.
    struct FStageView
    {
        UCanvas* Canvas;
        float Ox, Oy, Scale;
        void DrawFloor(EPhase Phase, FLinearColor Ground, FLinearColor Horizon) const;
        void DrawFuse(double Elapsed, double Duration) const;
        void DrawCombat(const FMatch& Game, bool Behind) const;
        void DrawKing(const FMatch& Game) const;
        void DrawCasino(const FMatch& Game) const;
        void DrawAwakening(float Openness, float MistTime) const;
    };
}
