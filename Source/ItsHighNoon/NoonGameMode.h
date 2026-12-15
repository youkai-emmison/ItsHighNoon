#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "NoonDrag.h"
#include "NoonCards.h"
#include "NoonGameMode.generated.h"

UCLASS()
class ANoonGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANoonGameMode();
    virtual void Tick(float DeltaSeconds) override;
    Noon::FMatch Match;
    void StartMatch(Noon::EHero Human, Noon::EHero Rival);
    void ReturnHome();
private:
    TSharedPtr<struct FNoonAnnouncer> Announcer;
};

UCLASS()
class ANoonHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;

private:
    Noon::FDrag Drag;
    Noon::EHero Human = Noon::EHero::King;
    Noon::EHero Rival = Noon::EHero::Witch;
    Noon::EHero BookHero = Noon::EHero::King;
    int32 BookTab = INDEX_NONE;
    int32 LastCapture = 0;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Duelists;
};
