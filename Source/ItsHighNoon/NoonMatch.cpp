#include "NoonMatch.h"

namespace Noon
{
    void FWheel::Roll(FRandomStream& Rng)
    {
        for (int32 I = 0; I < Count; ++I) Marks[I] = 7 + I;
        for (int32 I = Count - 1; I > 0; --I) Swap(Marks[I], Marks[Rng.RandRange(0, I)]);
        Selected = Rng.RandRange(0, Count - 1);
    }

    void FMatch::Start(int32 Seed)
    {
        *this = FMatch{};
        Rng.Initialize(Seed);
        BeginSpin();
    }

    void FMatch::BeginSpin()
    {
        Stage = EStage::Spin;
        Elapsed = 0;
        NextDecision = Interval;
        Notice.Reset();
        for (FSide* Side : { &Player, &Bot })
        {
            Side->Points = 0;
            Side->Shield = 0;
            Side->Wheel.Roll(Rng);
        }
    }

    void FMatch::Reveal()
    {
        Stage = EStage::Live;
        Elapsed = 0;
        Player.Points = Player.Wheel.Value() * Multiplier();
        Bot.Points = Bot.Wheel.Value() * Multiplier();
        Notice = TEXT("回合开始，可以出牌");
    }

    void FMatch::Finish()
    {
        Stage = EStage::Finished;
        Outcome = Player.Health == Bot.Health ? EOutcome::Draw :
            (Player.Health > Bot.Health ? EOutcome::Win : EOutcome::Loss);
        Notice = FMath::Min(Player.Health, Bot.Health) == 0
            ? TEXT("生命归零") : TEXT("四轮结束，按剩余生命结算");
    }

    void FMatch::Advance(double Seconds)
    {
        // Consume the interval event by event so a slow frame never skips a decision.
        while (Seconds > 0 && (Stage == EStage::Spin || Stage == EStage::Live))
        {
            const double Boundary = Stage == EStage::Spin ? SpinSeconds : FMath::Min(NextDecision, RoundSeconds);
            const double Step = FMath::Min(Seconds, Boundary - Elapsed);
            Seconds -= Step;
            Elapsed += Step;
            if (Elapsed < Boundary) return;
            if (Stage == EStage::Spin)
            {
                Reveal();
            }
            else if (Elapsed >= RoundSeconds)
            {
                // The 60-second deadline takes precedence over a scheduled action.
                if (Round == PhaseCount - 1) Finish();
                else { ++Round; BeginSpin(); }
            }
            else
            {
                NextDecision += Interval;
                DecideAttack();
            }
        }
    }

    static bool Affordable(const FSide& Side, ETactic Action)
    {
        const int32 Index = static_cast<int32>(Action);
        return Index < UE_ARRAY_COUNT(Moves) && Side.Points >= Moves[Index].Cost
            && (Action != ETactic::Focus || Side.Boost == 0);
    }

    bool FMatch::CanPlay(ETactic Action) const
    {
        return Stage == EStage::Live && Affordable(Player, Action);
    }

    bool FMatch::Play(ETactic Action)
    {
        if (!CanPlay(Action)) return false;
        Resolve(true, Action);
        return true;
    }

    bool FMatch::ReactTo(ETactic Action)
    {
        // Only an already committed attack can trigger a response.
        if (Action != ETactic::Attack || !Affordable(Bot, ETactic::Guard)) return false;
        const int32 Incoming = 3 + Player.Boost - Bot.Shield;
        if (Incoming <= 0) return false;
        const bool bThreat = Incoming >= Bot.Health || Player.Boost > 0;
        if (!bThreat && Bot.Points < 4 && Bot.Points != 1) return false;
        Resolve(false, ETactic::Guard);
        return true;
    }

    void FMatch::DecideAttack()
    {
        if (!Affordable(Bot, ETactic::Attack))
        {
            Notice = TEXT("对手保留余点");
            return;
        }
        const bool bCanFinish = 3 + Bot.Boost >= Player.Health + Player.Shield;
        if (!bCanFinish && Bot.Boost == 0 && Bot.Points >= 4 && Round < 2 && Elapsed == Interval)
            Resolve(false, ETactic::Focus);
        else
            Resolve(false, ETactic::Attack);
    }

    void FMatch::Resolve(bool bPlayer, ETactic Action)
    {
        FSide& Actor = bPlayer ? Player : Bot;
        FSide& Target = bPlayer ? Bot : Player;
        Actor.Points -= Moves[static_cast<int32>(Action)].Cost;
        const bool bBlocked = bPlayer && ReactTo(Action);
        const TCHAR* Who = bPlayer ? TEXT("你") : TEXT("对手");
        if (Action == ETactic::Guard)
        {
            Actor.Shield += 2;
            Notice = FString::Printf(TEXT("%s获得 2 点护盾"), Who);
        }
        else if (Action == ETactic::Focus)
        {
            Actor.Boost = 5;
            Notice = FString::Printf(TEXT("%s蓄力，下次进攻 +5"), Who);
        }
        else
        {
            const int32 Power = 3 + Actor.Boost;
            Actor.Boost = 0;
            const int32 Absorb = FMath::Min(Target.Shield, Power);
            Target.Shield -= Absorb;
            const int32 Loss = FMath::Min(Target.Health, Power - Absorb);
            Target.Health -= Loss;
            Notice = FString::Printf(TEXT("%s进攻%s，造成 %d 点伤害"), Who,
                bBlocked ? TEXT("，对手即时防御") : TEXT(""), Loss);
            if (Target.Health == 0) Finish();
        }
    }
}
