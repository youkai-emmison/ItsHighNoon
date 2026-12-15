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
        Plan.Reset();
        Opponent.Reset();
        Beat = 0;
        bApplied = false;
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
        Stage = EStage::Planning;
        Elapsed = 0;
        Player.Points = Player.Wheel.Value() * Multiplier();
        Bot.Points = Bot.Wheel.Value() * Multiplier();
        Decide();
    }

    void FMatch::Finish()
    {
        Stage = EStage::Finished;
        Outcome = Player.Health == Bot.Health ? EOutcome::Draw :
            (Player.Health > Bot.Health ? EOutcome::Win : EOutcome::Loss);
        Notice = FMath::Min(Player.Health, Bot.Health) == 0
            ? TEXT("生命归零") : TEXT("四轮结束，按剩余生命结算");
    }

    bool FMatch::Edit(ETactic Action, int32 From, int32 To)
    {
        if (Stage != EStage::Planning || (From != INDEX_NONE && !Plan.IsValidIndex(From))) return false;
        TArray<ETactic> Next = Plan;
        int32 Balance = Player.Points;
        if (From != INDEX_NONE)
        {
            Action = Next[From];
            Next.RemoveAt(From);
            Balance += Moves[int32(Action)].Cost;
        }
        if (To != INDEX_NONE)
        {
            if (To < 0 || To > Next.Num() || int32(Action) >= UE_ARRAY_COUNT(Moves)) return false;
            Balance -= Moves[int32(Action)].Cost;
            if (Balance < 0)
            {
                Notice = TEXT("点数不足");
                return false;
            }
            Next.Insert(Action, To);
        }
        else if (From == INDEX_NONE) return false;
        // Validate the resulting sequence atomically. No partial refunds on invalid moves.
        bool bFocused = Player.Boost > 0;
        for (ETactic Card : Next)
        {
            if (Card == ETactic::Focus && bFocused)
            {
                Notice = TEXT("蓄力不能叠加，请先安排进攻");
                return false;
            }
            if (Card == ETactic::Focus) bFocused = true;
            if (Card == ETactic::Attack) bFocused = false;
        }
        Plan = MoveTemp(Next);
        Player.Points = Balance;
        Notice.Reset();
        return true;
    }

    void FMatch::ClearPlan()
    {
        if (Stage != EStage::Planning) return;
        for (ETactic Card : Plan) Player.Points += Moves[int32(Card)].Cost;
        Plan.Reset();
        Notice.Reset();
    }

    // Rebuild a complete draft from the available budget, never resolving a card in this pass.
    void FMatch::Decide()
    {
        Opponent.Reset();
        int32 Budget = Bot.Points;
        bool bCharged = Bot.Boost > 0;
        bool bEnemyCharged = Player.Boost > 0;
        while (Budget > 0)
        {
            const int32 I = Opponent.Num();
            const ETactic Incoming = Plan.IsValidIndex(I) ? Plan[I] : ETactic::Wait;
            const bool bDefend = Incoming == ETactic::Attack && (bEnemyCharged || Bot.Health <= 3 || I % 3 == 0);
            ETactic Card = ETactic::Attack;
            if (bDefend || Budget == 1) Card = ETactic::Guard;
            else if (Round < 2 && Budget >= 4 && !bCharged && I <= 1 && Player.Health > 3) Card = ETactic::Focus;
            Opponent.Add(Card);
            Budget -= Moves[int32(Card)].Cost;
            if (Card == ETactic::Focus) bCharged = true;
            if (Card == ETactic::Attack) bCharged = false;
            if (Incoming == ETactic::Focus) bEnemyCharged = true;
            if (Incoming == ETactic::Attack) bEnemyCharged = false;
        }
    }

    void FMatch::Lock()
    {
        if (Stage != EStage::Planning) return;
        // The same final planning pass runs on early submission and timeout.
        Decide();
        for (ETactic Card : Opponent) Bot.Points -= Moves[int32(Card)].Cost;
        Stage = EStage::Playback;
        Beat = 0;
        bApplied = false;
        Elapsed = 0;
        Notice.Reset();
    }

    ETactic FMatch::Current(bool bPlayer) const
    {
        const auto& Cards = bPlayer ? Plan : Opponent;
        return Cards.IsValidIndex(Beat) ? Cards[Beat] : ETactic::Wait;
    }

    void FMatch::Resolve()
    {
        // Same-index pairs: apply utility first, then settle both attacks before checking deaths.
        const auto Prepare = [](FSide& Side, ETactic Card)
        {
            if (Card == ETactic::Guard) Side.Shield += 2;
            if (Card == ETactic::Focus) Side.Boost = 5;
        };
        const auto Damage = [](FSide& Actor, FSide& Target, ETactic Card)
        {
            if (Card != ETactic::Attack) return 0;
            const int32 Power = 3 + Actor.Boost;
            Actor.Boost = 0;
            const int32 Absorb = FMath::Min(Target.Shield, Power);
            Target.Shield -= Absorb;
            const int32 Loss = FMath::Min(Target.Health, Power - Absorb);
            Target.Health -= Loss;
            return Loss;
        };
        Prepare(Player, Current(true));
        Prepare(Bot, Current(false));
        LostBot = Damage(Player, Bot, Current(true));
        LostPlayer = Damage(Bot, Player, Current(false));
        bApplied = true;
        if (Player.Health == 0 || Bot.Health == 0) Finish();
    }

    void FMatch::Advance(double Seconds)
    {
        while (Seconds > 0 && Stage != EStage::Ready && Stage != EStage::Finished)
        {
            const double Boundary = Stage == EStage::Spin ? SpinSeconds :
                Stage == EStage::Planning ? FMath::Min(NextDecision, RoundSeconds) :
                (bApplied ? BeatSeconds : ImpactTime);
            const double Step = FMath::Min(Seconds, Boundary - Elapsed);
            Elapsed += Step;
            Seconds -= Step;
            if (Elapsed < Boundary) return;
            if (Stage == EStage::Spin) Reveal();
            else if (Stage == EStage::Planning)
            {
                if (Elapsed >= RoundSeconds) Lock();
                else { Decide(); NextDecision += Interval; }
            }
            else if (!bApplied) Resolve();
            else if (Beat + 1 < Count())
            {
                ++Beat;
                Elapsed = 0;
                bApplied = false;
            }
            else if (Round == PhaseCount - 1) Finish();
            else { ++Round; BeginSpin(); }
        }
    }
}
