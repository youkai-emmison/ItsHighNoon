#include "NoonMatch.h"

namespace Noon
{
    void FWheel::Roll(FRandomStream& Rng)
    {
        for (int32 I = 0; I < Count; ++I) Marks[I] = 7 + I;
        for (int32 I = Count - 1; I > 0; --I) Swap(Marks[I], Marks[Rng.RandRange(0, I)]);
        Selected = Rng.RandRange(0, Count - 1);
    }

    void FSide::Init(EHero Who)
    {
        *this = FSide{};
        Hero = Who;
        Health = Life(Who);
    }

    void FSide::Deal(FRandomStream& Rng)
    {
        Deck = FullDeck(Hero);
        for (ECard Card : Removed) Deck.RemoveSingle(Card);
        for (int32 I=Deck.Num()-1; I>0; --I) Swap(Deck[I],Deck[Rng.RandRange(0,I)]);
        if (Hero==EHero::Witch)
        {
            const int32 First = Deck.IndexOfByPredicate([](ECard Id){ return DreamGain(Id)>0; });
            if (First>=5) Swap(Deck[First],Deck[Rng.RandRange(0,4)]);
        }
        Rolls.Reset();
        for (int32 I=0; I<Deck.Num(); ++I) Rolls.Add(Rng.RandRange(1,20));
        Hand.Reset();
        Plan.Reset();
        Target = NullSlot = INDEX_NONE;
        Ultimate = false;
        Reward = ECard::None;
        Points = Budget = Dream = Wind = Bombs = Shield = Revealed = 0;
        Wheel.Roll(Rng);
    }

    TArray<int32> FSide::OrderSlots() const
    {
        TArray<int32> Out;
        for (const auto& Step : Plan) Out.Add(Step.Slot);
        return Out;
    }
    int32 FSide::Fortune() const
    {
        const int32 Passive = Instinct ? FMath::Min(5, (Loss-InstinctStart)/7) : 0;
        return FMath::Min(15,FMath::Min(Loss/7,6)+3*Wind+Passive);
    }

    // Slots refer to the original shuffled deck. Replaying an edit never rerolls dice or draws.
    void FSide::Draft(const TArray<int32>& Slots, int32 OtherCount)
    {
        Plan.Reset();
        Hand.Reset();
        Points = Budget;
        Wind = Reward==ECard::Straight ? 1 : 0;
        Dream = 0;
        const bool bAll = Hero==EHero::Witch && Ultimate;
        Revealed = bAll ? OtherCount : 0;
        int32 Cursor = 0;
        const auto Draw = [&](int32 Amount)
        {
            while (Amount-- > 0 && Cursor < Deck.Num()) Hand.Add(Cursor++);
        };
        Draw(5 + (Reward==ECard::Straight ? 1 : 0));
        for (const int32 Slot : Slots)
        {
            if (!Hand.Contains(Slot)) continue;
            const ECard Id = Deck[Slot];
            if (Cost(Id)>Points) continue;
            Hand.RemoveSingle(Slot);
            Points -= Cost(Id);
            FAction A;
            A.Slot = Slot;
            A.Id = Id;
            if (Slot==NullSlot)
            {
                A.Cancelled=true;
                Plan.Add(A);
                continue;
            }
            if (Hero==EHero::King)
            {
                A.Lucky = Rolls[Slot] < 20 && Rolls[Slot] <= Cost(Id)+Fortune();
                if (Id==ECard::Straight) Wind=FMath::Min(3,Wind+1);
                if (Id==ECard::Straight || (Id==ECard::Castle && A.Lucky)) Draw(1);
            }
            else
            {
                const int32 Gain = DreamGain(Id);
                if (Gain>0) Dream=FMath::Min(8,Dream+Gain+(Dream==0 && Lucid ? 1 : 0));
                if (!bAll) Revealed = FMath::Min(OtherCount,Dream/2);
                A.Known = Revealed;
                if (Id==ECard::Omen || (Id==ECard::Rem && Revealed>=1)) Draw(1);
                if (Id==ECard::Record) Draw(Revealed>=1 ? 2 : 1);
                if (Id==ECard::Echo)
                {
                    if (Revealed>=2) Draw(1);
                    if (Revealed>=4) Points+=2;
                }
            }
            Plan.Add(A);
        }
    }

    void FMatch::Start(int32 Seed, EHero Human, EHero Rival)
    {
        *this = FMatch{};
        Rng.Initialize(Seed);
        Player.Init(Human);
        Bot.Init(Rival);
        BeginSpin();
    }

    void FMatch::BeginSpin()
    {
        Stage = EStage::Spin;
        Elapsed = 0;
        NextDecision = Interval;
        Beat = 0;
        bApplied = false;
        Notice.Reset();
        Player.Deal(Rng);
        Bot.Deal(Rng);
    }

    void FMatch::Reveal()
    {
        Stage = EStage::Planning;
        Elapsed = 0;
        Player.Budget = Player.Wheel.Value()*Multiplier();
        Bot.Budget = Bot.Wheel.Value()*Multiplier();
        Player.Draft({},0);
        Bot.Draft({},0);
        if (Round==3 && Bot.Hero==EHero::King) Activate(Bot);
        Decide();
    }

    void FMatch::Finish()
    {
        Stage = EStage::Finished;
        Outcome = Player.Health==Bot.Health ? EOutcome::Draw :
            (Player.Health>Bot.Health ? EOutcome::Win : EOutcome::Loss);
        Notice = FMath::Min(Player.Health,Bot.Health)==0
            ? TEXT("生命归零") : TEXT("四轮结束，按剩余生命结算");
    }

    bool FMatch::Edit(int32 Slot, int32 From, int32 To)
    {
        if (Stage!=EStage::Planning) return false;
        auto Next=Player.OrderSlots();
        if ((From!=INDEX_NONE && From<Bot.Revealed) || (To!=INDEX_NONE && To<Bot.Revealed))
        {
            Notice=TEXT("对手已揭示的序列不能修改");
            return false;
        }
        if (From!=INDEX_NONE)
        {
            if (!Next.IsValidIndex(From)) return false;
            Slot=Next[From];
            Next.RemoveAt(From);
        }
        else if (!Player.Hand.Contains(Slot) || To==INDEX_NONE) return false;
        if (To!=INDEX_NONE)
        {
            if (To<0 || To>Next.Num()) return false;
            Next.Insert(Slot,To);
        }
        FSide Trial=Player;
        Trial.Draft(Next,Bot.Plan.Num());
        if (To!=INDEX_NONE && Trial.OrderSlots()!=Next)
        {
            Notice=TEXT("点数不足或此处尚未抽到这张牌");
            return false;
        }
        Notice=Trial.Plan.Num()<Next.Num() ? TEXT("已退回受影响的后续牌") : TEXT("");
        Player=MoveTemp(Trial);
        return true;
    }

    void FMatch::ClearPlan()
    {
        if (Stage!=EStage::Planning) return;
        auto Keep=Player.OrderSlots();
        Keep.SetNum(Bot.Revealed);
        Player.Draft(Keep,Bot.Plan.Num());
        Notice=Bot.Revealed ? TEXT("已保留对手揭示的牌") : TEXT("");
    }

    void FMatch::Activate(FSide& Side)
    {
        if (Stage!=EStage::Planning || Round!=3 || Side.Ultimate) return;
        Side.Ultimate=true;
        if (Side.Hero==EHero::King)
        {
            const int32 Roll=Rng.RandRange(1,100);
            Side.Reward=Roll<=50 ? ECard::Straight : Roll<=95 ? ECard::Bomb : ECard::Joker;
            Side.Joker=Side.Reward==ECard::Joker;
            Side.Bombs=Side.Reward==ECard::Bomb ? 1 : 0;
        }
        Side.Draft(Side.OrderSlots(),&Side==&Player ? Bot.Plan.Num() : Player.Plan.Num());
        Notice.Reset();
    }

    void FMatch::Choose(int32 Index)
    {
        if (Stage==EStage::Planning && Player.Ultimate && Player.Hero==EHero::Witch &&
            Index>=0 && Index<3 && Bot.Plan.IsValidIndex(Index)) Player.Target=Index;
    }
    void FMatch::Decide()
    {
        // Keep the revealed prefix, including any earlier draws that produced its cards.
        auto Chosen=Bot.OrderSlots();
        int32 Keep=Player.Revealed;
        if (Bot.Revealed>0)
        {
            for (int32 I=0; I<Bot.Plan.Num(); ++I)
            {
                if (Bot.Plan[I].Known>=Bot.Revealed) { Keep=FMath::Max(Keep,I+1); break; }
            }
        }
        Chosen.SetNum(FMath::Min(Chosen.Num(),Keep));
        Bot.Draft(Chosen,Player.Plan.Num());
        while (!Bot.Hand.IsEmpty())
        {
            int32 Pick=INDEX_NONE, Best=-1;
            const int32 Pos=Chosen.Num();
            const bool CanSee=Bot.Hero==EHero::King || Pos<Bot.Revealed;
            const bool Incoming=CanSee && Player.Plan.IsValidIndex(Pos) && IsAttack(Player.Plan[Pos].Id);
            for (int32 Slot : Bot.Hand)
            {
                const ECard Id=Bot.Deck[Slot];
                const int32 Cost=Bot.Cost(Id);
                if (Cost>Bot.Points) continue;
                const bool Guard=Id==ECard::KGuard || Id==ECard::WGuard || Id==ECard::Castle ||
                    Id==ECard::Nap || (Id==ECard::Meditation && Bot.Revealed>0);
                int32 Score=10;
                if (Guard) Score=Incoming ? 90 : 22;
                if (IsAttack(Id)) Score=50+Cost+(Round>=2 ? 25 : 0);
                if (DreamGain(Id)>0 && Bot.Dream<8 && !Bot.Ultimate)
                    Score=FMath::Max(Score,72+DreamGain(Id)-Cost);
                if (Id==ECard::Straight) Score=68;
                if (Id==ECard::Bomb && Bot.Points>=8) Score=78;
                if (Id==ECard::Lucid && !Bot.Lucid && Round<2) Score=52;
                if (Id==ECard::Instinct && !Bot.Instinct && Round<2) Score=48;
                if (!Chosen.IsEmpty() && Bot.Deck[Chosen.Last()]==ECard::Bomb && IsAttack(Id)) Score+=60;
                if (Id==ECard::AllIn && Bot.Health<=3 && !Bot.Joker) continue;
                if (Score>Best) { Best=Score; Pick=Slot; }
            }
            if (Pick==INDEX_NONE) break;
            Chosen.Add(Pick);
            Bot.Draft(Chosen,Player.Plan.Num());
        }
        Player.Draft(Player.OrderSlots(),Bot.Plan.Num());
    }

    static int32 Priority(ECard Id)
    {
        if (IsAttack(Id)) return 3;
        if (Id==ECard::KGuard || Id==ECard::WGuard || Id==ECard::Castle) return 1;
        return 2;
    }

    static int32 BestTarget(const FSide& Enemy)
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
        const auto& Actions=bPlayer ? Player.Plan : Bot.Plan;
        return Actions.IsValidIndex(Beat) ? Actions[Beat] : FAction{};
    }
    void FMatch::Lock()
    {
        if (Stage!=EStage::Planning) return;
        Decide();
        if (Round==3 && Bot.Hero==EHero::Witch)
        {
            Activate(Bot);
            Bot.Target=BestTarget(Player);
        }
        const auto Suppress=[](const FSide& Caster,FSide& Enemy)
        {
            if (Caster.Hero!=EHero::Witch || !Caster.Ultimate || Caster.Target==INDEX_NONE) return;
            int32 I=Caster.Target;
            while (Enemy.Plan.IsValidIndex(I) && Enemy.Plan[I].Cancelled) ++I;
            if (Enemy.Plan.IsValidIndex(I)) Enemy.NullSlot=Enemy.Plan[I].Slot;
        };
        Suppress(Player,Bot);
        Suppress(Bot,Player);
        // Re-evaluate both lists until removing dependent cards no longer changes their lengths.
        for (;;)
        {
            const int32 Before = Player.Plan.Num()+Bot.Plan.Num();
            Player.Draft(Player.OrderSlots(),Bot.Plan.Num());
            Bot.Draft(Bot.OrderSlots(),Player.Plan.Num());
            if (Player.Plan.Num()+Bot.Plan.Num()==Before) break;
        }
        Stage=EStage::Playback;
        Beat=0;
        bApplied=false;
        Elapsed=0;
        Notice.Reset();
    }
    static void Lose(FSide& Side, int32 Amount)
    {
        const int32 Loss=FMath::Min(Amount,Side.Health);
        Side.Health-=Loss;
        Side.Loss+=Loss;
        if (Side.Health==0 && Side.Joker)
        {
            Side.Joker=false;
            Side.Revived=true;
            Side.Health=7;
        }
    }

    struct FHit
    {
        int32 Damage=0;
        bool Weak=false;
    };

    static FHit Apply(FSide& Side, FAction A, FRandomStream& Rng)
    {
        FHit Hit;
        if (A.Id==ECard::None || A.Cancelled) return Hit;
        int32 Block=0;
        const int32 Factor=Side.Bombs>0 ? 2 : 1;
        Side.Bombs=0;
        const bool Luck=A.Lucky;
        switch (A.Id)
        {
            case ECard::KStrike: Hit.Damage=Luck ? 8 : 4; break;
            case ECard::KGuard: Block=Luck ? 5 : 3; break;
            case ECard::Bluff: Hit.Damage=Luck ? 9 : 3; break;
            case ECard::Bomb: Side.Bombs=1; break;
            case ECard::AllIn: Lose(Side,3); Hit.Damage=Luck ? 20 : 10; break;
            case ECard::Royal:
                Hit.Damage=Luck ? 36 : 18;
                if (Luck) Side.Removed.AddUnique(A.Id);
                break;
            case ECard::Instinct:
                if (!Side.Instinct) { Side.Instinct=true; Side.InstinctStart=Side.Loss; }
                break;
            case ECard::Castle: Block=Luck ? 8 : 4; break;
            case ECard::Roulette:
                Hit.Damage=Luck ? 15 : Rng.RandRange(5,15);
                Hit.Weak=Luck;
                break;
            case ECard::WStrike: Hit.Damage=6; break;
            case ECard::WGuard: Block=5; break;
            case ECard::Meditation: Block=A.Known>=1 ? 3 : 0; break;
            case ECard::Awake: Side.Removed.AddUnique(A.Id); break;
            case ECard::Notes: Hit.Damage=A.Known>=2 ? 10 : 5; break;
            case ECard::Nap: Block=A.Known>=1 ? 4 : 2; break;
            case ECard::Rem: Hit.Damage=6; break;
            case ECard::Echo: if (A.Known>=4) Side.Removed.AddUnique(A.Id); break;
            case ECard::Lucid: Side.Lucid=true; break;
            case ECard::WakeUp:
                Hit.Damage=A.Known>=4 ? 24 : 12;
                if (A.Known>=4) Side.Removed.AddUnique(A.Id);
                break;
            default: break; // Other preparation-only operations were resolved by Draft.
        }
        Side.Shield+=Block*Factor;
        Hit.Damage*=Factor;
        if (Hit.Damage && Side.Weak>0) { Hit.Damage/=2; --Side.Weak; }
        return Hit;
    }

    void FMatch::Resolve()
    {
        const int32 PrevPlayer=Player.Loss, PrevBot=Bot.Loss;
        const auto HumanHit=Apply(Player,Current(true),Rng);
        const auto BotHit=Apply(Bot,Current(false),Rng);
        const auto Impact=[](FSide& Defender, FHit Hit)
        {
            const int32 Block=FMath::Min(Defender.Shield,Hit.Damage);
            Defender.Shield-=Block;
            Lose(Defender,Hit.Damage-Block);
            if (Hit.Weak) ++Defender.Weak;
        };
        Impact(Player,BotHit);
        Impact(Bot,HumanHit);
        LostPlayer=Player.Loss-PrevPlayer;
        LostBot=Bot.Loss-PrevBot;
        bApplied=true;
        if (Player.Health==0 || Bot.Health==0) Finish();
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
