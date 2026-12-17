#include "NoonDrag.h"
#include "NoonStage.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocalUltimateTest,"ItsHighNoon.Rules.LocalUltimate",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FLocalUltimateTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    for(EHero Human : {EHero::King,EHero::Witch})
    for(EHero Rival : {EHero::King,EHero::Witch})
    {
        FMatch G;
        G.Start(37,Human,Rival);
        G.Round=3;
        G.Advance(4.);
        TestTrue(TEXT("AI automatic roll never captures screen"),G.LocalUltimate()==ECard::None &&
            G.WheelRemaining==0 && G.GoldTime==0);
        FMatch AIOnly=G;
        AIOnly.Lock();
        TestTrue(TEXT("AI still activates without screen effects"),AIOnly.Bot().Ultimate &&
            AIOnly.LocalUltimate()==ECard::None && AIOnly.WheelRemaining==0 && AIOnly.GoldTime==0);
        G.Activate(G.Player());
        G.Advance(3.2);
        const ECard Local=Human==EHero::King?ECard::Abyss:ECard::Sleep;
        TestTrue(TEXT("Only local screen effect while planning"),G.LocalUltimate()==Local);
        G.Lock();
        TestTrue(TEXT("AI cannot replace or stack on local overlay"),G.Bot().Ultimate && G.LocalUltimate()==Local);
        G.Advance(100.);
        TestTrue(TEXT("No overlay on result"),G.Stage==EStage::Finished && G.LocalUltimate()==ECard::None);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHeroIsolationTest,"ItsHighNoon.Rules.HeroIsolation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FHeroIsolationTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(19,EHero::King,EHero::King);
    FRandomStream Dice(31);
    auto& K=static_cast<FKingCharacter&>(G.Player());
    auto& Rival=static_cast<FKingCharacter&>(G.Bot());
    K.Play({ECard::Instinct},Dice);
    K.Lose(14);
    K.Play({ECard::Bomb},Dice);
    K.Joker=true;
    TestTrue(TEXT("Independent King passives"),K.Fortune()==4 && K.Bombs==1 &&
        Rival.Fortune()==0 && !Rival.Instinct && !Rival.Joker && Rival.Bombs==0 && Rival.Health==70);
    FMatch Copy=G;
    Copy.Player().Lose(70);
    TestTrue(TEXT("Independent copied revival"),Copy.Player().Health==7 && Copy.Player().Cost(ECard::KGuard)==12 &&
        K.Health==56 && K.Joker && Rival.Cost(ECard::KGuard)==4);
    G.Start(19,EHero::Witch,EHero::Witch);
    G.Advance(3.);
    auto& W=static_cast<FWitchCharacter&>(G.Player());
    auto& Other=static_cast<FWitchCharacter&>(G.Bot());
    W.Play({ECard::Lucid},Dice);
    for(auto* Side : {&W,&Other})
    {
        Side->Deck={ECard::Meditation};
        Side->Draft({0},1);
    }
    TestTrue(TEXT("Independent dream gain"),W.Lucid && W.Dream==2 && W.Revealed==1 &&
        !Other.Lucid && Other.Dream==1 && Other.Revealed==0);
    G.ClearPlan();
    TestTrue(TEXT("Rollback stays local"),W.Dream==0 && W.Lucid && Other.Dream==1);
    G.Start(91,EHero::King,EHero::Witch);
    TestTrue(TEXT("Fresh selection"),G.Player().MaxHealth==70 && G.Bot().MaxHealth==85 &&
        !static_cast<FKingCharacter&>(G.Player()).Instinct && !static_cast<FWitchCharacter&>(G.Bot()).Lucid);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlternatingTest,"ItsHighNoon.Rules.Alternating",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAlternatingTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    for(int L=0;L<=6;++L) for(int R=0;R<=6;++R)
    {
        if(L+R==0) continue;
        FMatch M;
        M.Start(58,EHero::King,EHero::King);
        M.Stage=EStage::Playback;
        M.Player().Plan.Init(FAction{ECard::KGuard},L);
        M.Bot().Plan.Init(FAction{ECard::KGuard},R);
        M.BeginBeat();
        int N=0;
        for(int I=0;I<FMath::Max(L,R);++I) for(bool Left:{true,false})
        {
            if(I>=(Left?L:R)) continue;
            ++N;
            TestTrue(TEXT("Only the current actor plays"),M.Beat==I && M.ActionNumber()==N &&
                M.Current(Left).Id==ECard::KGuard && M.Current(!Left).Id==ECard::None);
            M.Advance(FMatch::BeatSeconds);
        }
        TestTrue(TEXT("No trailing empty beat"),M.Stage==EStage::Spin && M.Round==1);
    }
    FMatch G;
    G.Start(18,EHero::Witch,EHero::King);
    G.Stage=EStage::Playback;
    G.Player().Plan={{ECard::WStrike},{ECard::WStrike}};
    G.Bot().Plan={{ECard::KGuard},{ECard::Royal}};
    G.Bot().Health=8;
    G.Advance(.55);
    TestTrue(TEXT("Later defense cannot block opener"),G.Bot().Health==2 && G.Bot().Shield==0);
    G.Advance(1.25);
    TestTrue(TEXT("AI guards second hit"),G.Bot().Shield==3);
    G.Advance(3);
    TestTrue(TEXT("No reply after lethal"),G.Stage==EStage::Finished && G.Player().Health==85);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKingShowTest,"ItsHighNoon.Rules.KingPlayback",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FKingShowTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    TSet<ECard> Seen;
    for(int I=0;I<256;++I)
    {
        G.Start(I,EHero::King,EHero::King);
        G.Round=3;
        G.Advance(4);
        G.Activate(G.Player());
        const auto Reward=G.Player().Prize();
        Seen.Add(Reward);
        G.Advance(2.8);
        G.Activate(G.Player());
        TestTrue(TEXT("One prize, clock paused"),G.Elapsed==1 && G.WheelRemaining>0 && G.Player().Prize()==Reward);
        G.Advance(.3);
        TestTrue(TEXT("Clock resumes"),G.Elapsed>1 && G.WheelRemaining==0);
    }
    TestEqual(TEXT("All prizes"),Seen.Num(),3);
    G.Start(4,EHero::King,EHero::King);
    G.Stage=EStage::Playback;
    G.Player().Plan={{ECard::Straight},{ECard::Bomb},{ECard::AllIn},{ECard::Roulette,0,0,true},{ECard::KGuard}};
    G.Bot().Plan={{ECard::Instinct},{ECard::Instinct},{ECard::Instinct},{ECard::Instinct},{ECard::KStrike}};
    G.Player().Health=2;
    static_cast<FKingCharacter&>(G.Player()).Joker=true;
    G.Advance(3.);
    TestTrue(TEXT("Badge order"),G.Player().Badges==TArray<ECard>{ECard::Straight,ECard::Bomb});
    G.Advance(2.5);
    TestTrue(TEXT("No self-hit and bomb spent"),G.Player().Impact==EImpact::None && G.Player().Badges.Num()==1 &&
        G.Player().Reviving && G.Player().Health==7 && G.Bot().Health==50);
    G.Advance(1.3);
    TestEqual(TEXT("Wait for Joker"),G.Beat,2);
    G.Advance(2.35);
    TestTrue(TEXT("Luck before impact"),G.Elapsed<0 && G.Beat==3 && G.Bot().Weak==0 && !G.Player().Reviving);
    G.Advance(1.3);
    TestTrue(TEXT("Broken sword granted"),G.Bot().Badges.Contains(ECard::Roulette) && G.Bot().Weak==1);
    G.Advance(3.75);
    TestTrue(TEXT("Broken sword spent"),G.Bot().Badges.IsEmpty() && G.Bot().Weak==0 && G.Player().Shield==1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonVfxTest,"ItsHighNoon.Rules.Vfx",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNoonVfxTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(47,EHero::Witch,EHero::King);
    G.Stage=EStage::Playback;
    G.Player().Plan={{ECard::Meditation,0,0},{ECard::Meditation,1,1},{ECard::Awake},{ECard::Rem},{ECard::WStrike}};
    G.Bot().Plan={{ECard::Bluff},{ECard::KStrike},{ECard::Castle,0,0,true},{ECard::Royal,0,0,false,true}};
    G.Advance(1.71);
    TestTrue(TEXT("No guard from unrevealed meditation"),G.Player().Impact==EImpact::Exposed &&
        CombatPose(G,true).Flash>0 && FMath::Abs(CombatPose(G,true).Offset)>12);
    G.Advance(2.5);
    TestTrue(TEXT("Partial block still shatters"),G.Player().Shield==0 && G.Player().Impact==EImpact::Guarded &&
        CombatPose(G,true).Flash==0 && FMath::Abs(CombatPose(G,true).Offset)<=5);
    G.Advance(3.75+FMatch::LuckSeconds);
    TestTrue(TEXT("Full block on right"),G.Bot().Shield==2 && G.Bot().Health==70 &&
        G.Bot().Impact==EImpact::Guarded && G.Player().Impact==EImpact::None);
    G.Advance(1.25);
    TestTrue(TEXT("Cancelled attack and no stale reaction"),G.Current(false).Cancelled && !G.Current(false).Strikes() &&
        G.Bot().Impact==EImpact::None && CombatPose(G,false).Offset==0);
    G.Bot().Health=1;
    G.Advance(1.25);
    TestTrue(TEXT("Lethal plays before result"),G.Stage==EStage::Playback && G.Bot().Health==0 &&
        G.Bot().Impact==EImpact::Guarded && G.Player().Impact==EImpact::None);
    G.Advance(.8);
    TestTrue(TEXT("Lethal ends match"),G.Stage==EStage::Finished && CombatPose(G,false).Flash==0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWheelTest, "ItsHighNoon.Rules.Roll",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FWheelTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    bool bDifferent = false, bEqual = false;
    for (int32 Seed = 0; Seed < 128; ++Seed)
    {
        FMatch G;
        G.Start(Seed);
        for (const FCharacter* Side : { &G.Player(), &G.Bot() })
        {
            TSet<int32> Seen;
            for (int32 N : Side->Wheel.Marks)
            {
                TestTrue(TEXT("In range"), N >= 7 && N <= 12);
                Seen.Add(N);
            }
            TestEqual(TEXT("Six distinct marks"), Seen.Num(), 6);
        }
        G.Advance(3);
        bDifferent |= G.Player().Points != G.Bot().Budget;
        bEqual |= G.Player().Points == G.Bot().Budget;
        TestEqual(TEXT("Player() award"), G.Player().Points, G.Player().Wheel.Value());
        TestEqual(TEXT("Opponent award"), G.Bot().Budget, G.Bot().Wheel.Value());
    }
    TestTrue(TEXT("Independent rolls can match or differ"), bDifferent && bEqual);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonHandTest,"ItsHighNoon.Rules.Hand",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNoonHandTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    for (int32 Seed=0; Seed<120; ++Seed)
    {
        FMatch G;
        G.Start(Seed);
        G.Advance(3);
        TestEqual(TEXT("King full"),G.Player().Deck.Num(),16);
        TestEqual(TEXT("Witch full"),G.Bot().Deck.Num(),19);
        TestEqual(TEXT("Five"),G.Player().Hand.Num(),5);
        TestTrue(TEXT("Witch guarantee"),G.Bot().Deck.FindByPredicate([](ECard C){return DreamGain(C)>0;})!=nullptr &&
            G.Bot().Deck.IndexOfByPredicate([](ECard C){return DreamGain(C)>0;})<5);
        G.Advance(59.75);
        TestTrue(TEXT("No combat before lock"),G.Player().Health==70 && G.Bot().Health==85);
        G.Advance(.25);
        TestTrue(TEXT("Auto combat"),G.Stage==EStage::Playback);
        G.Advance(500);
        TestTrue(TEXT("Terminal"),G.Stage==EStage::Finished && G.Round<=3);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLockTest,"ItsHighNoon.Rules.DrawLock",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FDrawLockTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    for(const auto& Card:CardCatalog)
    {
        const bool Printed=FCString::Strstr(Card.Effect,TEXT("抽 "))!=nullptr;
        TestEqual(Card.Title,FAction{Card.Id}.DrawLocked(),Printed);
    }
    FMatch G;
    G.Start(37,EHero::Witch,EHero::King);
    G.Advance(3);
    auto& P=G.Player();
    P.Budget=36;
    P.Deck={ECard::WStrike,ECard::WGuard,ECard::Omen,ECard::Nap,ECard::Notes,ECard::Record,ECard::Lucid};
    P.Draft({},G.Bot().Plan.Num());
    for(int I=0;I<5;++I) TestTrue(TEXT("Append"),G.Edit(I,-1,I));
    const auto Before=P.OrderSlots();
    const int32 Points=P.Points;
    const auto Hand=P.Hand;
    TestFalse(TEXT("Cannot withdraw before anchor"),G.Edit(-1,0,-1));
    TestFalse(TEXT("Cannot insert before anchor"),G.Edit(5,-1,2));
    TestFalse(TEXT("Cannot withdraw anchor"),G.Edit(-1,2,-1));
    TestFalse(TEXT("Cannot move anchor"),G.Edit(-1,2,4));
    TestFalse(TEXT("Cannot drag through anchor"),G.Edit(-1,4,1));
    TestTrue(TEXT("Rejected edits atomic"),P.OrderSlots()==Before && P.Hand==Hand && P.Points==Points);
    auto Playback=G;
    Playback.Lock();
    for(int I=0;I<5;++I)
    {
        TestTrue(TEXT("Original order in playback"),!Playback.bBotTurn && Playback.Current(true).Slot==I);
        Playback.Advance(Playback.Duration()-Playback.Elapsed+.0001);
        if(Playback.bBotTurn) Playback.Advance(Playback.Duration()-Playback.Elapsed+.0001);
    }
    TestTrue(TEXT("Swap before draw"),G.Edit(-1,0,1));
    TestTrue(TEXT("Swap after draw"),G.Edit(-1,4,3));
    TestTrue(TEXT("Position three preserved"),P.OrderSlots()==TArray<int32>{1,0,2,4,3});
    TestTrue(TEXT("Append second draw"),G.Edit(5,-1,5));
    TestFalse(TEXT("Cannot shift last draw"),G.Edit(-1,4,-1));
    TestTrue(TEXT("Can append after last draw"),G.Edit(6,-1,6));
    G.ClearPlan();
    TestTrue(TEXT("Clears only suffix"),P.OrderSlots()==TArray<int32>{1,0,2,4,3,5} && P.Hand.Contains(6));
    G.Bot().Revealed=1;
    TestFalse(TEXT("Earlier reveal remains locked"),G.Edit(-1,1,0));

    for(ECard Id:{ECard::Castle,ECard::Rem,ECard::Echo,ECard::Straight,ECard::Omen,ECard::Record})
    {
        FMatch H;
        H.Start(33,Spec(Id).Owner,EHero::King);
        H.Advance(3);
        H.Bot().Plan.Reset();
        auto& Side=H.Player();
        Side.Deck={Id};
        Side.Budget=10;
        if(Side.Hero==EHero::King) static_cast<FKingCharacter&>(Side).Rolls={20};
        Side.Draft({},0);
        TestTrue(TEXT("Play when no card can be drawn"),H.Edit(0,-1,0));
        TestTrue(TEXT("Zero draw still locked"),Side.Plan[0].Drawn==0 && !H.Edit(-1,0,-1));
        H.ClearPlan();
        TestTrue(TEXT("First slot preserved"),Side.Plan.Num()==1 && Side.Plan[0].Slot==0);
    }
    FMatch AI;
    AI.Start(37,EHero::King,EHero::Witch);
    AI.Advance(3);
    AI.Bot().Deck={ECard::WGuard,ECard::Omen,ECard::WStrike,ECard::Rem,ECard::Omen};
    AI.Bot().Budget=20;
    AI.Bot().Draft({0,1,2,3},0);
    AI.Advance(5);
    TestTrue(TEXT("AI replanning respects anchors"),AI.Bot().Plan.Num()>=4 &&
        AI.Bot().Plan[1].Slot==1 && AI.Bot().Plan[3].Slot==3);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonDragTest,"ItsHighNoon.Rules.Drag",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNoonDragTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    FDrag D;
    G.Start(130,EHero::Witch,EHero::King);
    G.Advance(3);
    auto& P=static_cast<FWitchCharacter&>(G.Player());
    P.Budget=12;
    P.Deck={ECard::Omen,ECard::Awake,ECard::Meditation,ECard::WGuard,ECard::WStrike,ECard::Nap};
    P.Draft({},G.Bot().Plan.Num());
    const auto Before=P.Hand;
    D.Press(G,FDrag::CardX(0,5),570);
    D.Release(G,300,470);
    TestTrue(TEXT("Dream draw and reveal"),P.Dream==2 && P.Revealed==1 && P.Points==9 && P.Hand.Contains(5));
    const int32 Prefix=G.Bot().Plan[0].Slot;
    G.Advance(10);
    TestEqual(TEXT("AI prefix immutable"),G.Bot().Plan[0].Slot,Prefix);
    TestTrue(TEXT("Play draw"),G.Edit(5,-1,1));
    TestFalse(TEXT("No move before source"),G.Edit(5,1,0));
    TestFalse(TEXT("Draw source cannot be removed"),G.Edit(-1,0,-1));
    TestFalse(TEXT("Draw source cannot be dragged"),G.Edit(-1,0,1));
    D.Press(G,FDrag::Left+30,470);
    TestFalse(TEXT("No drag for locked draw"),D.Active());
    TestTrue(TEXT("Denied edit preserves drawn card"),P.Plan.Num()==2 && P.Plan[0].Drawn==1 &&
        P.Plan[1].Slot==5 && P.Dream==3 && P.Points==6);
    G.ClearPlan();
    TestTrue(TEXT("Clear preserves draw"),P.Plan.Num()==1 && P.Plan[0].Slot==0 &&
        P.Hand.Contains(5) && P.Dream==2 && P.Points==9);
    // A fresh fixture with no draw locks exercises ordinary editing.
    P.Draft({},G.Bot().Plan.Num());
    G.Edit(1,-1,0); G.Edit(2,-1,1);
    TestTrue(TEXT("Own gain before condition"),P.Plan.Num()==2 && P.Plan[1].Known==1);
    G.Edit(2,1,0);
    TestTrue(TEXT("Reorder"),P.Plan.Num()==2 && P.Plan[0].Known==0 && P.Plan[1].Known==1);
    G.ClearPlan();
    TestTrue(TEXT("Refund"),P.Hand==Before && P.Points==12);
    G.Bot().Revealed=0;
    G.Lock();
    TestFalse(TEXT("Lock prevents edits"),G.Edit(0,-1,0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonKingTest,"ItsHighNoon.Rules.King",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNoonKingTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(44);
    G.Advance(3);
    auto& P=static_cast<FKingCharacter&>(G.Player());
    P.Loss=42;
    P.Wind=3;
    TestEqual(TEXT("Luck cap"),P.Fortune(),15);
    P.Deck={ECard::Bomb,ECard::Royal,ECard::KGuard,ECard::Castle,ECard::Straight,ECard::Bluff};
    P.Rolls={20,20,1,1,20,1};
    P.Budget=36;
    P.Draft({0,1,3},0);
    TestTrue(TEXT("Natural 20 fails"),P.Plan.Num()==3 && !P.Plan[1].Lucky);
    TestTrue(TEXT("Lucky castle draws"),P.Hand.Contains(5));
    P.Rolls[1]=1;
    P.Draft({0,1},0);
    G.Bot().Plan.Reset();
    G.Stage=EStage::Playback;
    G.Advance(1.8+FMatch::LuckSeconds);
    TestEqual(TEXT("Royal with luck and bomb"),G.Bot().Health,13);
    TestTrue(TEXT("Exhausted"),P.Removed.Contains(ECard::Royal));
    G.Advance(.701);
    TestTrue(TEXT("New round without consumed"),G.Stage==EStage::Spin && !P.Deck.Contains(ECard::Royal) && P.Bombs==0 && P.Wind==0);
    P.Instinct=true; P.InstinctStart=14; P.Loss=21;
    TestEqual(TEXT("Only later losses count"),P.Fortune(),4);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonMirrorsTest,"ItsHighNoon.Rules.Mirrors",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNoonMirrorsTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    for (int32 Seed=0; Seed<150; ++Seed)
    {
        FMatch G;
        G.Start(Seed,Seed%2 ? EHero::Witch : EHero::King,Seed%3 ? EHero::Witch : EHero::King);
        for (int32 R=0; R<4 && G.Stage!=EStage::Finished; ++R)
        {
            G.Advance(3);
            auto& P=G.Player();
            TestTrue(TEXT("Fresh round"),G.Stage==EStage::Planning && P.Hand.Num()==5 && P.Plan.IsEmpty());
            G.Activate(P);
            TestEqual(TEXT("Skill gated"),P.Ultimate,R==3);
            TestEqual(TEXT("Points"),P.Budget,P.Wheel.Value()*(R==3?3:1));
            for (int I=0; I<9; ++I)
            {
                for (int32 Slot : TArray<int32>(P.Hand))
                    if (G.Edit(Slot,-1,P.Plan.Num())) break;
                G.Advance(5);
                TestTrue(TEXT("Revealed prefixes fit"),G.Bot().Revealed<=P.Plan.Num() && P.Revealed<=G.Bot().Plan.Num());
            }
            G.Choose(0);
            G.Lock();
            TestTrue(TEXT("No overspending"),P.Points>=0 && G.Bot().Points>=0);
            for(int I=0;I<50 && G.Stage==EStage::Playback;++I)
                G.Advance(G.Duration()-G.Elapsed+.00001);
        }
        TestTrue(TEXT("Match ends"),G.Stage==EStage::Finished);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonSuppressionTest,"ItsHighNoon.Rules.Suppression",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNoonSuppressionTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(19,EHero::Witch,EHero::King);
    G.Round=3;
    G.Advance(3);
    auto& B=static_cast<FKingCharacter&>(G.Bot());
    B.Reward=ECard::None;
    B.Deck={ECard::Straight,ECard::KStrike,ECard::KStrike,ECard::KStrike,ECard::KGuard,ECard::Bluff};
    B.Rolls={20,20,20,20,20,20};
    B.Budget=21;
    B.Draft({0,5,1,2,3},0);
    G.Activate(G.Player());
    FMatch NoTarget=G;
    NoTarget.Lock();
    TestTrue(TEXT("No manual choice keeps all actions"),NoTarget.Bot().Plan.Num()==5 && !NoTarget.Bot().Plan[0].Cancelled);
    G.Choose(0);
    G.Lock();
    TestTrue(TEXT("Disable draw, prune dependent bluff"),B.Plan.Num()==4 && B.Plan[0].Cancelled && !B.OrderSlots().Contains(5));
    TestEqual(TEXT("Cancelled straight still costs three"),B.Points,6);
    TestEqual(TEXT("Cancel wind"),B.Wind,0);
    FMatch AI;
    AI.Start(91,EHero::King,EHero::Witch);
    AI.Round=3;
    AI.Advance(3);
    AI.Player().Deck={ECard::KGuard,ECard::Bomb,ECard::KStrike};
    AI.Player().Draft({0,1,2},0);
    AI.Lock();
    TestTrue(TEXT("AI prioritizes attack"),AI.Bot().Target==2 && AI.Player().Plan[2].Cancelled);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonStatusTest,"ItsHighNoon.Rules.Status",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNoonStatusTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(10,EHero::King,EHero::King);
    G.Advance(3);
    G.Stage=EStage::Playback;
    G.Player().Health=2;
    static_cast<FKingCharacter&>(G.Player()).Joker=true;
    G.Player().Plan={{ECard::Roulette,0,0,true},{ECard::Bomb},{ECard::KGuard}};
    G.Bot().Plan={{ECard::KStrike},{ECard::Bluff},{ECard::KStrike}};
    G.BeginBeat();
    G.Advance(FMatch::LuckSeconds+1.75);
    TestTrue(TEXT("Revive once"),G.Player().Health==7 && !static_cast<FKingCharacter&>(G.Player()).Joker && static_cast<FKingCharacter&>(G.Player()).Revived);
    TestEqual(TEXT("Joker costs"),G.Player().Cost(ECard::Bluff),12);
    TestEqual(TEXT("Lucky roulette"),G.Bot().Health,55);
    TestEqual(TEXT("Weak halves immediate response"),G.Bot().Weak,0);
    G.Advance(2.5+FMatch::RevivalSeconds);
    TestEqual(TEXT("Next bluff is unmodified"),G.Player().Health,4);
    G.Advance(2.5);
    TestTrue(TEXT("Double block"),G.Player().Shield==2 && G.Player().Health==4);
    G.Player().Budget=36;
    G.Player().Draft({},0);
    FWitchCharacter Witch;
    Witch.Budget=30;
    Witch.Lucid=true;
    Witch.Deck={ECard::Omen,ECard::Echo,ECard::Nap,ECard::Record,ECard::Awake,ECard::Rem,ECard::Notes,ECard::WGuard};
    Witch.Draft({0,2,4,1},6);
    TestTrue(TEXT("Lucid and echo cap"),Witch.Dream==8 && Witch.Revealed==4 && Witch.Points==21);
    Witch.Draft({0,2,4,1},2);
    TestTrue(TEXT("Only actual reveals count"),Witch.Revealed==2 && Witch.Points==19);
    return true;
}
#endif
