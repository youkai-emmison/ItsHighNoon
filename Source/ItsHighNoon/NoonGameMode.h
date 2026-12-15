#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "NoonGameMode.generated.h"

UCLASS()
class ANoonGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANoonGameMode();
};

UCLASS()
class ANoonPreviewHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;

private:
    int32 PreviewIndex = 0;
    int32 LastCapture = 0;
};
