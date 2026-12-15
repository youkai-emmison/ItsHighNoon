#include "NoonRules.h"
#include "NoonCards.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonDeckTest, "ItsHighNoon.Rules.Deck",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNoonDeckTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    auto King=FullDeck(EHero::King);
    const auto Witch=FullDeck(EHero::Witch);
    TestEqual(TEXT("King including five expansions"),King.Num(),16);
    TestEqual(TEXT("Witch including seven expansions"),Witch.Num(),19);
    for (const auto& Card : CardCatalog)
    {
        const auto& Deck=Card.Owner==EHero::King ? King : Witch;
        int32 Copies=0;
        for (ECard Id : Deck) Copies+=Id==Card.Id ? 1 : 0;
        TestEqual(TEXT("Expansions once, no ultimates"),Copies,
            Special(Card.Id) ? 0 : FMath::Max(1,Card.Copies));
    }
    King.Reset();
    TestTrue(TEXT("Independent deck copies"),Witch.Num()==19 && FullDeck(EHero::King).Num()==16);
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
