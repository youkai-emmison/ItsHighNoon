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
        if (BookTab == INDEX_NONE && Click && Over(1046,556,220,58)) BookTab=0;
        else if (BookTab == INDEX_NONE && ((Click && Over(600, 557, 340, 66)) || PlayerOwner->WasInputKeyJustPressed(EKeys::Enter)))
            Mode->StartMatch();
    }
    else if (Game.Stage == EStage::Planning)
    {
        const bool bRight = PlayerOwner->WasInputKeyJustPressed(EKeys::RightMouseButton);
        const bool bCancel = PlayerOwner->WasInputKeyJustPressed(EKeys::Escape);
        if (!bMouse || bCancel || (bRight && Drag.Active())) Drag.Cancel();
        else if (bRight)
        {
            const int32 Index = FDrag::Hit(Game.Plan.Num(), MouseX, MouseY);
            if (Index != INDEX_NONE) Game.Edit(ETactic::Wait, Index, INDEX_NONE);
        }
        else if (Click && Over(1037,589,250,62)) Game.Lock();
        else if (Click && Over(1037,535,250,34)) Game.ClearPlan();
        else
        {
            if (Click) Drag.Press(Game, MouseX, MouseY);
            if (PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton)) Drag.Release(Game, MouseX, MouseY);
            else if (!PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton)) Drag.Cancel();
        }
    }
    if (Game.Stage != EStage::Planning) Drag.Cancel();

#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("NoonCaptureMatch")))
    {
        const float Seconds = GetWorld()->GetTimeSeconds();
        constexpr float Times[] = { .2f, .55f, 2.1f, 3.42f, 3.72f, 5.f, 5.5f, 6.f, 6.5f, 7.f, 7.6f, 8.9f, 10.1f, 11.1f };
        if (LastCapture < UE_ARRAY_COUNT(Times) && Seconds >= Times[LastCapture])
        {
            ++LastCapture;
            if (LastCapture == 2) Game.Start(842);
            const auto Append = [&](int32 I)
            {
                Drag.Press(Game, FDrag::CardX(I), 570);
                Drag.Release(Game, 1080,470);
            };
            if (LastCapture == 7)
            {
                Append(2); Append(0); Append(1); Append(0);
            }
            if (LastCapture == 8)
            {
                Drag.Press(Game, 470,470);
                Drag.Release(Game,146,470);
                Game.Advance(30 - Game.Elapsed);
            }
            if (LastCapture == 9)
            {
                Drag.Press(Game, FDrag::CardX(1),570);
                MouseX = 730;
                MouseY = 483;
            }
            if (LastCapture == 10) Game.Lock();
            if (LastCapture == 14)
            {
                while (Game.Stage == EStage::Playback) Game.Advance(.1);
                Game.Advance(4.5);
            }
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Plan%02d.png"), LastCapture), false, false);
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
    const bool Live = Game.Stage == EStage::Planning;
    const bool Playing = Game.Stage == EStage::Playback;
    const bool Spinning = Game.Stage == EStage::Spin;
    const bool Ready = Game.Stage == EStage::Ready;
    const bool Finished = Game.Stage == EStage::Finished;
    const float T = float(Game.Elapsed);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("NoonGallery")))
    {
        const int32 Page = int32(GetWorld()->GetTimeSeconds()*2);
        if (Page >= 1 && Page <= 6 && LastCapture != Page)
        {
            LastCapture = Page;
            BookHero = Page > 3 ? EHero::Witch : EHero::King;
            BookTab = (Page-1)%3;
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Book%d.png"),Page), false, false);
        }
    }
#endif
    if (BookTab != INDEX_NONE)
    {
        Rect(0,0,1200,675,Ink(TEXT("181622")));
        const FLinearColor Paper = Ink(TEXT("332938"));
        const bool King = BookHero == EHero::King;
        const FLinearColor InkColor = King ? Gold : Mint;
        const auto Button = [&](float X, float Y, float W, const TCHAR* Title, bool Selected)
        {
            const bool Hit = Over(X,Y,W,46);
            Box(X,Y,W,46,Selected ? InkColor : Hit ? Copper : Paper);
            Label(Title,X,Y,22,Selected ? Dark : Cream);
            return Click && Hit;
        };
        if (Button(102,44,148,TEXT("King"),King)) BookHero = EHero::King;
        if (Button(268,44,158,TEXT("独眼女巫"),!King)) BookHero = EHero::Witch;
        Label(FString::Printf(TEXT("生命上限  %d     /     起始牌组  %d 张"),Life(BookHero),Starter(BookHero).Num()),594,44,23,Cream);
        if (Button(1096,44,150,TEXT("返回"),false) || PlayerOwner->WasInputKeyJustPressed(EKeys::BackSpace))
        {
            BookTab = INDEX_NONE;
            return;
        }
        Label(King ? TEXT("好运    每打出一张牌掷 1d20，结果不超过牌面点数与运势修正之和时触发。") :
            TEXT("解梦    每 2 点进度揭示对手的下一张牌，最多 8 点，每轮重新积累。"),600,102,23,InkColor);
        const TCHAR* Tabs[] = { TEXT("起始牌"), TEXT("扩展牌"), TEXT("终结技与特殊牌") };
        for (int32 I=0; I<3; ++I)
            if (Button(398+202*I,158,190,Tabs[I],BookTab==I)) BookTab=I;
        TArray<ECard> PageCards;
        for (const FSpec& Entry : CardCatalog)
        {
            const int32 Group = Entry.Copies ? 0 : (Entry.Id==ECard::Abyss || Entry.Id==ECard::Joker || Entry.Id==ECard::Sleep ? 2 : 1);
            if (Entry.Owner == BookHero && Group == BookTab) PageCards.Add(Entry.Id);
        }
        for (int32 N=0; N<PageCards.Num(); ++N)
        {
            const FSpec& Info = Spec(PageCards[N]);
            const int32 Columns = PageCards.Num()==5 ? 3 : 4;
            const int32 InRow = FMath::Min(Columns,PageCards.Num()-(N/Columns)*Columns);
            const float X = 600 + (N%Columns-(InRow-1)*.5f)*291;
            const float Y = PageCards.Num()<=4 ? 405 : 301+(N/Columns)*218;
            Box(X,Y,272,204,Paper);
            Rect(X-129,Y-102,258,3,InkColor);
            Label(Info.Title,X-20,Y-69,27,Cream);
            const FString Price = Info.Cost>=0 ? FString::Printf(TEXT("%d 点"),Info.Cost) :
                Info.Id==ECard::Sleep ? FString(TEXT("待定")) : FString(TEXT("—"));
            Label(Price,X+98,Y-69,20,InkColor);
            const FString Type = Info.Copies ? FString::Printf(TEXT("%s    × %d"),Info.Type,Info.Copies) : FString(Info.Type);
            Label(Type,X,Y-33,18,InkColor);
            Rect(X-114,Y-13,228,1,Copper);
            TArray<FString> Lines;
            FString(Info.Effect).ParseIntoArrayLines(Lines);
            for (int32 Line=0; Line<Lines.Num(); ++Line)
                Label(Lines[Line],X,Y+6+Line*23,19,Cream);
        }
        Label(King ? TEXT("每损失 7 点生命，运势 +1，最多 +6。一路顺风每层再加 3，最多 +9。") :
            TEXT("解梦进度不会因揭示而减少。已揭示张数以本轮实际看到的行动为准。"),600,651,19,Cream);
        return;
    }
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
        Label(Ready ? TEXT("单人对决     /     四回合     /     排牌 60 秒") :
            FString::Printf(TEXT("你的生命  %d      对手生命  %d"), Game.Player.Health, Game.Bot.Health), 600, 303, 24, Cream);
        Label(Ready ? TEXT("每轮重抽 7 – 12 点，午时点数翻至三倍") : Game.Notice, 600, 485, 24, Cream);
        Box(600, 557, 340, 66, Over(600, 557, 340, 66) ? Cream : Gold);
        Label(Ready ? TEXT("开始对决") : TEXT("再来一局"), 600, 555, 32, Dark);
        Box(1046,556,220,58,Over(1046,556,220,58) ? Copper : Dark);
        Label(TEXT("角色与卡牌"),1046,555,24,Cream);
        Label(TEXT("测试牌组    /    点击按钮或按 Enter"), 600, 630, 20, Cream);
        return;
    }

    const FStageView View{ Canvas, Ox, Oy, Scale };
    const bool ShowStage = Playing || (Live && T >= .86f);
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
        (Playing ? FString::Printf(TEXT("自动结算    %d / %d"), Game.Beat+1, Game.Count()) :
            FString::Printf(TEXT("排牌中    ·    已排 %d 张"), Game.Plan.Num()));
    Label(Intent, 600, 124, 21, Cream);

    if (Spinning || (Live && T < .86f))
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
            Label(TEXT("点数揭晓后开始排牌，限时 60 秒"), 600, 573, 22, Cream);
            Rect(400, 620, 400, 4, Dark);
            Rect(400, 620, 400 * T / FMatch::SpinSeconds, 4, Gold);
            return;
        }
    }
    const FLinearColor Colors[] = { Coral, Mint, Gold };
    const FLinearColor Muted = Ink(TEXT("AA9495"));
    const FLinearColor Wood = Ink(TEXT("382939"));
    const auto Row = [&](const TArray<ETactic>& Cards, float Y, const TCHAR* Title, FLinearColor Tint)
    {
        Box(600,Y,1136,74,Dark);
        Label(Title,88,Y,22,Tint);
        Rect(135,Y-22,1,44,Copper);
        const int32 N = Cards.Num();
        const float Pitch = FDrag::Pitch(Playing ? Game.Count() : N);
        if (N == 0) Label(Playing ? TEXT("本轮未排牌") : TEXT("将下方手牌拖到这里，按从左到右的顺序出牌"),639,Y,24,Cream);
        for (int32 I=0; I<N; ++I)
        {
            const int32 Card = int32(Cards[I]);
            const bool Past = Playing && I < Game.Beat;
            const bool Current = Playing && Game.Beat == I;
            const bool Hover = !Playing && FDrag::Hit(N,MouseX,MouseY) == I;
            const FLinearColor Edge = Past || (!Playing && Drag.Source == I) ? Muted : Colors[Card];
            const float X = FDrag::Left + (I+.5f)*Pitch;
            const float W = Pitch-4;
            Box(X,Y,W,58,Current ? Cream : Edge);
            if (!Current) Box(X,Y,W-3,55,Hover ? Ground : Wood);
            const FLinearColor TextColor = Current ? Dark : Edge;
            const FString TitleText = Moves[Card].Title;
            if (Pitch >= 94)
            {
                Label(Text(I+1),X-Pitch*.31f,Y,18,TextColor);
                Label(TitleText,X+Pitch*.10f,Y,24,TextColor);
            }
            else
            {
                Label(Text(I+1),X,Y-12,16,TextColor);
                Label(Pitch >= 46 ? TitleText : TitleText.Left(1),X,Y+10,20,TextColor);
            }
        }
        if (Drag.Active() && !Playing && FDrag::InRow(MouseX,MouseY))
            Rect(FDrag::Left + Pitch * FDrag::Gap(N,MouseX)-2,Y-32,4,64,Gold);
    };

    if (Playing)
    {
        Row(Game.Plan,493,TEXT("你"),Mint);
        Row(Game.Opponent,577,TEXT("对手"),Coral);
        const auto Result = [&](bool bPlayer)
        {
            const ETactic Card = Game.Current(bPlayer);
            if (Card == ETactic::Wait) return FString(TEXT("等待"));
            const FString Title = Moves[int32(Card)].Title;
            if (!Game.bApplied) return Title;
            if (Card == ETactic::Attack) return FString::Printf(TEXT("进攻  ·  伤害 %d"), bPlayer ? Game.LostBot : Game.LostPlayer);
            return Card == ETactic::Guard ? FString(TEXT("防御  ·  护盾 +2")) : FString(TEXT("蓄力  ·  下次 +5"));
        };
        Box(600,290,414,100,Dark);
        Label(TEXT("你"),476,268,20,Mint);
        Label(TEXT("对手"),724,268,20,Coral);
        Label(TEXT("VS"),600,295,25,Gold);
        Label(Result(true),488,309,23,Cream);
        Label(Result(false),712,309,23,Cream);
        Label(TEXT("自动结算中    /    同组先处理防御和蓄力，再结算攻击"),600,644,21,Cream);
        return;
    }
    Row(Game.Plan,471,TEXT("序列"),Gold);
    for (int32 I=0; I<UE_ARRAY_COUNT(Moves); ++I)
    {
        const float X = FDrag::CardX(I);
        const auto& Move = Moves[I];
        const bool Allowed = Game.Player.Points >= Move.Cost;
        const bool Hot = Over(X,572,268,106) && Allowed && !Drag.Active();
        const FLinearColor Edge = Allowed ? Colors[I] : Muted;
        Box(X,572,268,106,Edge);
        Box(X,572,263,101,Hot ? Wood : Dark);
        Label(Move.Title,X,551,31,Edge);
        Dot(X+97,549,19,Edge);
        Label(Text(Move.Cost),X+97,549,23,Dark);
        Label(Allowed ? Move.Detail : TEXT("点数不足"),X,596,21,Allowed ? Cream : Muted);
    }
    Box(1037,535,250,34,Over(1037,535,250,34) ? Wood : Dark);
    Label(TEXT("清空序列"),1037,534,20,Game.Plan.IsEmpty() ? Muted : Cream);
    Box(1037,589,250,62,Over(1037,589,250,62) ? Cream : Gold);
    Label(TEXT("开始战斗"),1037,588,28,Dark);
    const FString Help = Drag.Active() ? TEXT("松开插入序列    /    拖回手牌区撤回    /    右键取消") :
        TEXT("拖动排牌或调序    /    右键撤回    /    燃绳耗尽后自动开战");
    Label(Game.Notice.IsEmpty() ? Help : Game.Notice,600,649,20,Game.Notice.IsEmpty() ? Cream : Coral);
    if (Drag.Active())
    {
        const int32 I = int32(Drag.Held);
        const float X = FMath::Clamp(MouseX,75.f,1125.f);
        const float Y = FMath::Clamp(MouseY-43,31.f,640.f);
        Box(X,Y,144,56,Colors[I]);
        Label(FString::Printf(TEXT("%s   ·   %d"),Moves[I].Title,Moves[I].Cost),X,Y,25,Dark);
    }
}
