#include "NoonGameMode.h"
#include "NoonRules.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
    struct FLight
    {
        const TCHAR* Sky;
        const TCHAR* Horizon;
        const TCHAR* Disc;
        const TCHAR* Ridge;
        const TCHAR* Ground;
        float X;
        float Y;
    };

    constexpr FLight Lights[] = {
        { TEXT("42234D"), TEXT("FF7840"), TEXT("FFDF8C"), TEXT("783849"), TEXT("2B192D"), 785, 335 },
        { TEXT("0B1331"), TEXT("546DA2"), TEXT("FFFADA"), TEXT("2A3563"), TEXT("101634"), 735, 183 },
        { TEXT("405882"), TEXT("FFB478"), TEXT("FFF3BF"), TEXT("995866"), TEXT("382944"), 441, 363 },
        { TEXT("1675A3"), TEXT("FCE3A6"), TEXT("FFFFDE"), TEXT("BE693D"), TEXT("482635"), 600, 128 }
    };
    static_assert(UE_ARRAY_COUNT(Lights) == Noon::PhaseCount);

    FLinearColor Ink(const TCHAR* Hex)
    {
        return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
    }
}

ANoonGameMode::ANoonGameMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = ANoonPreviewHUD::StaticClass();
}

void ANoonPreviewHUD::BeginPlay()
{
    Super::BeginPlay();
    PlayerOwner->bShowMouseCursor = true;
    PlayerOwner->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}

void ANoonPreviewHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner) return;
    const float Scale = FMath::Min(Canvas->SizeX / 1200.f, Canvas->SizeY / 675.f);
    if (Scale <= 0) return;
    const float Ox = (Canvas->SizeX - 1200 * Scale) / 2;
    const float Oy = (Canvas->SizeY - 675 * Scale) / 2;
    const auto Rect = [&](float X, float Y, float W, float H, FLinearColor Color)
    {
        DrawRect(Color, Ox + Scale * X, Oy + Scale * Y, W * Scale, H * Scale);
    };
    const auto Label = [&](const FString& String, float X, float Y, float Height, FLinearColor Color)
    {
        FSlateFontInfo Font = GEngine->GetLargeFont()->GetLegacySlateFontInfo();
        Font.Size = FMath::Max(1, FMath::RoundToInt(Height * Scale * .64f));
        FCanvasTextItem Item(FVector2D(Ox + X * Scale, Oy + Y * Scale), FText::FromString(String), Font, Color);
        Item.bCentreX = Item.bCentreY = true;
        Canvas->DrawItem(Item);
    };

    float MouseX = 0, MouseY = 0;
    const bool bMouse = PlayerOwner->GetMousePosition(MouseX, MouseY);
    MouseX = (MouseX - Ox) / Scale;
    MouseY = (MouseY - Oy) / Scale;
    const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
    int32 Hover = INDEX_NONE;
    for (int32 I = 0; I < Noon::PhaseCount; ++I)
    {
        if (bMouse && FMath::Abs(MouseX - (240 + 240 * I)) < 115 && MouseY > 548 && MouseY < 618)
            Hover = I;
        if (PlayerOwner->WasInputKeyJustPressed(Keys[I]) ||
            (I == Hover && PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton)))
            PreviewIndex = I;
    }

#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("NoonCapturePhases")))
    {
        const int32 Frame = FMath::FloorToInt(GetWorld()->GetTimeSeconds() * 2.f);
        if (Frame > 0 && Frame <= Noon::PhaseCount && LastCapture != Frame)
        {
            LastCapture = Frame;
            PreviewIndex = Frame - 1;
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Noon%d.png"), Frame), false, false);
        }
    }
#endif
    const FLight& Light = Lights[PreviewIndex];
    const FLinearColor Sky = Ink(Light.Sky), Horizon = Ink(Light.Horizon);
    const FLinearColor Disc = Ink(Light.Disc), Ridge = Ink(Light.Ridge), Ground = Ink(Light.Ground);
    const FLinearColor Cream = Ink(TEXT("FFF0CB")), Gold = Ink(TEXT("FFBF62"));
    for (int32 Y = 0; Y < 456; Y += 2)
        Rect(0, Y, 1200, 2.5f, FMath::Lerp(Sky, Horizon, FMath::Square(Y / 456.f)));

    if (Noon::Order[PreviewIndex] == Noon::EPhase::Midnight)
    {
        FRandomStream Stars(721);
        for (int32 I = 0; I < 125; ++I)
        {
            const float X = Stars.FRandRange(5,1195), Y = Stars.FRandRange(6,360);
            Rect(X, Y, 2, 2, Cream);
            if (I % 9 == 0) { Rect(X - 2, Y, 6, 1, Cream); Rect(X, Y - 3, 1, 7, Cream); }
        }
    }

    const auto Circle = [&](int Radius, FLinearColor Color)
    {
        for (int32 Y = -Radius; Y < Radius; ++Y)
        {
            const float X = FMath::Sqrt(float(Radius * Radius - Y * Y));
            Rect(Light.X - X, Light.Y + Y, 2 * X, 1.f, Color);
        }
    };
    FLinearColor Glow = Disc;
    Glow.A = 0.095f;
    Circle(119, Glow);
    Circle(95, Glow);
    Circle(74, Disc);

    // Flat-topped ridges and two rock spires frame the changing sky.
    for (int32 X = 0; X < 1200; X += 3)
    {
        const auto Mesa = [X](float Center, float Width, float Height)
        {
            const float D = FMath::Abs(X - Center);
            return Height * FMath::Clamp(1.f - (D - Width) / 13.f, 0.f, 1.f)
                + 43 * FMath::Clamp(1.f - D / (Width + 125), 0.f, 1.f);
        };
        const float FarY = 410 + 11 * FMath::Sin(X * .024f) + 4 * FMath::Sin(X * .08f)
            - Mesa(218, 65, 83) - Mesa(340, 15, 59) - Mesa(960, 34, 102) - Mesa(1034, 17, 78);
        Rect(X, FarY, 3.5f, 475 - FarY, Ridge);
        const float FrontY = 466 + 7 * FMath::Sin(X * .021f) - 125 * FMath::Pow(FMath::Abs(X - 600) / 600.f, 4.f);
        Rect(X, FrontY, 3.5f, 505 - FrontY, Ground);
    }
    const auto Cactus = [&](float X, float Y, float S)
    {
        Rect(X, Y, 14*S, 145*S, Ground);
        Rect(X-27*S, Y+44*S, 11*S, 38*S, Ground);
        Rect(X-25*S, Y+74*S, 28*S, 12*S, Ground);
        Rect(X+32*S, Y+19*S, 11*S, 41*S, Ground);
        Rect(X+11*S, Y+51*S, 30*S, 12*S, Ground);
    };
    Cactus(99, 255, 1.38f);
    Cactus(1089, 323, .85f);
    Cactus(905, 402, .5f);
    Rect(0, 500, 1200, 175, Ground);
    Label(TEXT("It‘sHighNoon"), 163, 55, 42, Cream);
    Label(FString::Printf(TEXT("0%d   /   04"), PreviewIndex + 1), 1090, 55, 27, Cream);
    Label(Noon::Name(Noon::Order[PreviewIndex]), 600, 503, 44, Cream);
    for (int32 I = 0; I < Noon::PhaseCount; ++I)
    {
        const float X = 240.f + 240 * I;
        const bool Selected = PreviewIndex == I;
        Rect(X - 115, 548, 230, 70, Selected ? Gold : FMath::Lerp(Ground, Cream, Hover == I ? .18f : .045f));
        Label(FString::Printf(TEXT("%d    %s"), I + 1, Noon::Name(Noon::Order[I])),
              X, 582, 27, Selected ? Ground : Cream);
    }
    Label(TEXT("时段预览     /     点击切换或按数字键 1 – 4"), 600, 646, 18, Cream);
}
