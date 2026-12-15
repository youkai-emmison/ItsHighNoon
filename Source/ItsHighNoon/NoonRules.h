#pragma once

#include "CoreMinimal.h"

namespace Noon
{
    enum class ECardKind : uint8 { Defense, Attack, Effect };

    struct FCard
    {
        FName Id;
        ECardKind Kind;
    };

    struct FCharacter
    {
        FName Id;
        TArray<FCard> SignatureCards;
    };

    // Keep duplicate cards and source order. Draw rules are independent of deck composition.
    inline TArray<FCard> BuildDeck(const TArray<FCard>& Common, const FCharacter& Character)
    {
        TArray<FCard> Result = Common;
        Result.Append(Character.SignatureCards);
        return Result;
    }

    enum class EPhase : uint8 { Dusk, Midnight, Dawn, HighNoon };
    inline constexpr EPhase Order[] = { EPhase::Dusk, EPhase::Midnight, EPhase::Dawn, EPhase::HighNoon };
    inline constexpr int32 PhaseCount = UE_ARRAY_COUNT(Order);

    inline const TCHAR* Name(EPhase Phase)
    {
        switch (Phase)
        {
            case EPhase::Dusk: return TEXT("黄昏");
            case EPhase::Midnight: return TEXT("子午");
            case EPhase::Dawn: return TEXT("黎明");
            case EPhase::HighNoon: return TEXT("午时已到");
        }
        return TEXT("");
    }
}
