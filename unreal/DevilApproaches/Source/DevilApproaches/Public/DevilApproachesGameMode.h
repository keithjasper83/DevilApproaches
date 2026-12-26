#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DevilApproachesGameMode.generated.h"

/**
 * Primary UE 5.7 GameMode shell for Devil Approaches.
 * Owns presentation wiring; authoritative simulation lives inside DevilCore.
 */
UCLASS()
class DEVILAPPROACHES_API ADevilApproachesGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADevilApproachesGameMode();
};
