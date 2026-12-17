#pragma once

#include "NoonRules.h"
#include "NoonCharacter.h"

namespace Noon
{
    enum class EStage : uint8 { Ready, Spin, Planning, Playback, Finished };
    enum class EOutcome : uint8 { None, Win, Loss, Draw };
    struct FMatch
    {
        static constexpr double SpinSeconds = 3.0;
        static constexpr double RoundSeconds = 60.0;
        static constexpr double Interval = 5.0;
        static constexpr double BeatSeconds = 1.25;
        static constexpr double ImpactTime = .42;
        static constexpr double LuckSeconds = 1.08;
        static constexpr double RevivalSeconds = 1.35;
        static constexpr double WheelSeconds = 3.0;
        double WheelRemaining = 0;
        double GoldTime = 0;
        double Duration() const { return BeatSeconds + (Player().Reviving || Bot().Reviving ? RevivalSeconds : 0.); }
        void BeginBeat();
        EStage Stage = EStage::Ready;
        EOutcome Outcome = EOutcome::None;
        FCharacter& Player() { return HumanSlot.Get(); }
        const FCharacter& Player() const { return HumanSlot.Get(); }
        FCharacter& Bot() { return RivalSlot.Get(); }
        const FCharacter& Bot() const { return RivalSlot.Get(); }
        ECard LocalUltimate() const
        {
            if ((Stage!=EStage::Planning && Stage!=EStage::Playback) || !Player().Ultimate)
                return ECard::None;
            return Player().Skill;
        }
        int32 Round = 0;
        int32 VisualSeed = 0;
        double Elapsed = 0;
        double NextDecision = Interval;
        FString Notice;
        int32 Beat = 0;
        bool bBotTurn = false;
        int32 ActionTotal() const { return Player().Plan.Num()+Bot().Plan.Num(); }
        int32 ActionNumber() const
        {
            return FMath::Min(Player().Plan.Num(),Beat+int32(bBotTurn))+FMath::Min(Bot().Plan.Num(),Beat)+1;
        }
        bool bApplied = false;
        int32 LostPlayer = 0, LostBot = 0;
        int32 Multiplier() const { return Round == PhaseCount - 1 ? 3 : 1; }
        int32 Count() const { return FMath::Max(Player().Plan.Num(), Bot().Plan.Num()); }
        FAction Current(bool bPlayer) const;
        bool Edit(int32 Slot, int32 From, int32 To);
        int32 KeepOnClear() const { return FMath::Max(Player().ThroughLastDraw(),Bot().Revealed); }
        void ClearPlan();
        void Start(int32 Seed, EHero Human=EHero::King, EHero Rival=EHero::Witch);
        void Advance(double Seconds);
        void Lock();
        void Activate(FCharacter& Side);
        void Choose(int32 Index);

    private:
        FCharacterSlot HumanSlot, RivalSlot;
        FRandomStream Rng;
        void BeginSpin();
        void Reveal();
        void Finish();
        void Decide();
        void Resolve();
    };
}
