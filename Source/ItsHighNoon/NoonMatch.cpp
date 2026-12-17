#include "NoonMatch.h"

namespace Noon
{
    void FMatch::Start(int32 Seed, EHero Human, EHero Rival)
    {
        *this = FMatch{};
        Rng.Initialize(Seed);
        VisualSeed = Seed;
        HumanSlot.Init(Human);
        RivalSlot.Init(Rival);
        BeginSpin();
    }

    void FMatch::BeginSpin()
    {
        Stage = EStage::Spin;
        Elapsed = 0;
        NextDecision = Interval;
        Beat = 0;
        bBotTurn = false;
        bApplied = false;
        Notice.Reset();
        Player().Deal(Rng);
        Bot().Deal(Rng);
    }

    void FMatch::Reveal()
    {
        Stage = EStage::Planning;
        Elapsed = 0;
        Player().Budget = Player().Wheel.Value()*Multiplier();
        Bot().Budget = Bot().Wheel.Value()*Multiplier();
        Player().Draft({},0);
        Bot().Draft({},0);
        if (Round==3 && Bot().Hero==EHero::King) Activate(Bot());
        Decide();
    }

    void FMatch::Finish()
    {
        Stage = EStage::Finished;
        Outcome = Player().Health==Bot().Health ? EOutcome::Draw :
            (Player().Health>Bot().Health ? EOutcome::Win : EOutcome::Loss);
        Notice = FMath::Min(Player().Health,Bot().Health)==0
            ? TEXT("生命归零") : TEXT("四轮结束，按剩余生命结算");
    }

    bool FMatch::Edit(int32 Slot, int32 From, int32 To)
    {
        if (Stage!=EStage::Planning) return false;
        auto Next=Player().OrderSlots();
        if ((From!=INDEX_NONE && From<Bot().Revealed) || (To!=INDEX_NONE && To<Bot().Revealed))
        {
            Notice=TEXT("对手已揭示的序列不能修改");
            return false;
        }
        if (From!=INDEX_NONE)
        {
            if (!Next.IsValidIndex(From)) return false;
            if (Player().Plan[From].DrawLocked())
            {
                Notice=TEXT("抽牌已锁定，不能撤回或移动");
                return false;
            }
            Slot=Next[From];
            Next.RemoveAt(From);
        }
        else if (!Player().Hand.Contains(Slot) || To==INDEX_NONE) return false;
        if (To!=INDEX_NONE)
        {
            if (To<0 || To>Next.Num()) return false;
            Next.Insert(Slot,To);
        }
        auto Candidate=HumanSlot;
        auto& Trial=Candidate.Get();
        Trial.Draft(Next,Bot().Plan.Num());
        // Check the reconstructed plan, since a legal-looking change can invalidate a later draw.
        for(int32 I=0; I<Player().Plan.Num(); ++I)
        {
            const auto& Before=Player().Plan[I];
            if(!Before.DrawLocked()) continue;
            if(!Trial.Plan.IsValidIndex(I) || Trial.Plan[I].Slot!=Before.Slot ||
               Trial.Plan[I].Drawn<Before.Drawn)
            {
                Notice=FString::Printf(TEXT("第 %d 张抽牌卡已锁定，不能移位或失效"),I+1);
                return false;
            }
        }
        if (To!=INDEX_NONE && Trial.OrderSlots()!=Next)
        {
            Notice=TEXT("点数不足或此处尚未抽到这张牌");
            return false;
        }
        Notice=Trial.Plan.Num()<Next.Num() ? TEXT("已退回受影响的后续牌") : TEXT("");
        HumanSlot=MoveTemp(Candidate);
        return true;
    }

    void FMatch::ClearPlan()
    {
        if (Stage!=EStage::Planning) return;
        auto Keep=Player().OrderSlots();
        const int32 CountToKeep=KeepOnClear();
        Keep.SetNum(CountToKeep);
        Player().Draft(Keep,Bot().Plan.Num());
        Notice=CountToKeep ? TEXT("已保留锁定位置及之前的牌") : TEXT("");
    }

    void FMatch::Activate(FCharacter& Side)
    {
        if (Stage!=EStage::Planning || Round!=3 || Side.Ultimate) return;
        Side.UseUltimate(Rng);
        if(&Side==&Player() && LocalUltimate()==ECard::Abyss) WheelRemaining=WheelSeconds;
        Side.Draft(Side.OrderSlots(),&Side==&Player() ? Bot().Plan.Num() : Player().Plan.Num());
        Notice.Reset();
    }

    void FMatch::Choose(int32 Index)
    {
        if (Stage==EStage::Planning && Player().Ultimate && Player().Hero==EHero::Witch &&
            Index>=0 && Index<3 && Bot().Plan.IsValidIndex(Index)) Player().Target=Index;
    }
    void FMatch::Decide()
    {
        // Keep the revealed prefix, including any earlier draws that produced its cards.
        auto Chosen=Bot().OrderSlots();
        int32 Keep=FMath::Max(Player().Revealed,Bot().ThroughLastDraw());
        if (Bot().Revealed>0)
        {
            for (int32 I=0; I<Bot().Plan.Num(); ++I)
            {
                if (Bot().Plan[I].Known>=Bot().Revealed) { Keep=FMath::Max(Keep,I+1); break; }
            }
        }
        Chosen.SetNum(FMath::Min(Chosen.Num(),Keep));
        Bot().Draft(Chosen,Player().Plan.Num());
        while (!Bot().Hand.IsEmpty())
        {
            int32 Pick=INDEX_NONE, Best=-1;
            const int32 Pos=Chosen.Num();
            // A guard at this position can only catch the player's NEXT card.
            const int32 Next=Pos+1;
            const bool CanSee=Bot().Hero==EHero::King || Next<Bot().Revealed;
            const bool Incoming=CanSee && Player().Plan.IsValidIndex(Next) && Player().Plan[Next].Strikes();
            for (int32 Slot : Bot().Hand)
            {
                const ECard Id=Bot().Deck[Slot];
                const int32 Cost=Bot().Cost(Id);
                if (Cost>Bot().Points) continue;
                const bool Guard=Id==ECard::KGuard || Id==ECard::WGuard || Id==ECard::Castle ||
                    Id==ECard::Nap || (Id==ECard::Meditation && Bot().Revealed>0);
                int32 Score=10;
                if (Guard) Score=Incoming ? 90 : 22;
                if (IsAttack(Id)) Score=50+Cost+(Round>=2 ? 25 : 0);
                Score=Bot().AdjustScore(Id,Score,Round);
                if (Score>Best) { Best=Score; Pick=Slot; }
            }
            if (Pick==INDEX_NONE) break;
            Chosen.Add(Pick);
            Bot().Draft(Chosen,Player().Plan.Num());
        }
        Player().Draft(Player().OrderSlots(),Bot().Plan.Num());
    }

    static int32 Priority(ECard Id)
    {
        if (IsAttack(Id)) return 3;
        if (Id==ECard::KGuard || Id==ECard::WGuard || Id==ECard::Castle) return 1;
        return 2;
    }

    static int32 BestTarget(const FCharacter& Enemy)
    {
        int32 Pick=INDEX_NONE;
        for (int32 I=0; I<FMath::Min(3,Enemy.Plan.Num()); ++I)
        {
            if (Enemy.Plan[I].Cancelled) continue;
            if (Pick==INDEX_NONE || Priority(Enemy.Plan[I].Id)>Priority(Enemy.Plan[Pick].Id)) Pick=I;
        }
        return Pick;
    }

    FAction FMatch::Current(bool bPlayer) const
    {
        if(bPlayer==bBotTurn) return {};
        const auto& Actions=bPlayer ? Player().Plan : Bot().Plan;
        return Actions.IsValidIndex(Beat) ? Actions[Beat] : FAction{};
    }
    void FMatch::Lock()
    {
        if (Stage!=EStage::Planning) return;
        Decide();
        if (Round==3 && Bot().Hero==EHero::Witch)
        {
            Activate(Bot());
            Bot().Target=BestTarget(Player());
        }
        const auto Suppress=[](const FCharacter& Caster,FCharacter& Enemy)
        {
            if (Caster.Hero!=EHero::Witch || !Caster.Ultimate || Caster.Target==INDEX_NONE) return;
            int32 I=Caster.Target;
            while (Enemy.Plan.IsValidIndex(I) && Enemy.Plan[I].Cancelled) ++I;
            if (Enemy.Plan.IsValidIndex(I)) Enemy.NullSlot=Enemy.Plan[I].Slot;
        };
        Suppress(Player(),Bot());
        Suppress(Bot(),Player());
        // Re-evaluate both lists until removing dependent cards no longer changes their lengths.
        for (;;)
        {
            const int32 Before = Player().Plan.Num()+Bot().Plan.Num();
            Player().Draft(Player().OrderSlots(),Bot().Plan.Num());
            Bot().Draft(Bot().OrderSlots(),Player().Plan.Num());
            if (Player().Plan.Num()+Bot().Plan.Num()==Before) break;
        }
        Stage=EStage::Playback;
        Beat=0;
        bBotTurn=false;
        WheelRemaining=0;
        if(ActionTotal()==0)
        {
            if(Round==PhaseCount-1) Finish();
            else { ++Round; BeginSpin(); }
            return;
        }
        BeginBeat();
        Notice.Reset();
    }
    void FMatch::BeginBeat()
    {
        if(!Player().Plan.IsValidIndex(Beat)) bBotTurn=true;
        bApplied=false;
        Player().Impact=Bot().Impact=EImpact::None;
        Player().Reviving=Bot().Reviving=false;
        Elapsed=(Current(true).Jackpot() || Current(false).Jackpot()) ? -LuckSeconds : 0.;
    }

    void FMatch::Resolve()
    {
        const int32 PrevPlayer=Player().Loss, PrevBot=Bot().Loss;
        FCharacter& Attacker=bBotTurn?Bot():Player();
        FCharacter& Defender=bBotTurn?Player():Bot();
        const FHit Hit=Attacker.Play(Current(!bBotTurn),Rng);
        if (Attacker.Health>0 && Hit.Damage>0)
        {
            Defender.Impact=Defender.Shield>0 ? EImpact::Guarded : EImpact::Exposed;
            const int32 Block=FMath::Min(Defender.Shield,Hit.Damage);
            Defender.Shield-=Block;
            Defender.Lose(Hit.Damage-Block);
            if (Hit.Weak) { ++Defender.Weak; Defender.Badges.Add(ECard::Roulette); }
        }
        LostPlayer=Player().Loss-PrevPlayer;
        LostBot=Bot().Loss-PrevBot;
        bApplied=true;
    }
    void FMatch::Advance(double Seconds)
    {
        if(WheelRemaining>0)
        {
            const double Pause=FMath::Min(WheelRemaining,Seconds);
            WheelRemaining-=Pause;
            Seconds-=Pause;
        }
        if(LocalUltimate()==ECard::Abyss) GoldTime+=Seconds;
        while (Seconds > 0 && Stage != EStage::Ready && Stage != EStage::Finished)
        {
            const double Boundary = Stage == EStage::Spin ? SpinSeconds :
                Stage == EStage::Planning ? FMath::Min(NextDecision, RoundSeconds) :
                (bApplied ? Duration() : ImpactTime);
            // Assign exact boundaries, including when crossing zero from the luck intro.
            const double Remaining=Boundary-Elapsed;
            if(Seconds<Remaining) { Elapsed+=Seconds; return; }
            Elapsed=Boundary;
            Seconds-=Remaining;
            if (Stage == EStage::Spin) Reveal();
            else if (Stage == EStage::Planning)
            {
                if (Elapsed >= RoundSeconds) Lock();
                else { Decide(); NextDecision += Interval; }
            }
            else if (!bApplied) Resolve();
            // Finish the lethal hit's animation, never play another card.
            else if (Player().Health==0 || Bot().Health==0) Finish();
            else if (!bBotTurn && Bot().Plan.IsValidIndex(Beat))
            {
                bBotTurn=true;
                BeginBeat();
            }
            else if (Beat + 1 < Count())
            {
                ++Beat;
                bBotTurn=false;
                BeginBeat();
            }
            else if (Round == PhaseCount - 1) Finish();
            else { ++Round; BeginSpin(); }
        }
    }
}
