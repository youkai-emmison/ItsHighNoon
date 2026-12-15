#include "NoonCards.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNoonCatalogTest, "ItsHighNoon.Rules.CardCatalog",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNoonCatalogTest::RunTest(const FString& Parameters)
{
    using namespace Noon;
    const auto KingDeck = Starter(EHero::King);
    const auto WitchDeck = Starter(EHero::Witch);
    TestEqual(TEXT("King health"),Life(EHero::King),70);
    TestEqual(TEXT("Witch health"),Life(EHero::Witch),85);
    TestEqual(TEXT("King deck"),KingDeck.Num(),11);
    TestEqual(TEXT("Witch deck"),WitchDeck.Num(),12);
    for (int32 I=0; I<UE_ARRAY_COUNT(CardCatalog); ++I)
    {
        const FSpec& Card = CardCatalog[I];
        TestEqual(TEXT("Index"),int32(Card.Id),I);
        TestTrue(TEXT("Card title and text"), *Card.Title && *Card.Effect);
        int32 Count=0;
        for (ECard Id : KingDeck) if (Id==Card.Id) { ++Count; TestTrue(TEXT("King only"),Card.Owner==EHero::King); }
        for (ECard Id : WitchDeck) if (Id==Card.Id) { ++Count; TestTrue(TEXT("Witch only"),Card.Owner==EHero::Witch); }
        TestEqual(TEXT("Copies"),Count,Card.Copies);
    }
    TestTrue(TEXT("Distinct basic cards"),Spec(ECard::KStrike).Cost==4 && Spec(ECard::WStrike).Cost==2 &&
        Spec(ECard::KGuard).Cost==4 && Spec(ECard::WGuard).Cost==3);
    TestEqual(TEXT("Free card"),Spec(ECard::Awake).Cost,0);
    return true;
}
#endif
