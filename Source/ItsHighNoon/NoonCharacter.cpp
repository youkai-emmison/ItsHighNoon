#include "NoonCharacter.h"

namespace Noon
{
    void FWheel::Roll(FRandomStream& Rng)
    {
        for (int32 I = 0; I < Count; ++I) Marks[I] = 7 + I;
        for (int32 I = Count - 1; I > 0; --I) Swap(Marks[I], Marks[Rng.RandRange(0, I)]);
        Selected = Rng.RandRange(0, Count - 1);
    }

    void FCharacter::Deal(FRandomStream& Rng)
    {
        Deck = FullDeck(Hero);
        for (ECard Card : Removed) Deck.RemoveSingle(Card);
        for (int32 I=Deck.Num()-1; I>0; --I) Swap(Deck[I],Deck[Rng.RandRange(0,I)]);
        Hand.Reset();
        Plan.Reset();
        Target=NullSlot=INDEX_NONE;
        Impact=EImpact::None;
        Reviving=Ultimate=false;
        Badges.RemoveAll([](ECard Id){return Id!=ECard::Roulette;});
        Points=Budget=Shield=Revealed=0;
        OnDeal(Rng);
        Wheel.Roll(Rng);
    }

    void FKingCharacter::OnDeal(FRandomStream& Rng)
    {
        Wind=Bombs=0;
        Reward=ECard::None;
        Rolls.Reset();
        for(int32 I=0; I<Deck.Num(); ++I) Rolls.Add(Rng.RandRange(1,20));
    }

    void FWitchCharacter::OnDeal(FRandomStream& Rng)
    {
        Dream=0;
        const int32 First=Deck.IndexOfByPredicate([](ECard Id){ return DreamGain(Id)>0; });
        if(First>=5) Swap(Deck[First],Deck[Rng.RandRange(0,4)]);
    }

    TArray<int32> FCharacter::OrderSlots() const
    {
        TArray<int32> Out;
        for (const auto& Step : Plan) Out.Add(Step.Slot);
        return Out;
    }
    int32 FCharacter::ThroughLastDraw() const
    {
        for(int32 I=Plan.Num()-1; I>=0; --I)
            if(Plan[I].DrawLocked()) return I+1;
        return 0;
    }

    int32 FKingCharacter::Fortune() const
    {
        const int32 Passive = Instinct ? FMath::Min(5, (Loss-InstinctStart)/7) : 0;
        return FMath::Min(15,FMath::Min(Loss/7,6)+3*Wind+Passive);
    }

    // Slots refer to the original shuffled deck. Replaying an edit never rerolls dice or draws.
    void FCharacter::Draft(const TArray<int32>& Slots, int32 OtherCount)
    {
        Plan.Reset();
        Hand.Reset();
        Points = Budget;
        Revealed=0;
        const int32 Initial=BeginDraft(OtherCount);
        int32 Cursor = 0;
        const auto Draw = [&](int32 Amount)
        {
            while (Amount-- > 0 && Cursor < Deck.Num()) Hand.Add(Cursor++);
        };
        Draw(Initial);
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
            const int32 BeforeDraw=Cursor;
            Draw(Prepare(A,OtherCount));
            A.Drawn=Cursor-BeforeDraw;
            Plan.Add(A);
        }
    }

    int32 FKingCharacter::BeginDraft(int32)
    {
        Wind=Reward==ECard::Straight ? 1 : 0;
        return 5+Wind;
    }

    int32 FKingCharacter::Prepare(FAction& A,int32)
    {
        const int32 Roll=Rolls[A.Slot];
        A.Lucky=A.HasLuckyEffect() && Roll<20 && Roll<=Cost(A.Id)+Fortune();
        if (A.Id==ECard::Straight) Wind=FMath::Min(3,Wind+1);
        return A.Id==ECard::Straight || (A.Id==ECard::Castle && A.Lucky) ? 1 : 0;
    }

    int32 FWitchCharacter::BeginDraft(int32 OtherCount)
    {
        Dream=0;
        Revealed=Ultimate ? OtherCount : 0;
        return 5;
    }

    int32 FWitchCharacter::Prepare(FAction& A,int32 OtherCount)
    {
        const int32 Gain=DreamGain(A.Id);
        if(Gain>0) Dream=FMath::Min(8,Dream+Gain+(Dream==0 && Lucid ? 1 : 0));
        if(!Ultimate) Revealed=FMath::Min(OtherCount,Dream/2);
        A.Known=Revealed;
        if(A.Id==ECard::Omen || (A.Id==ECard::Rem && Revealed>=1)) return 1;
        if(A.Id==ECard::Record) return Revealed>=1 ? 2 : 1;
        if(A.Id==ECard::Echo)
        {
            if(Revealed>=4) Points+=2;
            return Revealed>=2 ? 1 : 0;
        }
        return 0;
    }

    void FKingCharacter::UseUltimate(FRandomStream& Rng)
    {
        Ultimate=true;
        const int32 Roll=Rng.RandRange(1,100);
        Reward=Roll<=50 ? ECard::Straight : Roll<=95 ? ECard::Bomb : ECard::Joker;
        Joker=Reward==ECard::Joker;
        Bombs=Reward==ECard::Bomb ? 1 : 0;
        if(!Joker) Badges.Add(Reward);
    }

    int32 FKingCharacter::AdjustScore(ECard Id,int32 Score,int32 Round) const
    {
        if(Id==ECard::AllIn && Health<=3 && !Joker) return -1;
        if(Id==ECard::Straight) Score=68;
        if(Id==ECard::Bomb && Points>=8) Score=78;
        if(Id==ECard::Instinct && !Instinct && Round<2) Score=48;
        if(!Plan.IsEmpty() && Plan.Last().Id==ECard::Bomb && IsAttack(Id)) Score+=60;
        return Score;
    }

    int32 FWitchCharacter::AdjustScore(ECard Id,int32 Score,int32 Round) const
    {
        if(DreamGain(Id)>0 && Dream<8 && !Ultimate)
            Score=FMath::Max(Score,72+DreamGain(Id)-Cost(Id));
        if(Id==ECard::Lucid && !Lucid && Round<2) Score=52;
        return Score;
    }

    FString FKingCharacter::Status(bool HidePlan,bool Pending) const
    {
        FString Text=FString::Printf(TEXT("运势 +%d"),HidePlan ? Fortune()-Wind*3 : Fortune());
        if(Joker || Pending) Text+=TEXT("   Joker");
        if(Revived && !Pending) Text+=TEXT("   已复活");
        if(Bombs>0) Text+=TEXT("   ×2");
        return Text;
    }

    FString FWitchCharacter::Status(bool,bool) const
    {
        return FString::Printf(TEXT("解梦 %d/8"),Dream);
    }

    void FCharacter::Lose(int32 Amount)
    {
        const int32 Lost=FMath::Min(Amount,Health);
        Health-=Lost;
        Loss+=Lost;
        if(Health==0) OnDefeat();
    }

    void FKingCharacter::OnDefeat()
    {
        if(!Joker) return;
        Joker=false;
        Revived=Reviving=true;
        Health=7;
    }

    FHit FCharacter::Play(FAction A,FRandomStream& Rng)
    {
        if(A.Id==ECard::None || A.Cancelled || Spec(A.Id).Owner!=Hero) return {};
        FHit Hit=ResolveCard(A,Rng);
        if(Hit.Damage && Weak>0)
        {
            Hit.Damage/=2;
            --Weak;
            Badges.RemoveSingle(ECard::Roulette);
        }
        return Hit;
    }

    FHit FKingCharacter::ResolveCard(FAction A,FRandomStream& Rng)
    {
        FHit Hit;
        const int32 Factor=Bombs>0 ? 2 : 1;
        if(Bombs) Badges.RemoveSingle(ECard::Bomb);
        Bombs=0;
        const bool Luck=A.Lucky;
        switch (A.Id)
        {
            case ECard::KStrike: Hit.Damage=Luck ? 8 : 4; break;
            case ECard::Bluff: Hit.Damage=Luck ? 9 : 3; break;
            case ECard::Straight:
                Badges.Add(A.Id); // One deck copy plus at most one ultimate reward.
                break;
            case ECard::Bomb: Bombs=1; Badges.Add(A.Id); break;
            case ECard::AllIn: Lose(3); Hit.Damage=Luck ? 20 : 10; break;
            case ECard::Royal:
                Hit.Damage=Luck ? 36 : 18;
                if (Luck) Removed.AddUnique(A.Id);
                break;
            case ECard::Instinct:
                if (!Instinct) { Instinct=true; InstinctStart=Loss; }
                break;
            case ECard::Roulette:
                Hit.Damage=Luck ? 15 : Rng.RandRange(5,15);
                Hit.Weak=Luck;
                break;
            default: break;
        }
        Shield+=A.Guard()*Factor;
        Hit.Damage*=Factor;
        return Hit;
    }

    FHit FWitchCharacter::ResolveCard(FAction A,FRandomStream&)
    {
        FHit Hit;
        Shield+=A.Guard();
        switch(A.Id)
        {
            case ECard::WStrike: Hit.Damage=6; break;
            case ECard::Awake: Removed.AddUnique(A.Id); break;
            case ECard::Notes: Hit.Damage=A.Known>=2 ? 10 : 5; break;
            case ECard::Rem: Hit.Damage=6; break;
            case ECard::Echo: if (A.Known>=4) Removed.AddUnique(A.Id); break;
            case ECard::Lucid: Lucid=true; break;
            case ECard::WakeUp:
                Hit.Damage=A.Known>=4 ? 24 : 12;
                if (A.Known>=4) Removed.AddUnique(A.Id);
                break;
            default: break;
        }
        return Hit;
    }
}
