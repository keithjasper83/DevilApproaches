#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HttpRouteHandle.h"
#include "DebugRuntimeApiSubsystem.generated.h"

class IHttpRouter;
struct FHttpServerRequest;

struct FDebugCommandResult
{
    bool bOk = false;
    FString Output;
};

/**
 * Shared command dispatcher + localhost HTTP/JSON runtime API for QA and in-game Debug panel.
 * Bound strictly to 127.0.0.1 and compiled out in Shipping builds.
 */
UCLASS()
class DEVILAPPROACHES_API UDebugRuntimeApiSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    bool ExecuteCommand(const FString& CommandLine, FString& OutResult);

    int32 GetBoundPort() const { return BoundPort; }
    FString GetApiUrl() const;
    FString BuildStateJsonString() const;

private:
    TSharedPtr<class FJsonObject> BuildStateJsonObject() const;
    void WriteRuntimeApiInfoFile() const;
    void DeleteRuntimeApiInfoFile() const;
    void SyncWorldVisualsAfterCommand() const;

    int32 BoundPort = 0;
    FString RuntimeInfoFilePath;

#if !UE_BUILD_SHIPPING
    TSharedPtr<IHttpRouter> HttpRouter;
    TArray<FHttpRouteHandle> RouteHandles;
#endif
};
