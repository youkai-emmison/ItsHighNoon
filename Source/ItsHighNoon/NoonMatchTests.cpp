#include "NoonMatch.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonTimingTest, "ItsHighNoon.Rules.Timing",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNoonTimingTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    FMatch G;
    G.Start(67);
    G.Advance(2.75);
    TestFalse(TEXT("No play in spin"), G.Play(ETactic::Attack));
    G.Advance(.25);
    const int32 Budget = G.Bot.Points;
    TestTrue(TEXT("Immediate play"), G.Play(ETactic::Attack));
    TestEqual(TEXT("Reactive guard"), G.Bot.Points, Budget - 1);
    TestEqual(TEXT("Shield resolves before damage"), G.Bot.Health, FSide::MaxHealth - 1);
    G.Play(ETactic::Guard);
    G.Advance(4.75);
    TestEqual(TEXT("No early action"), G.Bot.Points, Budget - 1);
    G.Advance(.25);
    TestEqual(TEXT("Response did not reset decision timer"), G.Bot.Points, Budget - 3);
    G.Advance(10);
    TestEqual(TEXT("Two decisions during long frame"), G.NextDecision, 20.);
    G.Advance(44.75);
    TestEqual(TEXT("End not reached yet"), G.Round, 0);
    G.Advance(.25);
    TestTrue(TEXT("Start second spin"), G.Round == 1 && G.Stage == EStage::Spin);
    TestEqual(TEXT("No points carried over"), G.Player.Points + G.Bot.Points, 0);
    G.Advance(3);
    TestEqual(TEXT("Fresh budget"), G.Player.Points, G.Player.Wheel.Value());
    TestEqual(TEXT("New decision clock"), G.NextDecision, 5.);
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
    G.Player.Points = 12;
    G.Bot.Points = 0;
    for (int32 I=0; I<3; ++I)
    {
        G.Play(ETactic::Focus);
        G.Play(ETactic::Attack);
    }
    TestTrue(TEXT("First round knockout"), G.Round == 0 && G.Bot.Health == 0 && G.Outcome == EOutcome::Win);
    G.Advance(300);
    TestTrue(TEXT("Result locked"), G.Round == 0 && !G.Play(ETactic::Guard));
    G.Start(42);
    G.Advance(3);
    G.Player.Health = 1;
    G.Advance(5);
    TestTrue(TEXT("Immediate player knockout"), G.Player.Health == 0 && G.Outcome == EOutcome::Loss);
    G.Start(75);
    for (int32 R=0; R<3; ++R)
    {
        G.Advance(3);
        G.Bot.Points = 0;
        G.Advance(60);
    }
    G.Advance(3);
    TestTrue(TEXT("Final round triple"), G.Round == 3 && G.Player.Points == 3 * G.Player.Wheel.Value()
        && G.Bot.Points == 3 * G.Bot.Wheel.Value());
    for (int32 Difference : { -1, 0, 1 })
    {
        FMatch Trial = G;
        Trial.Bot.Points = 0;
        Trial.Player.Health = 10 + Difference;
        Trial.Bot.Health = 10;
        Trial.Advance(59.9);
        TestTrue(TEXT("No early timeout"), Trial.Stage == EStage::Live);
        Trial.Advance(.1);
        const auto Expected = Difference < 0 ? EOutcome::Loss : (Difference == 0 ? EOutcome::Draw : EOutcome::Win);
        TestTrue(TEXT("Timeout by remaining health"), Trial.Stage == EStage::Finished && Trial.Outcome == Expected);
    }
    return true;
}
#endif
