#include "NoonGameMode.h"
#include "NoonRules.h"
#include "NoonStage.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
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
        { TEXT("42234D"), TEXT("FF7840"), TEXT("FFDF8C"), TEXT("783849"), TEXT("2B192D"), 742, 294 },
        { TEXT("0B1331"), TEXT("546DA2"), TEXT("FFFADA"), TEXT("2A3563"), TEXT("101634"), 718, 242 },
        { TEXT("405882"), TEXT("FFB478"), TEXT("FFF3BF"), TEXT("995866"), TEXT("382944"), 468, 339 },
        { TEXT("1675A3"), TEXT("FCE3A6"), TEXT("FFFFDE"), TEXT("BE693D"), TEXT("482635"), 600, 238 }
    };
    static_assert(UE_ARRAY_COUNT(Lights) == Noon::PhaseCount);

    FLinearColor Ink(const TCHAR* Hex)
    {
        return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
    }
}

ANoonGameMode::ANoonGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = nullptr;
    HUDClass = ANoonHUD::StaticClass();
}

void ANoonHUD::BeginPlay()
{
    Super::BeginPlay();
    Duelists = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("DuelArt/Duelists.png"));
    ensureMsgf(Duelists, TEXT("Duelist atlas not staged"));
    PlayerOwner->bShowMouseCursor = true;
    PlayerOwner->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}

void ANoonHUD::DrawHUD()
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
    using namespace Noon;
    ANoonGameMode* Mode = GetWorld()->GetAuthGameMode<ANoonGameMode>();
    if (!Mode) return;
    auto& Game = Mode->Match;
    const auto Over = [&](float X, float Y, float W, float H)
    {
        return bMouse && FMath::Abs(MouseX - X) < W / 2 && FMath::Abs(MouseY - Y) < H / 2;
    };
    const bool Click = PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (Game.Stage == EStage::Ready || Game.Stage == EStage::Finished)
    {
        if ((Click && Over(600, 557, 340, 66)) || PlayerOwner->WasInputKeyJustPressed(EKeys::Enter))
            Mode->StartMatch();
    }
    else if (Game.Stage == EStage::Live)
    {
        const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three };
        for (int32 I = 0; I < UE_ARRAY_COUNT(Moves); ++I)
            if ((Click && Over(284 + 316 * I, 555, 296, 134)) || PlayerOwner->WasInputKeyJustPressed(Keys[I]))
                Game.Play(Moves[I].Action);
    }

#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("NoonCaptureMatch")))
    {
        // Scripted playthrough for visual regression checks, using the same clock and actions.
        const float Seconds = GetWorld()->GetTimeSeconds();
        constexpr float Times[] = { .2f, .55f, 2.1f, 3.42f, 3.72f, 5.4f, 8.8f, 9.2f, 9.6f, 10.f, 10.4f, 10.8f, 11.2f };
        if (LastCapture < UE_ARRAY_COUNT(Times) && Seconds >= Times[LastCapture])
        {
            ++LastCapture;
            if (LastCapture == 2) Game.Start(842);
            if (LastCapture == 6) Game.Play(ETactic::Attack);
            if (LastCapture == 7) while (Game.Player.Points > 1 && Game.Play(ETactic::Guard)) {}
            if (LastCapture == 8 || LastCapture == 9 || LastCapture == 10)
            {
                Game.Advance(FMatch::RoundSeconds - Game.Elapsed + FMatch::SpinSeconds + 1.5);
                if (LastCapture != 10) while (Game.Player.Points > 1 && Game.Play(ETactic::Guard)) {}
            }
            if (LastCapture == 11 || LastCapture == 12)
            {
                Game.Bot.Points = 0; // Hold a stable test pose at mid-round and just before expiry.
                Game.Advance((LastCapture == 11 ? 30. : 59.5) - Game.Elapsed);
            }
            if (LastCapture == 13) Game.Advance(1);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Match%02d.png"), LastCapture), false, false);
        }
    }
#endif
    const int32 PreviewIndex = Game.Round;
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
    const FLinearColor Dark = Ink(TEXT("201926")), Copper = Ink(TEXT("BA7146"));
    const FLinearColor Mint = Ink(TEXT("83DACA")), Coral = Ink(TEXT("FF9471"));
    const auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
    {
        Rect(X - W/2 + 5, Y - H/2, W-10, H, Color);
        Rect(X - W/2, Y - H/2 + 5, W, H-10, Color);
    };
    const auto Dot = [&](float X, float Y, int32 R, FLinearColor Color)
    {
        for (int32 Row = -R; Row < R; ++Row)
        {
            const float Half = FMath::Sqrt(float(R*R) - FMath::Square(Row + .5f));
            Rect(X - Half, Y + Row, 2*Half, 1.1f, Color);
        }
    };
    const auto Text = [&](int32 Number) { return FString::FromInt(Number); };
    const bool Live = Game.Stage == EStage::Live;
    const bool Spinning = Game.Stage == EStage::Spin;
    const bool Ready = Game.Stage == EStage::Ready;
    const bool Finished = Game.Stage == EStage::Finished;
    const float T = float(Game.Elapsed);
    if (Ready || Finished)
    {
        Rect(0, 0, 1200, 675, FLinearColor(.025f, .01f, .022f, .24f));
        Label(Ready ? TEXT("黄 昏   /   子 午   /   黎 明   /   午 时 已 到") : Name(Order[Game.Round]), 600, 86, 26, Cream);
        const FString Result = Game.Outcome == EOutcome::Win ? TEXT("胜 利") :
            (Game.Outcome == EOutcome::Loss ? TEXT("落 败") : TEXT("平 局"));
        const FString Title = Ready ? FString(TEXT("It‘sHighNoon")) : Result;
        Label(Title, 604, 200, 112, Dark);
        Label(Title, 600, 195, 112, Cream);
        Box(600, 304, 460, 54, Dark);
        Label(Ready ? TEXT("单人对决     /     四回合     /     每轮 60 秒") :
            FString::Printf(TEXT("你的生命  %d      对手生命  %d"), Game.Player.Health, Game.Bot.Health), 600, 303, 24, Cream);
        Label(Ready ? TEXT("每轮重抽 7 – 12 点，午时点数翻至三倍") : Game.Notice, 600, 485, 24, Cream);
        Box(600, 557, 340, 66, Over(600, 557, 340, 66) ? Cream : Gold);
        Label(Ready ? TEXT("开始对决") : TEXT("再来一局"), 600, 555, 32, Dark);
        Label(TEXT("测试牌组    /    点击按钮或按 Enter"), 600, 630, 20, Cream);
        return;
    }

    const FStageView View{ Canvas, Ox, Oy, Scale };
    const bool ShowStage = Live && T >= .86f;
    if (ShowStage)
    {
        View.DrawFloor(Order[Game.Round], Ground, Horizon);
        if (Duelists)
        {
            // Equal atlas cells, each positioned by the midpoint between the boot soles.
            const auto Place = [&](float Center, float CellU, float Pivot, float Size)
            {
                const float X = Center - Size * Pivot;
                const float Y = 424 - Size * .985f;
                DrawTexture(Duelists, Ox+X*Scale, Oy+Y*Scale, Size*Scale, Size*Scale,
                    CellU, 0, .5f, 1, FLinearColor::White, BLEND_Translucent);
            };
            Place(265, 0, .453f, 265);
            Place(935, .5f, .466f, 265);
        }
    }
    if (Live) View.DrawFuse(Game.Elapsed, FMatch::RoundSeconds);

    const auto SidePanel = [&](const FSide& Side, float X, const TCHAR* Title, FLinearColor Color)
    {
        Box(X, 102, 396, 96, Dark);
        Label(Title, X - 151, 79, 25, Color);
        Label(FString::Printf(TEXT("生命   %d / %d"), Side.Health, FSide::MaxHealth), X - 44, 79, 23, Cream);
        Rect(X - 173, 99, 230, 7, Ground);
        Rect(X - 173, 99, 230.f * Side.Health / FSide::MaxHealth, 7, Color);
        Label(FString::Printf(TEXT("护盾  %d     蓄力  +%d"), Side.Shield, Side.Boost), X - 89, 127, 20, Cream);
        Rect(X + 80, 69, 1, 66, Copper);
        Label(Spinning ? TEXT("?") : Text(Side.Points), X + 138, 87, 42, Gold);
        Label(TEXT("点数"), X + 138, 126, 18, Cream);
    };
    SidePanel(Game.Player, 226, TEXT("你"), Mint);
    SidePanel(Game.Bot, 974, TEXT("对手"), Coral);
    Box(600, 102, 300, 96, Dark);
    Label(FString::Printf(TEXT("%02d    %s"), Game.Round+1, Name(Order[Game.Round])), 600, 83, 30, Gold);
    const FString Intent = Spinning ? FString(TEXT("抽取点数")) :
        (Game.NextDecision >= FMatch::RoundSeconds ? FString(TEXT("本轮对手不再主动进攻")) :
            FString::Printf(TEXT("对手决策    %d 秒后"), FMath::CeilToInt(Game.NextDecision - Game.Elapsed)));
    Label(Intent, 600, 124, 21, Cream);

    if (Spinning || T < .86f)
    {
        const auto Wheel = [&](const FWheel& W, float X, FLinearColor Tint)
        {
            const float Y = 305;
            const float Progress = Spinning ? FMath::Clamp((T - .75f) / 1.99f, 0.f, 1.f) : 1.f;
            const float Turn = 1.f - FMath::Pow(1.f - Progress, 3.f);
            const float Angle = (12 - W.Selected) * Turn * UE_PI / 3.f;
            Dot(X, Y + 8, 134, Dark);
            Dot(X, Y, 133, Gold);
            Dot(X, Y, 129, Copper);
            Dot(X, Y, 121, Dark);
            Dot(X, Y, 44, Copper);
            Dot(X, Y, 40, Ground);
            Label(Live ? Text(W.Value() * Game.Multiplier()) : (Game.Multiplier() == 3 ? TEXT("×3") : TEXT("×1")),
                X, Y, 37, Gold);
            for (int32 I = 0; I < FWheel::Count; ++I)
            {
                const float A = Angle + I * UE_PI / 3.f;
                const float Px = X + 83 * FMath::Sin(A), Py = Y - 83 * FMath::Cos(A);
                const bool Picked = Progress >= 1 && I == W.Selected;
                Dot(Px, Py, 34, Picked ? Tint : Copper);
                Dot(Px, Py, 30, Ground);
                const float Load = Spinning ? FMath::Clamp((T - I*.11f) / .18f, 0.f, 1.f) : 1.f;
                if (Load <= 0) continue;
                const float Offset = (1-Load) * 32;
                Dot(Px, Py - Offset, 27, Picked ? Tint : Gold);
                Dot(Px, Py - Offset, 24, Copper);
                Dot(Px, Py - Offset, 22, Picked ? Tint : Cream);
                Label(Text(W.Marks[I]), Px, Py - Offset, 27, Dark);
            }
            for (int32 I = 0; I < 15; ++I) Rect(X - 15 + I, 163 + I, 30 - 2*I, 1.3f, Tint);
            if (Live && T < .32f)
            {
                for (int32 J = 0; J < 14; ++J)
                {
                    const float A = J * 2 * UE_PI / 14;
                    const float R = 136 + 100*T;
                    const float L = R + 34 * (1 - T/.32f);
                    DrawLine(Ox + (X + R*FMath::Sin(A))*Scale, Oy + (Y + R*FMath::Cos(A))*Scale,
                        Ox + (X + L*FMath::Sin(A))*Scale, Oy + (Y + L*FMath::Cos(A))*Scale, Gold, 4 * Scale);
                }
            }
        };
        Wheel(Game.Player.Wheel, 286, Mint);
        Wheel(Game.Bot.Wheel, 914, Coral);
        Label(TEXT("VS"), 600, 309, 56, Dark);
        Label(TEXT("VS"), 600, 306, 56, Cream);
        if (Spinning)
        {
            Label(Game.Multiplier() == 3 ? TEXT("决胜轮    /    抽取点数 × 3") : TEXT("双方独立抽取 7 – 12 点"), 600, 518, 32, Gold);
            Label(TEXT("点数揭晓后立即开局，演出不占用对战时间"), 600, 573, 22, Cream);
            Rect(400, 620, 400, 4, Dark);
            Rect(400, 620, 400 * T / FMatch::SpinSeconds, 4, Gold);
            return;
        }
    }
    Box(600, 450, 576, 46, Dark);
    Label(T < .86f ? FString::Printf(TEXT("你  %d 点       对手  %d 点"), Game.Player.Wheel.Value()*Game.Multiplier(),
        Game.Bot.Wheel.Value()*Game.Multiplier()) : Game.Notice, 600, 449, 24, Cream);
    const FLinearColor Colors[] = { Coral, Mint, Gold };
    for (int32 I = 0; I < UE_ARRAY_COUNT(Moves); ++I)
    {
        const float X = 284 + 316 * I;
        const auto& Move = Moves[I];
        const bool Allowed = Game.CanPlay(Move.Action);
        const bool Hot = Over(X, 555, 296, 134) && Allowed;
        const auto Edge = Allowed ? Colors[I] : Ink(TEXT("908084"));
        Box(X, 555, 296, 134, Edge);
        Box(X, 555, 290, 128, Hot ? Ground : Dark);
        Label(Text(I+1), X - 115, 520, 22, Edge);
        Label(Move.Title, X, 532, 36, Edge);
        Dot(X + 107, 524, 22, Edge);
        Label(Text(Move.Cost), X + 107, 524, 26, Dark);
        FString Info = Move.Detail;
        if (!Allowed) Info = Game.Player.Points < Move.Cost ? TEXT("点数不足") : TEXT("已蓄力");
        Label(Info, X, 586, 23, Allowed ? Cream : Edge);
    }
    Label(TEXT("测试牌组    /    点击或按 1 – 3 出牌    /    余点不保留"), 600, 648, 19, Cream);
}
