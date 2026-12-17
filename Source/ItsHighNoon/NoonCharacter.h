#pragma once

#include "NoonCards.h"
#include <variant>

namespace Noon
{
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
        int32 Drawn = 0;
        // Lock by printed ability even if its condition fails or the deck is empty.
        bool DrawLocked() const { return HasDrawEffect(Id); }
        bool Strikes() const { return !Cancelled && IsAttack(Id); }
        bool HasLuckyEffect() const
        {
            return Id==ECard::KStrike || Id==ECard::KGuard ||
                Id==ECard::Bluff || Id==ECard::AllIn || Id==ECard::Royal ||
                Id==ECard::Castle || Id==ECard::Roulette;
        }
        bool Jackpot() const { return Lucky && !Cancelled && HasLuckyEffect(); }
        int32 Guard() const
        {
            if (Cancelled) return 0;
            switch (Id)
            {
                case ECard::KGuard: return Lucky ? 5 : 3;
                case ECard::Castle: return Lucky ? 8 : 4;
                case ECard::WGuard: return 5;
                case ECard::Meditation: return Known>=1 ? 3 : 0;
                case ECard::Nap: return Known>=1 ? 4 : 2;
                default: return 0;
            }
        }
    };

    enum class EImpact : uint8 { None, Exposed, Guarded };

    struct FHit
    {
        int32 Damage=0;
        bool Weak=false;
    };

    // Gameplay objects are values owned by one match, not actors or shared class defaults.
    struct FCharacter
    {
        virtual ~FCharacter() = default;
        EHero Hero;
        ECard Skill;
        int32 MaxHealth, Health;
        int32 Points=0, Budget=0, Shield=0, Weak=0, Loss=0;
        FWheel Wheel;
        EImpact Impact=EImpact::None;
        TArray<ECard> Badges;
        TArray<ECard> Deck, Removed;
        TArray<int32> Hand;
        TArray<FAction> Plan;
        int32 NullSlot=INDEX_NONE, Revealed=0, Target=INDEX_NONE;
        bool Ultimate=false, Reviving=false;

        virtual int32 Cost(ECard Id) const { return Spec(Id).Cost; }
        virtual ECard Prize() const { return ECard::None; }
        virtual void UseUltimate(FRandomStream& Rng) = 0;
        virtual int32 AdjustScore(ECard Id,int32 Score,int32 Round) const = 0;
        virtual FString Status(bool HidePlan,bool Pending) const = 0;
        void Deal(FRandomStream& Rng);
        TArray<int32> OrderSlots() const;
        int32 ThroughLastDraw() const;
        void Draft(const TArray<int32>& Slots,int32 OtherCount);
        void Lose(int32 Amount);
        FHit Play(FAction Action,FRandomStream& Rng);

    protected:
        FCharacter(EHero Who,ECard Ability) : Hero(Who),Skill(Ability),MaxHealth(Life(Who)),Health(MaxHealth) {}
        virtual void OnDeal(FRandomStream& Rng) = 0;
        virtual int32 BeginDraft(int32 OtherCount) = 0;
        virtual int32 Prepare(FAction& Action,int32 OtherCount) = 0;
        virtual FHit ResolveCard(FAction Action,FRandomStream& Rng) = 0;
        virtual void OnDefeat() {}
    };

    struct FKingCharacter final : FCharacter
    {
        FKingCharacter() : FCharacter(EHero::King,ECard::Abyss) {}
        TArray<int32> Rolls;
        int32 Wind=0, Bombs=0, InstinctStart=0;
        bool Instinct=false, Joker=false, Revived=false;
        ECard Reward=ECard::None;
        int32 Fortune() const;
        int32 Cost(ECard Id) const override { return Revived ? 12 : Spec(Id).Cost; }
        ECard Prize() const override { return Reward; }
        void UseUltimate(FRandomStream& Rng) override;
        int32 AdjustScore(ECard Id,int32 Score,int32 Round) const override;
        FString Status(bool HidePlan,bool Pending) const override;

    private:
        void OnDeal(FRandomStream& Rng) override;
        int32 BeginDraft(int32 OtherCount) override;
        int32 Prepare(FAction& Action,int32 OtherCount) override;
        FHit ResolveCard(FAction Action,FRandomStream& Rng) override;
        void OnDefeat() override;
    };

    struct FWitchCharacter final : FCharacter
    {
        FWitchCharacter() : FCharacter(EHero::Witch,ECard::Sleep) {}
        int32 Dream=0;
        bool Lucid=false;
        void UseUltimate(FRandomStream&) override { Ultimate=true; }
        int32 AdjustScore(ECard Id,int32 Score,int32 Round) const override;
        FString Status(bool HidePlan,bool Pending) const override;

    private:
        void OnDeal(FRandomStream& Rng) override;
        int32 BeginDraft(int32 OtherCount) override;
        int32 Prepare(FAction& Action,int32 OtherCount) override;
        FHit ResolveCard(FAction Action,FRandomStream& Rng) override;
    };

    // Copying a draft or a whole match preserves the concrete class and its own passive state.
    class FCharacterSlot
    {
        std::variant<FKingCharacter,FWitchCharacter> Instance;
    public:
        void Init(EHero Who)
        {
            switch(Who)
            {
                case EHero::King: Instance.emplace<FKingCharacter>(); break;
                case EHero::Witch: Instance.emplace<FWitchCharacter>(); break;
                default: checkNoEntry();
            }
        }
        FCharacter& Get() { return std::visit([](auto& Hero)->FCharacter& {return Hero;},Instance); }
        const FCharacter& Get() const { return std::visit([](const auto& Hero)->const FCharacter& {return Hero;},Instance); }
    };
}
