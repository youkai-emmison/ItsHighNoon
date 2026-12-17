#pragma once
#include "CoreMinimal.h"

namespace Noon
{
    enum class EHero : uint8 { King, Witch };
    enum class ECard : uint8
    {
        KStrike, KGuard, Straight, Bomb, Bluff,
        AllIn, Royal, Instinct, Castle, Roulette, Abyss, Joker,
        WStrike, WGuard, Meditation, Omen, Awake,
        Notes, Nap, Record, Rem, Echo, Lucid, WakeUp, Sleep, None
    };

    struct FSpec
    {
        ECard Id;
        EHero Owner;
        int32 Copies;
        int32 Cost;
        const TCHAR* Title;
        const TCHAR* Type;
        const TCHAR* Effect;
    };

    inline constexpr FSpec CardCatalog[] = {
        { ECard::KStrike,EHero::King,4,4,TEXT("打击"),TEXT("攻击"),TEXT("造成 4 点伤害。\n好运时改为 8 点。") },
        { ECard::KGuard,EHero::King,4,4,TEXT("防御"),TEXT("技能"),TEXT("获得 3 点格挡。\n好运时额外获得 2 点。") },
        { ECard::Straight,EHero::King,1,3,TEXT("顺子"),TEXT("技能"),TEXT("获得 1 层一路顺风。\n本回合好运检定 +3。\n抽 1 张牌。") },
        { ECard::Bomb,EHero::King,1,5,TEXT("炸弹"),TEXT("技能"),TEXT("获得 1 层炸弹。\n下一张牌伤害与格挡翻倍。\n不翻倍自伤及其他效果。\n本轮结束时清除。") },
        { ECard::Bluff,EHero::King,1,3,TEXT("诈唬"),TEXT("攻击"),TEXT("造成 3 点伤害。\n好运时改为 9 点。") },
        { ECard::AllIn,EHero::King,0,10,TEXT("全押"),TEXT("攻击"),TEXT("失去 3 点生命，\n造成 10 点伤害。\n好运时伤害翻倍。") },
        { ECard::Royal,EHero::King,0,12,TEXT("皇家同花顺"),TEXT("稀有攻击"),TEXT("造成 18 点伤害。\n好运时改为 36 点并消耗。") },
        { ECard::Instinct,EHero::King,0,6,TEXT("赌徒直觉"),TEXT("能力"),TEXT("生效后每失去 7 点生命，\n本场好运检定 +1，\n最多 +5。") },
        { ECard::Castle,EHero::King,0,4,TEXT("空城"),TEXT("技能"),TEXT("获得 4 点格挡。\n好运时额外获得 4 点格挡，\n并抽 1 张牌。") },
        { ECard::Roulette,EHero::King,0,7,TEXT("俄罗斯轮盘"),TEXT("攻击"),TEXT("随机造成 5～15 点伤害。\n好运时造成 15 点伤害，\n使对手下次攻击伤害\n减半，向下取整。") },
        { ECard::Abyss,EHero::King,0,0,TEXT("狂赌深渊"),TEXT("终结技"),TEXT("第四轮免费发动。\n顺子 50%、炸弹 45%、\nJoker 5%，抽中后\n立即免费打出。") },
        { ECard::Joker,EHero::King,0,-1,TEXT("Joker"),TEXT("特殊"),TEXT("仅由终结技获得。\n死亡时消耗，复活至 7 血。\n本场牌面点数及费用\n均视为 12。") },
        { ECard::WStrike,EHero::Witch,4,2,TEXT("打击"),TEXT("攻击"),TEXT("造成 6 点伤害。") },
        { ECard::WGuard,EHero::Witch,4,3,TEXT("防御"),TEXT("技能"),TEXT("获得 5 点格挡。") },
        { ECard::Meditation,EHero::Witch,2,2,TEXT("冥想"),TEXT("技能"),TEXT("解梦 +1。\n若已揭示至少 1 张，\n获得 3 点格挡。") },
        { ECard::Omen,EHero::Witch,1,3,TEXT("预兆"),TEXT("技能"),TEXT("解梦 +2，抽 1 张牌。") },
        { ECard::Awake,EHero::Witch,1,0,TEXT("清醒"),TEXT("技能"),TEXT("解梦 +1，消耗。") },
        { ECard::Notes,EHero::Witch,0,2,TEXT("速记"),TEXT("攻击"),TEXT("造成 5 点伤害。\n若已揭示至少 2 张，\n额外造成 5 点伤害。") },
        { ECard::Nap,EHero::Witch,0,3,TEXT("小憩"),TEXT("技能"),TEXT("解梦 +1，获得 2 点格挡。\n若已揭示至少 1 张，\n额外获得 2 点格挡。") },
        { ECard::Record,EHero::Witch,0,3,TEXT("笔录"),TEXT("技能"),TEXT("解梦 +1，抽 1 张牌。\n若已揭示至少 1 张，\n改为抽 2 张。") },
        { ECard::Rem,EHero::Witch,0,4,TEXT("快速眼动"),TEXT("攻击"),TEXT("造成 6 点伤害。\n若已揭示至少 1 张，\n抽 1 张牌。") },
        { ECard::Echo,EHero::Witch,0,5,TEXT("梦境回响"),TEXT("技能"),TEXT("解梦 +3。\n已揭示至少 2 张时抽 1 张。\n已揭示至少 4 张时获得\n2 点出牌点数并消耗。") },
        { ECard::Lucid,EHero::Witch,0,4,TEXT("清醒梦"),TEXT("能力"),TEXT("每回合首次获得解梦进度时，\n额外获得 1 点解梦进度。") },
        { ECard::WakeUp,EHero::Witch,0,4,TEXT("梦醒时分"),TEXT("攻击"),TEXT("造成 12 点伤害。\n若已揭示至少 4 张，\n改为 24 点并消耗。") },
        { ECard::Sleep,EHero::Witch,0,0,TEXT("无忧的安眠"),TEXT("终结技"),TEXT("揭示敌方本轮全部行动。\n选择前三张中的一张\n使其无效，若已无效\n则顺延。消耗。") }
    };
    static_assert(UE_ARRAY_COUNT(CardCatalog) == int32(ECard::None));

    inline const FSpec& Spec(ECard Id) { return CardCatalog[int32(Id)]; }
    inline const TCHAR* HeroName(EHero Hero) { return Hero == EHero::King ? TEXT("King") : TEXT("独眼女巫"); }
    inline int32 Life(EHero Hero) { return Hero == EHero::King ? 70 : 85; }
    inline TArray<ECard> Starter(EHero Hero)
    {
        TArray<ECard> Deck;
        for (const FSpec& Card : CardCatalog)
            if (Hero == Card.Owner)
                for (int32 I=0; I<Card.Copies; ++I) Deck.Add(Card.Id);
        return Deck;
    }

    inline bool Special(ECard Id)
    {
        return Id == ECard::Abyss || Id == ECard::Sleep || Id == ECard::Joker;
    }

    inline TArray<ECard> FullDeck(EHero Hero)
    {
        auto Deck = Starter(Hero);
        for (const auto& Item : CardCatalog)
            if (Item.Owner == Hero && !Item.Copies && !Special(Item.Id)) Deck.Add(Item.Id);
        return Deck;
    }

    inline bool HasDrawEffect(ECard Id)
    {
        return Id==ECard::Straight || Id==ECard::Castle || Id==ECard::Omen ||
               Id==ECard::Record || Id==ECard::Rem || Id==ECard::Echo;
    }

    inline int32 DreamGain(ECard Id)
    {
        switch (Id)
        {
            case ECard::Meditation: case ECard::Awake: case ECard::Nap: case ECard::Record: return 1;
            case ECard::Omen: return 2;
            case ECard::Echo: return 3;
            default: return 0;
        }
    }
    inline bool IsAttack(ECard Id)
    {
        return Id != ECard::None && FCString::Strstr(Spec(Id).Type,TEXT("攻击")) != nullptr;
    }
}
