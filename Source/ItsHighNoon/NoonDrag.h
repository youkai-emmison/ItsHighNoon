#pragma once

#include "NoonMatch.h"

namespace Noon
{
    // All input and drawing use the same virtual canvas, including letterboxing.
    struct FDrag
    {
        int32 Held = INDEX_NONE;
        int32 Source = INDEX_NONE;
        int32 Round = INDEX_NONE;

        static constexpr float Left = 144, Span = 1008;
        static float Pitch(int32 Count) { return FMath::Min(131.f, Span / FMath::Max(1, Count)); }
        static float CardPitch(int32 Count) { return FMath::Min(172.f,860.f/FMath::Max(Count,1)); }
        static float CardX(int32 Index, int32 Count) { return 458.f + (Index-(Count-1)*.5f)*CardPitch(Count); }
        static int32 HandAt(int32 Count, float X, float Y)
        {
            if (Y>=516 && Y<=632)
                for (int32 I=0; I<Count; ++I)
                    if (FMath::Abs(X-CardX(I,Count))<CardPitch(Count)/2-2) return I;
            return INDEX_NONE;
        }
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
        bool Active() const { return Held != INDEX_NONE; }
        void Cancel() { *this = FDrag{}; }
        void Press(FMatch& Game, float X, float Y)
        {
            Cancel();
            if (Game.Stage != EStage::Planning) return;
            Round = Game.Round;
            const auto& P = Game.Player();
            Source = Hit(P.Plan.Num(), X, Y);
            if (Source != INDEX_NONE)
            {
                if (P.Plan[Source].DrawLocked())
                {
                    Game.Notice=TEXT("抽牌已锁定，不能撤回或移动");
                    Cancel();
                    return;
                }
                if (Source < Game.Bot().Revealed) { Game.Notice=TEXT("对手已揭示，无法移动"); return; }
                Held = P.Plan[Source].Slot;
            }
            else
            {
                const int32 Index = HandAt(P.Hand.Num(),X,Y);
                if (Index==INDEX_NONE) return;
                const int32 Slot=P.Hand[Index];
                if (P.Cost(P.Deck[Slot])>P.Points) Game.Notice=TEXT("点数不足");
                else Held=Slot;
            }
            if (Active()) Game.Notice.Reset();
        }
        void Release(FMatch& Game, float X, float Y)
        {
            if (Active() && Round == Game.Round && Game.Stage == EStage::Planning)
            {
                if (InRow(X,Y))
                {
                    int32 Position = Gap(Game.Player().Plan.Num(), X);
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
