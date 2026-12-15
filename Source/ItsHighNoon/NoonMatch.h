#pragma once

#include "NoonRules.h"
#include "NoonCards.h"

namespace Noon
{
    enum class EStage : uint8 { Ready, Spin, Planning, Playback, Finished };
    enum class EOutcome : uint8 { None, Win, Loss, Draw };
    struct FWheel
    {
        static constexpr int32 Count = 6;
        int32 Marks[Count] = {};
        int32 Selected = 0;
        void Roll(FRandomStream& Rng);
        int32 Value() const { return Marks[Selected]; }
    };

    struct FAction
    {
        ECard Id = ECard::None;
        int32 Slot = INDEX_NONE;
        int32 Known = 0;
        bool Lucky = false;
        bool Cancelled = false;
    };

    struct FSide
    {
        EHero Hero = EHero::King;
        int32 Health = 70, Points = 0, Budget = 0, Shield = 0;
        FWheel Wheel;
        TArray<ECard> Deck, Removed;
        TArray<int32> Hand, Rolls;
        TArray<FAction> Plan;
        int32 Dream = 0, Wind = 0, Bombs = 0, Weak = 0, Loss = 0;
        int32 InstinctStart = 0, NullSlot = INDEX_NONE;
        int32 Revealed = 0, Target = INDEX_NONE;
        bool Lucid = false, Instinct = false, Joker = false, Revived = false;
        ECard Reward = ECard::None;
        bool Ultimate = false;
        int32 Cost(ECard Id) const { return Revived ? 12 : Spec(Id).Cost; }
        void Init(EHero Who);
        void Deal(FRandomStream& Rng);
        int32 Fortune() const;
        TArray<int32> OrderSlots() const;
        void Draft(const TArray<int32>& Slots, int32 OtherCount);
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
        int32 Beat = 0;
        bool bApplied = false;
        int32 LostPlayer = 0, LostBot = 0;
        int32 Multiplier() const { return Round == PhaseCount - 1 ? 3 : 1; }
        int32 Count() const { return FMath::Max(Player.Plan.Num(), Bot.Plan.Num()); }
        FAction Current(bool bPlayer) const;
        bool Edit(int32 Slot, int32 From, int32 To);
        void ClearPlan();
        void Start(int32 Seed, EHero Human=EHero::King, EHero Rival=EHero::Witch);
        void Advance(double Seconds);
        void Lock();
        void Activate(FSide& Side);
        void Choose(int32 Index);

    private:
        FRandomStream Rng;
        void BeginSpin();
        void Reveal();
        void Finish();
        void Decide();
        void Resolve();
    };
}
