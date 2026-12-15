#pragma once

#include "NoonRules.h"

namespace Noon
{
    enum class EStage : uint8 { Ready, Spin, Planning, Playback, Finished };
    enum class EOutcome : uint8 { None, Win, Loss, Draw };
    enum class ETactic : uint8 { Attack, Guard, Focus, Wait };

    struct FMove
    {
        ETactic Action;
        ECardKind Kind;
        const TCHAR* Title;
        const TCHAR* Detail;
        int32 Cost;
    };

    // Temporary, reusable test cards. Deck selection and draw rules are still open.
    inline constexpr FMove Moves[] = {
        { ETactic::Attack, ECardKind::Attack, TEXT("进攻"), TEXT("造成 3 点伤害"), 2 },
        { ETactic::Guard, ECardKind::Defense, TEXT("防御"), TEXT("本轮护盾 +2"), 1 },
        { ETactic::Focus, ECardKind::Effect, TEXT("蓄力"), TEXT("下次进攻伤害 +5"), 2 }
    };

    struct FWheel
    {
        static constexpr int32 Count = 6;
        int32 Marks[Count] = {};
        int32 Selected = 0;
        void Roll(FRandomStream& Rng);
        int32 Value() const { return Marks[Selected]; }
    };

    struct FSide
    {
        static constexpr int32 MaxHealth = 24;
        int32 Health = MaxHealth;
        int32 Points = 0;
        int32 Shield = 0;
        int32 Boost = 0;
        FWheel Wheel;
    };

    struct FMatch
    {
        static constexpr double SpinSeconds = 3.0;
        static constexpr double RoundSeconds = 60.0;
        static constexpr double Interval = 5.0;
        static constexpr double BeatSeconds = 1.25;
        static constexpr double ImpactTime = .42;
        EStage Stage = EStage::Ready;
        EOutcome Outcome = EOutcome::None;
        FSide Player, Bot;
        int32 Round = 0;
        double Elapsed = 0;
        double NextDecision = Interval;
        FString Notice;
        TArray<ETactic> Plan, Opponent;
        int32 Beat = 0;
        bool bApplied = false;
        int32 LostPlayer = 0, LostBot = 0;
        int32 Multiplier() const { return Round == PhaseCount - 1 ? 3 : 1; }
        int32 Count() const { return FMath::Max(Plan.Num(), Opponent.Num()); }
        ETactic Current(bool bPlayer) const;
        bool Edit(ETactic Action, int32 From, int32 To);
        void ClearPlan();
        void Start(int32 Seed);
        void Advance(double Seconds);
        void Lock();

    private:
        FRandomStream Rng;
        void BeginSpin();
        void Reveal();
        void Finish();
        void Decide();
        void Resolve();
    };
}
