#include "NoonGameMode.h"
#include "Misc/CommandLine.h"
#if PLATFORM_WINDOWS

#include "Windows/WindowsHWrapper.h"
#include "Microsoft/COMPointer.h"
THIRD_PARTY_INCLUDES_START
#include <sapi.h>
THIRD_PARTY_INCLUDES_END

#endif

struct FNoonAnnouncer
{
#if PLATFORM_WINDOWS
    TComPtr<ISpVoice> Voice;
#endif
    FNoonAnnouncer()
    {
#if PLATFORM_WINDOWS
        ISpVoice* Raw = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_INPROC_SERVER, IID_ISpVoice, (void**)&Raw)))
        {
            Voice = Raw;
            Raw->Release();
            Voice->SetRate(2);
        }
#endif
    }

    void Stop()
    {
#if PLATFORM_WINDOWS
        if (Voice.IsValid()) Voice->Speak(nullptr, SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
#endif
    }

    void Speak(int32 Left, int32 Right)
    {
#if PLATFORM_WINDOWS
        if (Voice.IsValid())
        {
            const FString Line = FString::Printf(TEXT("你，%d 点。对手，%d 点。"), Left, Right);
            Voice->Speak(*Line, SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_NOT_XML, nullptr);
        }
#endif
    }
};

void ANoonGameMode::ReturnHome()
{
    if (Announcer) Announcer->Stop();
    EyeRemaining = MistTime = 0;
    Match = Noon::FMatch{};
}

void ANoonGameMode::StartMatch(Noon::EHero Human, Noon::EHero Rival)
{
    if (!Announcer && !FParse::Param(FCommandLine::Get(), TEXT("NoSound")))
        Announcer = MakeShared<FNoonAnnouncer>();
    Match.Start(FMath::Rand(),Human,Rival);
    EyeRemaining = MistTime = 0;
}

bool ANoonGameMode::HasMist() const
{
    return Match.LocalUltimate()==Noon::ECard::Sleep;
}

void ANoonGameMode::BeginAwakening()
{
    if (HasMist() && MistTime==0 && EyeRemaining==0) EyeRemaining=EyeSeconds;
}

void ANoonGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (EyeRemaining>0)
    {
        const float Step=FMath::Min(DeltaSeconds,EyeRemaining);
        EyeRemaining-=Step;
        DeltaSeconds-=Step;
    }
    const bool HadMist=HasMist();
    if (HadMist) MistTime+=DeltaSeconds;
    const auto Before = Match.Stage;
    Match.Advance(DeltaSeconds);
    if (Before == Noon::EStage::Spin && Match.Stage == Noon::EStage::Planning && Announcer)
        Announcer->Speak(Match.Player().Budget, Match.Bot().Budget);
}
