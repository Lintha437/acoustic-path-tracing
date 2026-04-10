#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AcousticDemoPlayerController.generated.h"

class UInputMappingContext;

/**
 * Local player controller for the AcousticPathTracing demo level.
 *
 * Installs the default Enhanced Input mapping context upon local possession and routes
 * view-perspective (V) and HUD visibility (H) toggles.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    /** Default Enhanced Input mapping context applied for local players. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext = nullptr;

    /** Priority passed when registering DefaultMappingContext. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    int32 MappingPriority = 0;

protected:
    /** Applies DefaultMappingContext when the local controller begins play. */
    virtual void BeginPlay() override;

    /** Re-ensures DefaultMappingContext is installed after pawn possession. */
    virtual void OnPossess(APawn* InPawn) override;

    /** Binds utility keyboard shortcuts for HUD and camera perspective switching. */
    virtual void SetupInputComponent() override;

private:
    void EnsureMappingContextInstalled();
    void HandleToggleCamera();
    void HandleToggleHUD();
};
