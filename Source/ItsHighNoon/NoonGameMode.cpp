#include "NoonGameMode.h"
#include "NoonRules.h"
#include "NoonStage.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputKeyEventArgs.h"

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
    FImage Atlas;
    if (FImageUtils::LoadImage(*(FPaths::ProjectContentDir() / TEXT("DuelArt/Duelists.png")),Atlas))
    {
        Atlas.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        Duelists=FImageUtils::CreateTexture2DFromImage(Atlas);
        for (FColor& Pixel : Atlas.AsBGRA8()) Pixel.R=Pixel.G=Pixel.B=255;
        FlashMask=FImageUtils::CreateTexture2DFromImage(Atlas);
    }
    ensureMsgf(Duelists && FlashMask, TEXT("Duelist atlas not staged"));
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
    const auto Toggle = [](EHero& Who){ Who = Who==EHero::King ? EHero::Witch : EHero::King; };
    const auto KnownX = [](int32 I){ return 450.f+150*(I%3); };
    const auto KnownY = [](int32 I){ return 233.f+41*(I/3); };
    // Consume a single press before handling clicks or Enter on the destination screen.
    if (PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        if (BookTab==INDEX_NONE && Game.Stage==EStage::Ready)
        {
            UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
            return;
        }
        BookTab=INDEX_NONE;
        Drag.Cancel();
        Mode->ReturnHome();
    }
    else if (Game.Stage == EStage::Ready || Game.Stage == EStage::Finished)
    {
        if (BookTab==INDEX_NONE)
        {
            if (Click && Over(1046,556,220,58)) { BookTab=0; BookHero=Human; }
            else if (Click && Over(375,405,370,82)) Toggle(Human);
            else if (Click && Over(825,405,370,82)) Toggle(Rival);
            else if ((Click && Over(600,557,340,66)) || PlayerOwner->WasInputKeyJustPressed(EKeys::Enter))
                Mode->StartMatch(Human,Rival);
        }
    }
    else if (Game.Stage == EStage::Planning && Mode->EyeRemaining<=0 && Game.WheelRemaining<=0)
    {
        const bool HadMist=Mode->HasMist();
        const bool bRight = PlayerOwner->WasInputKeyJustPressed(EKeys::RightMouseButton);
        if (!bMouse || (bRight && Drag.Active())) Drag.Cancel();
        else if (bRight)
        {
            const int32 Index = FDrag::Hit(Game.Player().Plan.Num(),MouseX,MouseY);
            if (Index!=INDEX_NONE) Game.Edit(INDEX_NONE,Index,INDEX_NONE);
        }
        else if (Click && Over(1037,609,250,45)) Game.Lock();
        else if (Click && Over(1037,566,250,31)) Game.ClearPlan();
        else if (Click && Over(1037,531,250,34)) { Drag.Cancel(); Game.Activate(Game.Player()); }
        else
        {
            if (Click)
            {
                if (Game.Player().Ultimate && Game.Player().Hero==EHero::Witch)
                    for (int32 I=0; I<3; ++I)
                        if (Over(KnownX(I),KnownY(I),146,39)) Game.Choose(I);
                Drag.Press(Game, MouseX, MouseY);
            }
            if (PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton)) Drag.Release(Game,MouseX,MouseY);
            else if (!PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton)) Drag.Cancel();
        }
        if (!HadMist && Mode->HasMist()) { Drag.Cancel(); Mode->BeginAwakening(); }
    }
    if (Game.Stage != EStage::Planning) Drag.Cancel();

#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("NoonDrawCheck")))
    {
        const int Frame=LastCapture++-12;
        if(Frame>=4)
        {
            UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
            return;
        }
        if(Frame>=0)
        {
            Game.Start(37,EHero::Witch,EHero::King);
            Game.Advance(4.);
            auto& User=Game.Player();
            User.Budget=12;
            User.Deck={ECard::WStrike,ECard::WGuard,ECard::Rem,ECard::Awake,ECard::Meditation};
            User.Draft({},Game.Bot().Plan.Num());
            for(int I=0;I<5;++I) Game.Edit(I,INDEX_NONE,I);
            if(Frame>=1) Game.Edit(INDEX_NONE,0,1);
            if(Frame==1) Game.Edit(INDEX_NONE,1,INDEX_NONE);
            if(Frame==2) Game.ClearPlan();
            if(Frame==3) Game.Lock();
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("DrawCheck%d.png"),Frame),false,false);
        }
    }
    // Compare AI-only ultimates and the same match with a local ultimate, for every pairing.
    if(FParse::Param(FCommandLine::Get(),TEXT("NoonPerspectiveCheck")))
    {
        const int Case=LastCapture++-12;
        if(Case>=8)
        {
            UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
            return;
        }
        if(Case>=0)
        {
            Mode->ReturnHome();
            Game.Start(37,Case&2?EHero::Witch:EHero::King,Case&1?EHero::Witch:EHero::King);
            Game.Round=3;
            Game.Advance(4.);
            if(Case>=4)
            {
                Game.Activate(Game.Player());
                Game.Advance(4.);
                if(Mode->HasMist()) Mode->MistTime=1.f;
            }
            Game.Lock();
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Perspective%d.png"),Case),false,false);
        }
    }
    const bool KingMovie=FParse::Param(FCommandLine::Get(),TEXT("NoonKingReel"));
    if(KingMovie || FParse::Param(FCommandLine::Get(),TEXT("NoonKingCheck")))
    {
        const int Frame=LastCapture++ - 12;
        constexpr double Samples[]={.4,2.53,3.78,4.45,5.64,6.94,8.48,9.89,10.38,10.53,10.73,13.16,
            15.6,16.66,17.03,17.33,19.29,22.34,23.19,24.09,26.89,28.98,2.49,2.49,3.45,3.45};
        if(Frame>=(KingMovie?882:int32(UE_ARRAY_COUNT(Samples))))
        {
            UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
            return;
        }
        if(Frame>=0)
        {
            const double Seconds=KingMovie?Frame/30.:Samples[Frame];
            const ECard Prize=KingMovie || Frame<22 ? ECard::Joker : Frame%2 ? ECard::Bomb : ECard::Straight;
            Game.Start(31,EHero::King,EHero::King);
            Game.Round=3;
            Game.Advance(4);
            Game.Player().Health=2;
            Game.Player().Ultimate=true;
            auto& King=static_cast<FKingCharacter&>(Game.Player());
            King.Reward=Prize;
            King.Joker=Prize==ECard::Joker;
            if(!King.Joker) Game.Player().Badges.Add(Prize);
            Game.WheelRemaining=FMatch::WheelSeconds;
            Game.Advance(FMath::Min(4.,Seconds));
            if(Seconds>=4)
            {
                Game.Stage=EStage::Playback;
                Game.Player().Plan={{ECard::Straight},{ECard::Bomb},{ECard::KStrike,0,0,true},{ECard::Bluff},
                    {ECard::AllIn},{ECard::Royal},{ECard::Roulette,0,0,true},{ECard::Castle},{ECard::KGuard}};
                Game.Bot().Plan={{ECard::KGuard},{ECard::Straight},{ECard::KGuard},{ECard::KGuard},
                    {ECard::Castle},{ECard::KGuard},{ECard::KStrike},{ECard::KStrike}};
                Game.Player().Points=Game.Bot().Points=0;
                Game.BeginBeat();
                Game.Advance(Seconds-4);
            }
            const FString Path=KingMovie?FString::Printf(TEXT("KingFilm%04d.png"),Frame):FString::Printf(TEXT("KingFx%02d.png"),Frame);
            FScreenshotRequest::RequestScreenshot(Path,false,false);
        }
    }
    // Deterministic stage lighting and beats for visual regression and a 30 fps preview.
    const bool Reel=FParse::Param(FCommandLine::Get(),TEXT("NoonVfxReel"));
    if (Reel || FParse::Param(FCommandLine::Get(),TEXT("NoonVfxCheck")))
    {
        const int32 Frame=LastCapture++ - 12;
        constexpr double Samples[]={.04,.39,.83,1.54,2.28,2.48,2.62,3.55,3.76,3.95,4.60,4.80,5.10,5.93,6.40,7.27,8.70,9.65,
            2.35,3.82,4.8,6.3,7.37,8.92};
        if (Frame>=(Reel?531:int32(UE_ARRAY_COUNT(Samples))))
        {
            UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
            return;
        }
        if (Frame>=0)
        {
            const double Time=Reel ? Frame/30. : Samples[Frame]+(Samples[Frame]>=2?1.25*FMath::FloorToDouble((Samples[Frame]-2)/1.25):0);
            const bool Reverse=!Reel && Frame>=18;
            Game.Start(49,EHero::Witch,Reverse?EHero::Witch:EHero::King);
            Game.Round=3;
            Game.Advance(4.);
            Game.Player().Plan={{ECard::WStrike},{ECard::Nap},{ECard::Rem},{ECard::Notes},{ECard::WGuard},{ECard::Lucid}};
            Game.Bot().Plan={{ECard::Straight},{ECard::Bluff},{ECard::KGuard},{ECard::KStrike},{ECard::Castle},{ECard::KStrike}};
            Game.Player().Hand.Reset();
            Game.Player().Ultimate=true;
            Game.Player().Revealed=Game.Bot().Plan.Num();
            Game.Player().Points=Game.Bot().Points=0;
            static_cast<FWitchCharacter&>(Game.Player()).Dream=4;
            Mode->EyeRemaining=FMath::Max(0.f,Mode->EyeSeconds-float(Time));
            Mode->MistTime=FMath::Max(0.f,float(Time)-Mode->EyeSeconds);
            if(Time>=2)
            {
                Game.Stage=EStage::Playback;
                Game.Elapsed=0;
                if(Reverse)
                    Game.Bot().Plan={{ECard::Meditation,0,1},{ECard::Omen},{ECard::Awake},
                        {ECard::Record},{ECard::Echo},{ECard::WakeUp}};
                Game.Advance(Time-2);
            }
            const FString Path=Reel?FString::Printf(TEXT("Reel%04d.png"),Frame):FString::Printf(TEXT("Vfx%02d.png"),Frame);
            FScreenshotRequest::RequestScreenshot(Path,false,false);
        }
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("NoonEscapeCheck")))
    {
        // Drive the controller's real press/repeat/release path in standalone regression runs.
        const int32 Frame = LastCapture++;
        const int32 Case = Frame/6;
        const auto Send = [&](EInputEvent Event)
        {
            PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape,Event,Event==IE_Released ? 0.f : 1.f));
        };
        if (Frame%6==0 && Case<5)
        {
            if (Case==4) BookTab=0;
            else
            {
                Game.Start(42,Human,Rival);
                if (Case>=1) Game.Advance(4.);
                if (Case==1) { Drag.Held=Game.Player().Hand[0]; Drag.Round=Game.Round; }
                if (Case==2) Game.Lock();
                if (Case==3) Game.Advance(500.);
            }
            Send(IE_Pressed);
        }
        if (Frame%6==1) Send(IE_Repeat);
        if (Frame%6==3) Send(IE_Released);
        if (Frame%6==5)
        {
            const bool Home = Game.Stage==EStage::Ready && BookTab==INDEX_NONE && !Drag.Active()
                && Game.Player().Hand.IsEmpty() && Game.Bot().Plan.IsEmpty() && Game.Elapsed==0.;
            UE_LOG(LogTemp,Display,TEXT("NoonEscapeCheck case %d home=%d"),Case,int32(Home));
        }
        if (Frame==30) Send(IE_Pressed);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("NoonCaptureMatch")))
    {
        const int32 Page = int32(GetWorld()->GetTimeSeconds()*1.6f);
        if (Page>=1 && Page<=10 && LastCapture!=Page)
        {
            LastCapture=Page;
            if (Page==2 || Page==6 || Page==9)
            {
                Game.Start(38+Page,Page==2 ? EHero::King : EHero::Witch,Page==2 ? EHero::Witch : EHero::King);
                if (Page>=6) Game.Round=3;
                Game.Advance(4.);
            }
            if (Page==3 || Page==7 || Page==9)
            {
                if (Page==7) { Game.Activate(Game.Player()); Game.Choose(0); }
                for (int32 I=0; I<4; ++I)
                {
                    const auto& P=Game.Player();
                    const int32 H=P.Hand.IndexOfByPredicate([&](int32 Slot)
                    {
                        return P.Cost(P.Deck[Slot])<=P.Points && (Page!=9 || DreamGain(P.Deck[Slot])>0);
                    });
                    if (H==INDEX_NONE) break;
                    Drag.Press(Game,FDrag::CardX(H,P.Hand.Num()),570);
                    Drag.Release(Game,1149,470);
                }
            }
            if (Page==4 || Page==8) Game.Lock();
            if (Page==10)
            {
                Game.Start(15,EHero::King,EHero::King);
                Game.Round=3;
                Game.Advance(4.);
                Game.Activate(Game.Player());
            }
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Heroes%02d.png"),Page),false,false);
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
        Label(FString::Printf(TEXT("生命上限  %d     /     起始 %d 张  ·  完整 %d 张"),Life(BookHero),Starter(BookHero).Num(),FullDeck(BookHero).Num()),670,44,22,Cream);
        if (Button(1096,44,150,TEXT("Esc  返回"),false) || PlayerOwner->WasInputKeyJustPressed(EKeys::BackSpace))
        {
            BookTab = INDEX_NONE;
            return;
        }
        Label(King ? TEXT("好运    排牌时检定 1d20，结果不超过牌面点数与运势之和时触发。掷出 20 必定失败。") :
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
                FString(TEXT("—"));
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
            FString::Printf(TEXT("你的生命  %d      对手生命  %d"), Game.Player().Health, Game.Bot().Health), 600, 303, 24, Cream);
        Label(Ready ? TEXT("每轮重抽 7 – 12 点，午时点数翻至三倍") : Game.Notice, 600, 485, 24, Cream);
        Box(600, 557, 340, 66, Over(600, 557, 340, 66) ? Cream : Gold);
        Label(Ready ? TEXT("开始对决") : TEXT("再来一局"), 600, 555, 32, Dark);
        Box(1046,556,220,58,Over(1046,556,220,58) ? Copper : Dark);
        Label(TEXT("角色与卡牌"),1046,555,24,Cream);
        for (int32 I=0; I<2; ++I)
        {
            const float X=I ? 825 : 375;
            const EHero Choice=I ? Rival : Human;
            const auto Tint=I ? Coral : Mint;
            Box(X,405,370,82,Tint);
            Box(X,405,366,78,Over(X,405,370,82) ? Ground : Dark);
            Label(FString::Printf(TEXT("%s    ·    %s"),I ? TEXT("对手") : TEXT("你"),HeroName(Choice)),X,389,24,Tint);
            Label(FString::Printf(TEXT("生命 %d    /    %d 张牌    /    点击切换"),Life(Choice),FullDeck(Choice).Num()),X,423,18,Cream);
        }
        Label(Ready ? TEXT("Enter  开始对决    /    Esc  退出游戏") : TEXT("Enter  再来一局    /    Esc  返回首页"), 600, 630, 20, Cream);
        return;
    }

    const FStageView View{ Canvas, Ox, Oy, Scale };
    // Keep the new hand and status indicators concealed until the pointer stops.
    if(Game.LocalUltimate()==ECard::Abyss && Game.WheelRemaining>0)
    {
        View.DrawCasino(Game);
        return;
    }
    const auto DrawMist=[&]()
    {
        if (Game.LocalUltimate()==ECard::Abyss) View.DrawCasino(Game);
        if (Mode->HasMist()) View.DrawAwakening(1-Mode->EyeRemaining/Mode->EyeSeconds,Mode->MistTime);
    };
    const bool ShowStage = Playing || (Live && (T >= .86f || Mode->HasMist() || Game.Player().Ultimate));
    if (ShowStage)
    {
        View.DrawFloor(Order[Game.Round], Ground, Horizon);
        if (Playing) View.DrawCombat(Game,true);
        if (Duelists)
        {
            // Equal atlas cells, each positioned by the midpoint between the boot soles.
            const auto Place = [&](float Center, bool bLeft, EHero Hero, float Size)
            {
                const bool Witch=Hero==EHero::Witch;
                const bool Flip=bLeft!=Witch;
                const float Foot=Witch ? .453f : .466f;
                const float Pivot=Flip ? 1.f-Foot : Foot;
                const float CellU=(Witch ? 0.f : .5f)+(Flip ? .5f : 0.f);
                const FPose Pose=CombatPose(Game,bLeft);
                const float X = Center + Pose.Offset - Size * Pivot;
                const float Y = 424 - Size * .985f;
                DrawTexture(Duelists, Ox+X*Scale, Oy+Y*Scale, Size*Scale, Size*Scale,
                    CellU, 0, Flip ? -.5f : .5f, 1, FLinearColor::White, BLEND_Translucent);
                if (FlashMask && Pose.Flash>0)
                    DrawTexture(FlashMask,Ox+X*Scale,Oy+Y*Scale,Size*Scale,Size*Scale,
                        CellU,0,Flip ? -.5f : .5f,1,FLinearColor(1,1,1,Pose.Flash),BLEND_Translucent);
            };
            Place(265,true,Game.Player().Hero,265);
            Place(935,false,Game.Bot().Hero,265);
        }
        if (Playing) View.DrawCombat(Game,false);
        View.DrawKing(Game);
    }
    if (Live) View.DrawFuse(Game.Elapsed, FMatch::RoundSeconds);

    const auto SidePanel = [&](const FCharacter& Side, float X, const TCHAR* Title, FLinearColor Color)
    {
        const bool Pending=Side.Reviving && T<FMatch::BeatSeconds+.96;
        const int32 HP=Pending?0:Side.Health;
        Box(X,88,396,88,Dark);
        Label(FString::Printf(TEXT("%s  ·  %s"),Title,HeroName(Side.Hero)),X-123,66,21,Color);
        Label(FString::Printf(TEXT("%d / %d"),HP,Side.MaxHealth),X+8,66,21,Cream);
        Rect(X-173,84,230,7,Ground);
        Rect(X-173,84,230.f*HP/Side.MaxHealth,7,Color);
        const bool IsHuman=&Side==&Game.Player();
        FString Status=FString::Printf(TEXT("格挡 %d"),Side.Shield);
        Status+=TEXT("   ")+Side.Status(!IsHuman && Live,Pending);
        if (Side.Weak) Status+=TEXT("   虚弱");
        Label(Status,X-55,111,18,Cream);
        Rect(X+80,55,1,66,Copper);
        Label(Spinning ? TEXT("?") : Text(IsHuman || Playing ? Side.Points : Side.Budget),X+138,73,42,Gold);
        Label(IsHuman || Playing ? TEXT("剩余点数") : TEXT("本轮点数"),X+138,112,17,Cream);
    };
    SidePanel(Game.Player(), 226, TEXT("你"), Mint);
    SidePanel(Game.Bot(), 974, TEXT("对手"), Coral);
    Box(600, 102, 300, 96, Dark);
    Label(FString::Printf(TEXT("%02d    %s"), Game.Round+1, Name(Order[Game.Round])), 600, 83, 30, Gold);
    const FString Intent = Spinning ? FString(TEXT("抽取点数")) :
        (Playing ? FString::Printf(TEXT("%s    %d / %d"), Game.bBotTurn?TEXT("对手出牌"):TEXT("你出牌"), Game.ActionNumber(), Game.ActionTotal()) :
            FString::Printf(TEXT("排牌中    ·    已排 %d 张"), Game.Player().Plan.Num()));
    Label(Intent, 600, 124, 21, Cream);

    if (Spinning || (Live && !ShowStage))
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
        Wheel(Game.Player().Wheel, 286, Mint);
        Wheel(Game.Bot().Wheel, 914, Coral);
        Label(TEXT("VS"), 600, 309, 56, Dark);
        Label(TEXT("VS"), 600, 306, 56, Cream);
        if (Spinning)
        {
            Label(Game.Multiplier() == 3 ? TEXT("决胜轮    /    抽取点数 × 3") : TEXT("双方独立抽取 7 – 12 点"), 600, 518, 32, Gold);
            Label(TEXT("排牌限时 60 秒    /    Esc 返回首页"), 600, 573, 22, Cream);
            Rect(400, 620, 400, 4, Dark);
            Rect(400, 620, 400 * T / FMatch::SpinSeconds, 4, Gold);
            return;
        }
    }
    const auto& P=Game.Player();
    const auto& AI=Game.Bot();
    const FLinearColor Muted=Ink(TEXT("A99699")), Wood=Ink(TEXT("382939"));
    const auto ColorOf=[&](ECard Id)
    {
        if (IsAttack(Id)) return Coral;
        if (Id==ECard::KGuard || Id==ECard::WGuard || Id==ECard::Castle) return Mint;
        return Gold;
    };
    const auto Row = [&](const TArray<FAction>& Actions, float Y, const TCHAR* Title, FLinearColor Tint)
    {
        Box(600,Y,1136,74,Dark);
        Label(Title,88,Y,22,Tint);
        Rect(135,Y-22,1,44,Copper);
        const int32 N=Actions.Num();
        const float Pitch=FDrag::Pitch(Playing ? Game.Count() : N);
        if (N==0) Label(Playing ? TEXT("本轮未排牌") : TEXT("拖入手牌，从左到右依次结算"),639,Y,23,Cream);
        for (int32 I=0; I<N; ++I)
        {
            const auto& A=Actions[I];
            const bool HumanRow=&Actions==&P.Plan;
            const bool Active=Playing && Game.Beat==I && HumanRow!=Game.bBotTurn;
            const bool Spent=Playing && (I<Game.Beat || (I==Game.Beat && HumanRow && Game.bBotTurn));
            const bool Hover=!Playing && FDrag::Hit(N,MouseX,MouseY)==I;
            const auto Edge=A.Cancelled || Spent || (!Playing && Drag.Source==I) ? Muted : ColorOf(A.Id);
            const float X=FDrag::Left+(I+.5f)*Pitch;
            Box(X,Y,Pitch-4,58,Active ? Cream : Edge);
            if (!Active) Box(X,Y,Pitch-7,55,Hover ? Ground : Wood);
            const auto Fore=Active ? Dark : Edge;
            const FString State=A.Cancelled ? TEXT("无效") : !Playing && A.DrawLocked() ?
                (A.Lucky ? TEXT("锁 · 好运") : TEXT("抽牌锁定")) : !Playing && I<AI.Revealed ?
                (A.Lucky ? TEXT("锁 · 好运") : TEXT("锁定")) : A.Lucky ? TEXT("好运") : TEXT("");
            Label(Text(I+1)+TEXT("  ")+State,X,Y-12,15,Fore);
            Label(Spec(A.Id).Title,X,Y+10,FMath::Min(21.f,(Pitch-8)/5.f),Fore);
        }
        if (Drag.Active() && !Playing && FDrag::InRow(MouseX,MouseY))
            Rect(FDrag::Left+Pitch*FDrag::Gap(N,MouseX)-2,Y-32,4,64,Gold);
    };
    if (Playing)
    {
        Row(P.Plan,493,TEXT("你"),Mint);
        Row(AI.Plan,577,TEXT("对手"),Coral);
        Box(600,290,446,126,Dark);
        for (int32 I=0; I<2; ++I)
        {
            const auto A=Game.Current(I==0);
            const float X=I ? 707 : 493;
            Label(I ? TEXT("对手") : TEXT("你"),X,249,19,I ? Coral : Mint);
            Label(A.Id==ECard::None ? TEXT("等待") : Spec(A.Id).Title,X,286,26,Cream);
            const int32 Loss=I ? Game.LostBot : Game.LostPlayer;
            const FString Detail=A.Cancelled ? TEXT("已无效") : A.Lucky ? TEXT("好运") : TEXT("");
            Label(Detail + (Game.bApplied && Loss ? FString::Printf(TEXT("  生命 -%d"),Loss) : FString()),X,326,19,Gold);
        }
        Label(Game.bBotTurn?TEXT("◀"):TEXT("▶"),600,286,22,Gold);
        Label(TEXT("玩家先手    /    双方交替出牌    /    Esc 返回首页"),600,637,21,Cream);
        DrawMist();
        return;
    }

    Row(P.Plan,471,TEXT("序列"),Gold);
    if (P.Hero==EHero::Witch && P.Revealed>0 && ShowStage)
    {
        const int32 Visible=P.Revealed;
        Box(600,198,454,32,Dark);
        Label(P.Ultimate ? TEXT("无忧的安眠    /    点击前三张之一使其无效") :
            FString::Printf(TEXT("已揭示对手前 %d 张行动"),Visible),600,197,18,Mint);
        for (int32 I=0; I<Visible; ++I)
        {
            const bool Target=P.Target==I;
            const bool Choice=P.Ultimate && I<3;
            const auto X=KnownX(I), Y=KnownY(I);
            Box(X,Y,146,37,Target ? Coral : Choice && Over(X,Y,146,37) ? Copper : Dark);
            Label(FString::Printf(TEXT("%d  %s"),I+1,Spec(AI.Plan[I].Id).Title),X,Y,18,Target ? Dark : Choice ? Gold : Cream);
            if (Target) Rect(X-55,Y,110,2,Dark);
        }
    }
    else if (P.Hero==EHero::King && P.Ultimate && Game.WheelRemaining<=0)
    {
        Box(600,208,348,44,Dark);
        Label(FString::Printf(TEXT("狂赌深渊    ·    获得 %s"),Spec(P.Prize()).Title),600,208,21,Gold);
    }

    const auto ShowText=[&](ECard Id,float X,float Y,float FontHeight,float Leading,int32 Limit)
    {
        TArray<FString> Lines;
        FString(Spec(Id).Effect).ParseIntoArrayLines(Lines);
        const int32 Count=FMath::Min(Lines.Num(),Limit);
        for (int32 L=0; L<Count; ++L)
            Label(Lines[L],X,Y+(L-(Count-1)*.5f)*Leading,FontHeight,Cream);
    };
    const int32 N=P.Hand.Num();
    const float Width=FDrag::CardPitch(N)-6;
    const int32 Hover=FDrag::HandAt(N,MouseX,MouseY);
    for (int32 I=0; I<N; ++I)
    {
        const int32 Slot=P.Hand[I];
        const ECard Id=P.Deck[Slot];
        const float X=FDrag::CardX(I,N);
        const bool Allowed=P.Points>=P.Cost(Id);
        const auto Edge=Allowed ? ColorOf(Id) : Muted;
        Box(X,574,Width,116,Edge);
        Box(X,574,Width-4,112,Hover==I ? Wood : Dark);
        Label(Spec(Id).Title,X-12,535,FMath::Min(21.f,(Width-38)/4.4f),Edge);
        Label(Text(P.Cost(Id)),X+Width/2-19,535,20,Edge);
        Rect(X-Width/2+8,552,Width-16,1,Edge);
        if (Width>130) ShowText(Id,X,591,FMath::Min(16.f,(Width-8)/10.8f),17,4);
        else
        {
            Label(Spec(Id).Type,X,572,16,Edge);
            Label(TEXT("悬停查看"),X,605,16,Cream);
        }
    }
    if (!N) Label(TEXT("手牌已排完"),450,570,22,Cream);
    const bool CanUse=Game.Round==3 && !P.Ultimate;
    const ECard Skill=P.Skill;
    const bool SkillHover=Over(1037,531,250,34);
    Box(1037,531,250,34,CanUse ? Mint : Dark);
    Label(FString(Spec(Skill).Title) + (CanUse ? TEXT(" · 免费") : P.Ultimate ? TEXT(" · 已用") : TEXT(" · 第四轮")),1037,530,18,CanUse ? Dark : Muted);
    Box(1037,566,250,31,Over(1037,566,250,31) ? Wood : Dark);
    Label(TEXT("清空可撤回的牌"),1037,565,17,P.Plan.Num()<=Game.KeepOnClear() ? Muted : Cream);
    Box(1037,609,250,45,Over(1037,609,250,45) ? Cream : Gold);
    Label(TEXT("开始战斗"),1037,608,24,Dark);
    const bool DraggingDraw=Drag.Active() && P.Deck.IsValidIndex(Drag.Held) && HasDrawEffect(P.Deck[Drag.Held]);
    const FString Help=DraggingDraw ? TEXT("抽牌卡放入后不能撤回或移动    /    右键取消") :
        Drag.Active() ? TEXT("松开插入序列    /    拖回手牌区撤回    /    右键取消") :
        TEXT("抽牌卡放入即锁定    /    拖牌调序    /    右键撤回    /    燃绳耗尽自动开战    /    Esc 返回首页");
    Label(Game.Notice.IsEmpty() ? Help : Game.Notice,600,P.Prize()==ECard::None?652:642,19,Game.Notice.IsEmpty() ? Cream : Coral);
    ECard Detail=ECard::None;
    const int32 Arranged=FDrag::Hit(P.Plan.Num(),MouseX,MouseY);
    if (Hover!=INDEX_NONE) Detail=P.Deck[P.Hand[Hover]];
    if (Arranged!=INDEX_NONE) Detail=P.Plan[Arranged].Id;
    if (SkillHover && !P.Ultimate) Detail=Skill;
    if (Drag.Active() && P.Deck.IsValidIndex(Drag.Held))
    {
        const ECard Id=P.Deck[Drag.Held];
        const float X=FMath::Clamp(MouseX,95.f,1105.f);
        const float Y=FMath::Clamp(MouseY-43,31.f,640.f);
        Box(X,Y,186,56,ColorOf(Id));
        Label(FString::Printf(TEXT("%s   ·   %d"),Spec(Id).Title,P.Cost(Id)),X,Y,23,Dark);
    }
    else if (Detail!=ECard::None)
    {
        Box(600,314,418,192,ColorOf(Detail));
        Box(600,314,414,188,Dark);
        Label(FString::Printf(TEXT("%s   ·   %s   ·   %d 点"),Spec(Detail).Title,Spec(Detail).Type,
            SkillHover ? 0 : P.Cost(Detail)),600,250,23,ColorOf(Detail));
        const bool DrawCard=HasDrawEffect(Detail);
        ShowText(Detail,600,DrawCard?320:332,23,28,4);
        if(DrawCard)
            Label(Arranged==INDEX_NONE ? TEXT("放入即锁定，不能撤回或移动") :
                TEXT("抽牌卡已锁定，不能撤回或移动"),600,390,17,Gold);
    }
    DrawMist();
}
