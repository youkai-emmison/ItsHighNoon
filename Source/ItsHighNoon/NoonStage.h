#pragma once

#include "CoreMinimal.h"
#include "NoonRules.h"

class UCanvas;

namespace Noon
{
    // Stage coordinates use the same 1200 x 675 safe area as the HUD.
    struct FStageView
    {
        UCanvas* Canvas;
        float Ox, Oy, Scale;
        void DrawFloor(EPhase Phase, FLinearColor Ground, FLinearColor Horizon) const;
        void DrawFuse(double Elapsed, double Duration) const;
    };
}
