#include "NoonDrag.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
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
        for (const FSide* Side : { &G.Player, &G.Bot })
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
        bDifferent |= G.Player.Points != G.Bot.Budget;
        bEqual |= G.Player.Points == G.Bot.Budget;
        TestEqual(TEXT("Player award"), G.Player.Points, G.Player.Wheel.Value());
        TestEqual(TEXT("Opponent award"), G.Bot.Budget, G.Bot.Wheel.Value());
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
        TestEqual(TEXT("King full"),G.Player.Deck.Num(),16);
        TestEqual(TEXT("Witch full"),G.Bot.Deck.Num(),19);
        TestEqual(TEXT("Five"),G.Player.Hand.Num(),5);
        TestTrue(TEXT("Witch guarantee"),G.Bot.Deck.FindByPredicate([](ECard C){return DreamGain(C)>0;})!=nullptr &&
            G.Bot.Deck.IndexOfByPredicate([](ECard C){return DreamGain(C)>0;})<5);
        G.Advance(59.75);
        TestTrue(TEXT("No combat before lock"),G.Player.Health==70 && G.Bot.Health==85);
        G.Advance(.25);
        TestTrue(TEXT("Auto combat"),G.Stage==EStage::Playback);
        G.Advance(500);
        TestTrue(TEXT("Terminal"),G.Stage==EStage::Finished && G.Round<=3);
    }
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
    auto& P=G.Player;
    P.Budget=12;
    P.Deck={ECard::Omen,ECard::Awake,ECard::Meditation,ECard::WGuard,ECard::WStrike,ECard::Nap};
    P.Draft({},G.Bot.Plan.Num());
    const auto Before=P.Hand;
    D.Press(G,FDrag::CardX(0,5),570);
    D.Release(G,300,470);
    TestTrue(TEXT("Dream draw and reveal"),P.Dream==2 && P.Revealed==1 && P.Points==9 && P.Hand.Contains(5));
    const int32 Prefix=G.Bot.Plan[0].Slot;
    G.Advance(10);
    TestEqual(TEXT("AI prefix immutable"),G.Bot.Plan[0].Slot,Prefix);
    TestTrue(TEXT("Play draw"),G.Edit(5,-1,1));
    TestFalse(TEXT("No move before source"),G.Edit(5,1,0));
    TestTrue(TEXT("Remove source"),G.Edit(-1,0,-1));
    TestTrue(TEXT("Dependent removal"),P.Hand==Before && P.Plan.IsEmpty() && P.Dream==0 && P.Points==12);
    G.Edit(1,-1,0); G.Edit(2,-1,1);
    TestTrue(TEXT("Own gain before condition"),P.Plan.Num()==2 && P.Plan[1].Known==1);
    G.Edit(2,1,0);
    TestTrue(TEXT("Reorder"),P.Plan.Num()==2 && P.Plan[0].Known==0 && P.Plan[1].Known==1);
    G.ClearPlan();
    TestTrue(TEXT("Refund"),P.Hand==Before && P.Points==12);
    G.Bot.Revealed=0;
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
    auto& P=G.Player;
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
    G.Bot.Plan.Reset();
    G.Stage=EStage::Playback;
    G.Advance(1.8);
    TestEqual(TEXT("Royal with luck and bomb"),G.Bot.Health,13);
    TestTrue(TEXT("Exhausted"),P.Removed.Contains(ECard::Royal));
    G.Advance(.7);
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
            auto& P=G.Player;
            TestTrue(TEXT("Fresh round"),G.Stage==EStage::Planning && P.Hand.Num()==5 && P.Plan.IsEmpty());
            G.Activate(P);
            TestEqual(TEXT("Skill gated"),P.Ultimate,R==3);
            TestEqual(TEXT("Points"),P.Budget,P.Wheel.Value()*(R==3?3:1));
            for (int I=0; I<9; ++I)
            {
                for (int32 Slot : TArray<int32>(P.Hand))
                    if (G.Edit(Slot,-1,P.Plan.Num())) break;
                G.Advance(5);
                TestTrue(TEXT("Revealed prefixes fit"),G.Bot.Revealed<=P.Plan.Num() && P.Revealed<=G.Bot.Plan.Num());
            }
            G.Choose(0);
            G.Lock();
            TestTrue(TEXT("No overspending"),P.Points>=0 && G.Bot.Points>=0);
            G.Advance(FMath::Max(G.Count(),1)*G.BeatSeconds);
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
    auto& B=G.Bot;
    B.Reward=ECard::None;
    B.Deck={ECard::Straight,ECard::KStrike,ECard::KStrike,ECard::KStrike,ECard::KGuard,ECard::Bluff};
    B.Rolls={20,20,20,20,20,20};
    B.Budget=21;
    B.Draft({0,5,1,2,3},0);
    G.Activate(G.Player);
    FMatch NoTarget=G;
    NoTarget.Lock();
    TestTrue(TEXT("No manual choice keeps all actions"),NoTarget.Bot.Plan.Num()==5 && !NoTarget.Bot.Plan[0].Cancelled);
    G.Choose(0);
    G.Lock();
    TestTrue(TEXT("Disable draw, prune dependent bluff"),B.Plan.Num()==4 && B.Plan[0].Cancelled && !B.OrderSlots().Contains(5));
    TestEqual(TEXT("Cancelled straight still costs three"),B.Points,6);
    TestEqual(TEXT("Cancel wind"),B.Wind,0);
    FMatch AI;
    AI.Start(91,EHero::King,EHero::Witch);
    AI.Round=3;
    AI.Advance(3);
    AI.Player.Deck={ECard::KGuard,ECard::Bomb,ECard::KStrike};
    AI.Player.Draft({0,1,2},0);
    AI.Lock();
    TestTrue(TEXT("AI prioritizes attack"),AI.Bot.Target==2 && AI.Player.Plan[2].Cancelled);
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
    G.Player.Health=2;
    G.Player.Joker=true;
    G.Player.Plan={{ECard::Roulette,0,0,true},{ECard::Bomb},{ECard::KGuard}};
    G.Bot.Plan={{ECard::KStrike},{ECard::Bluff},{ECard::KStrike}};
    G.Advance(.5);
    TestTrue(TEXT("Revive once"),G.Player.Health==7 && !G.Player.Joker && G.Player.Revived);
    TestEqual(TEXT("Joker costs"),G.Player.Cost(ECard::Bluff),12);
    TestEqual(TEXT("Lucky roulette"),G.Bot.Health,55);
    G.Advance(1.25);
    TestEqual(TEXT("Weak floors next hit"),G.Player.Health,6);
    G.Advance(1.25);
    TestTrue(TEXT("Double block"),G.Player.Shield==2 && G.Player.Health==6);
    G.Player.Budget=36;
    G.Player.Draft({},0);
    FSide Witch;
    Witch.Init(EHero::Witch);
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
