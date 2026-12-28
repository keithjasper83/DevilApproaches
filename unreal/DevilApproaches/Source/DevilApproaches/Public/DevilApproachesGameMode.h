#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/EngineTypes.h"
#include "DevilApproachesGameMode.generated.h"

class UWorld;

/**
 * Primary UE 5.9 GameMode shell for Devil Approaches.
 * Owns presentation wiring; authoritative simulation lives inside DevilCore.
 */
UCLASS()
class DEVILAPPROACHES_API ADevilApproachesGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADevilApproachesGameMode();

    static void RefreshHeartMPCFromSim(UWorld* World);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    FTimerHandle HeartPulseTimerHandle;
    float HeartSimTimeAccum = 0.0f;
    float HeartFlowPhaseAccum = 0.0f;
};
