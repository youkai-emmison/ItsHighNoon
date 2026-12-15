#include "NoonRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonDeckTest, "ItsHighNoon.Rules.Deck",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNoonDeckTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    const TArray<FCard> Common = { {TEXT("A"), ECardKind::Defense}, {TEXT("B"), ECardKind::Defense} };
    const FCharacter First { TEXT("One"), { {TEXT("C"), ECardKind::Attack} } };
    const FCharacter Second { TEXT("Two"), { {TEXT("D"), ECardKind::Effect} } };
    auto Deck = BuildDeck(Common, First);
    const auto Other = BuildDeck(Common, Second);
    TestEqual(TEXT("Two common cards and one specific card"), Deck.Num(), 3);
    TestTrue(TEXT("Both defense cards remain"), Deck.Num() == 3 && Deck[0].Id != Deck[1].Id
        && Deck[0].Kind == Deck[1].Kind && Deck[2].Id == TEXT("C"));
    Deck.Reset();
    TestTrue(TEXT("Independent decks"), Other.Num() == 3 && Other[2].Id == TEXT("D")
        && First.SignatureCards.Num() == 1 && Common.Num() == 2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonPhaseTest, "ItsHighNoon.Rules.Phases",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNoonPhaseTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    TestEqual(TEXT("Four phases"), PhaseCount, 4);
    TestEqual(TEXT("Opening"), FString(Name(Order[0])), FString(TEXT("黄昏")));
    TestEqual(TEXT("Second"), FString(Name(Order[1])), FString(TEXT("子午")));
    TestEqual(TEXT("Third"), FString(Name(Order[2])), FString(TEXT("黎明")));
    TestEqual(TEXT("Finale"), FString(Name(Order[3])), FString(TEXT("午时已到")));
    return true;
}
#endif
