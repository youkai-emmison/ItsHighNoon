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
        bDifferent |= G.Player.Points != G.Bot.Points;
        bEqual |= G.Player.Points == G.Bot.Points;
        TestEqual(TEXT("Player award"), G.Player.Points, G.Player.Wheel.Value());
        TestEqual(TEXT("Opponent award"), G.Bot.Points, G.Bot.Wheel.Value());
    }
    TestTrue(TEXT("Independent rolls can match or differ"), bDifferent && bEqual);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonDragTest, "ItsHighNoon.Rules.Drag",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNoonDragTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    FDrag Drag;
    G.Start(67);
    TestFalse(TEXT("Spin is locked"), G.Edit(ETactic::Guard,-1,0));
    G.Advance(3);
    const int32 Budget = G.Player.Points;
    Drag.Press(G,176,570);
    Drag.Release(G,176,570);
    TestTrue(TEXT("Click does not play"), G.Plan.IsEmpty());
    Drag.Press(G,176,570);
    Drag.Release(G,400,470);
    Drag.Press(G,744,570);
    Drag.Release(G,145,470);
    TestTrue(TEXT("Insert before"), G.Plan.Num()==2 && G.Plan[0]==ETactic::Focus && G.Plan[1]==ETactic::Attack);
    TestEqual(TEXT("Reserve once"),G.Player.Points,Budget-4);
    TestFalse(TEXT("Invalid double focus"),G.Edit(ETactic::Focus,-1,0));
    TestEqual(TEXT("Invalid edit has no cost"),G.Player.Points,Budget-4);
    Drag.Press(G,190,470);
    Drag.Release(G,660,470);
    TestTrue(TEXT("Reorder"),G.Plan.Num()==2 && G.Plan[0]==ETactic::Attack && G.Plan[1]==ETactic::Focus);
    TestEqual(TEXT("No reorder fee"),G.Player.Points,Budget-4);
    Drag.Press(G,190,470);
    Drag.Release(G,400,570);
    TestEqual(TEXT("Return and refund"),G.Player.Points,Budget-2);
    G.ClearPlan();
    TestEqual(TEXT("Refund all"),G.Player.Points,Budget);
    G.Player.Points=36;
    for (int32 I=0; I<36; ++I) TestTrue(TEXT("Max plan"),G.Edit(ETactic::Guard,-1,I));
    TestFalse(TEXT("Budget cap"),G.Edit(ETactic::Guard,-1,36));
    TestEqual(TEXT("Rightmost slot accessible"),FDrag::Hit(36,1147,471),35);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonTimingTest, "ItsHighNoon.Rules.Timing",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNoonTimingTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(67);
    G.Advance(3);
    G.Edit(ETactic::Focus,-1,0);
    G.Edit(ETactic::Attack,-1,1);
    G.Edit(ETactic::Guard,-1,2);
    const int32 Points=G.Player.Points;
    FMatch Early=G;
    Early.Lock();
    G.Advance(59.75);
    TestTrue(TEXT("No effect while planning"), G.Player.Shield==0 && G.Player.Boost==0 &&
        G.Bot.Health==24 && G.Player.Health==24 && G.Stage==EStage::Planning && G.NextDecision==60);
    G.Advance(.25);
    TestTrue(TEXT("Timeout locks both"), G.Stage==EStage::Playback && G.Plan==Early.Plan &&
        !G.Opponent.IsEmpty() && G.Opponent==Early.Opponent);
    TestFalse(TEXT("Locked against edits"),G.Edit(ETactic::Guard,-1,0));
    G.ClearPlan();
    TestEqual(TEXT("Locked against refunds"),G.Plan.Num(),3);
    G.Advance(.5);
    TestEqual(TEXT("Focus first"),G.Player.Boost,5);
    G.Advance(1.25);
    TestEqual(TEXT("Attack second consumes focus"),G.Player.Boost,0);
    TestEqual(TEXT("Guard before attack"),G.Bot.Health,18);
    G.Advance(1.25);
    TestEqual(TEXT("Guard third"),G.Player.Shield,0);
    TestEqual(TEXT("No second charge"),G.Player.Points,Points);
    TestTrue(TEXT("AI plan stays fixed"),G.Opponent==Early.Opponent);
    G.Advance((G.Count()*G.BeatSeconds)-3.);
    TestTrue(TEXT("Next spin only after all cards"),G.Round==1 && G.Stage==EStage::Spin &&
        G.Plan.IsEmpty() && G.Opponent.IsEmpty() && G.Player.Points==0 && G.Bot.Points==0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonFinishTest, "ItsHighNoon.Rules.Ending",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNoonFinishTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(42);
    G.Advance(3);
    G.Player.Points=12;
    G.Bot.Points=0;
    for (int32 I=0; I<3; ++I)
    {
        G.Edit(ETactic::Focus,-1,G.Plan.Num());
        G.Edit(ETactic::Attack,-1,G.Plan.Num());
    }
    G.Lock();
    G.Advance(300);
    TestTrue(TEXT("First round knockout"),G.Round==0 && G.Bot.Health==0 && G.Outcome==EOutcome::Win);
    G.Start(42);
    G.Advance(3);
    G.Player.Health=1;
    G.Lock();
    G.Advance(30);
    TestTrue(TEXT("Empty player plan still takes damage"),G.Round==0 && G.Outcome==EOutcome::Loss);
    G.Start(75);
    for (int32 R=0; R<3; ++R)
    {
        G.Advance(3);
        G.Bot.Points=0;
        G.Advance(60 + FMatch::BeatSeconds);
    }
    G.Advance(3);
    TestTrue(TEXT("Final round triple"), G.Round==3 && G.Player.Points==3*G.Player.Wheel.Value()
        && G.Bot.Points==3*G.Bot.Wheel.Value());
    for (int32 Difference : { -1, 0, 1 })
    {
        FMatch Trial=G;
        Trial.Bot.Points=0;
        Trial.Player.Health=10+Difference;
        Trial.Bot.Health=13;
        Trial.Edit(ETactic::Attack,-1,0);
        Trial.Advance(60);
        TestTrue(TEXT("Fourth deadline is not the verdict"),Trial.Stage==EStage::Playback && Trial.Outcome==EOutcome::None);
        Trial.Advance(1.25);
        const auto Expected=Difference<0 ? EOutcome::Loss : (Difference==0 ? EOutcome::Draw : EOutcome::Win);
        TestTrue(TEXT("Health comparison after final card"),Trial.Stage==EStage::Finished && Trial.Outcome==Expected);
    }
    return true;
}
#endif
