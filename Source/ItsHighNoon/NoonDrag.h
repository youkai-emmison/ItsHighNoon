#pragma once

#include "NoonMatch.h"

namespace Noon
{
    // All input and drawing use the same virtual canvas, including letterboxing.
    struct FDrag
    {
        ETactic Held = ETactic::Wait;
        int32 Source = INDEX_NONE;
        int32 Round = INDEX_NONE;

        static constexpr float Left = 144, Span = 1008;
        static float Pitch(int32 Count) { return FMath::Min(131.f, Span / FMath::Max(1, Count)); }
        static float CardX(int32 Index) { return 176 + 284 * Index; }
        static bool InRow(float X, float Y) { return X >= 32 && X < 1168 && Y >= 434 && Y < 508; }
        static int32 Hit(int32 Count, float X, float Y)
        {
            if (!InRow(X,Y) || X < Left || X >= Left + Count * Pitch(Count)) return INDEX_NONE;
            return FMath::FloorToInt((X-Left)/Pitch(Count));
        }
        static int32 Gap(int32 Count, float X)
        {
            return FMath::Clamp(FMath::RoundToInt((X-Left)/Pitch(Count)), 0, Count);
        }
        bool Active() const { return Held != ETactic::Wait; }
        void Cancel() { *this = FDrag{}; }
        void Press(FMatch& Game, float X, float Y)
        {
            Cancel();
            if (Game.Stage != EStage::Planning) return;
            Round = Game.Round;
            Source = Hit(Game.Plan.Num(), X, Y);
            if (Source != INDEX_NONE) Held = Game.Plan[Source];
            else if (Y >= 519 && Y <= 625)
            {
                for (int32 I=0; I<UE_ARRAY_COUNT(Moves); ++I)
                {
                    if (FMath::Abs(X-CardX(I)) > 134) continue;
                    if (Game.Player.Points < Moves[I].Cost) Game.Notice = TEXT("点数不足");
                    else Held = Moves[I].Action;
                }
            }
            if (Active()) Game.Notice.Reset();
        }
        void Release(FMatch& Game, float X, float Y)
        {
            if (Active() && Round == Game.Round && Game.Stage == EStage::Planning)
            {
                if (InRow(X,Y))
                {
                    int32 Position = Gap(Game.Plan.Num(), X);
                    if (Source != INDEX_NONE && Position > Source) --Position;
                    Game.Edit(Held, Source, Position);
                }
                else if (Source != INDEX_NONE && X >= 32 && X <= 870 && Y >= 519 && Y <= 630)
                    Game.Edit(Held, Source, INDEX_NONE);
            }
            Cancel();
        }
    };
}
