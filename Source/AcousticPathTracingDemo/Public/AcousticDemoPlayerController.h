#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AcousticDemoPlayerController.generated.h"

class UAcousticDemoCharacterAudioBridgeComponent;
class UInputMappingContext;
class USoundBase;

/**
 * Local player controller for the AcousticPathTracing demo level.
 *
 * Installs UE Enhanced Input mapping contexts (IMC_Default and IMC_MouseLook), attaches water
 * swimming and spatial footstep bridges to possessed UE First/Third Person characters, and routes
 * runtime V-key First/Third Person switching, E-key obstruction interaction, and H-key HUD toggles.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    /** Sets the default adaptive camera manager class for 1P/3P pitch clamping. */
    AAcousticDemoPlayerController();

    /** Base movement/jump Enhanced Input mapping context applied for local players. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext = nullptr;

    /** Mouse-look Enhanced Input mapping context applied alongside DefaultMappingContext. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> MouseLookMappingContext = nullptr;

    /** Priority passed when registering template Enhanced Input mapping contexts. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    int32 MappingPriority = 0;

    /** Pawn class spawned when switching into First Person mode. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Classes")
    TSubclassOf<APawn> FirstPersonPawnClass;

    /** Pawn class spawned when switching into Third Person mode. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Classes")
    TSubclassOf<APawn> ThirdPersonPawnClass;

    /** Walk footstep foley asset assigned to runtime character audio bridges. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
    TObjectPtr<USoundBase> FootstepSound = nullptr;

    /** Run/sprint footstep foley asset assigned to runtime character audio bridges. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
    TObjectPtr<USoundBase> RunFootstepSound = nullptr;

    /** Returns true while the controller is currently in First Person character mode. */
    UFUNCTION(BlueprintPure, Category = "Camera")
    bool IsFirstPersonMode() const { return bIsFirstPersonMode; }

    /** Toggles between the UE First Person character and UE Third Person character. */
    UFUNCTION(BlueprintCallable, Category = "Camera")
    void ToggleCharacterPerspective();

    /**
     * Switches the possessed pawn to either First Person or Third Person mode while preserving
     * location, view orientation, and swimming momentum.
     *
     * @param bFirstPerson True to possess the First Person character; false for Third Person.
     * @return True if the active pawn matches the requested perspective after the call.
     */
    UFUNCTION(BlueprintCallable, Category = "Camera")
    bool SetCharacterPerspective(bool bFirstPerson);

    /** Triggers the nearest AAcousticDemoButton within interaction range. */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void InteractWithNearestButton();

protected:
    /** Installs Enhanced Input mapping contexts when play begins for local controllers. */
    virtual void BeginPlay() override;

    /** Re-installs mapping contexts, attaches the audio/water bridge, and syncs camera limits. */
    virtual void OnPossess(APawn* InPawn) override;

    /** Binds V (1P/3P switch), E (interact), H (HUD), and Shift (sprint) actions. */
    virtual void SetupInputComponent() override;

private:
    void EnsureMappingContextsInstalled();
    void EnsurePawnBridgeAttached(APawn* InPawn);
    void SyncPerspectiveFromPawn(const APawn* InPawn);
    void ApplyCameraPerspectiveLimits();
    TSubclassOf<APawn> ResolvePawnClassForPerspective(bool bFirstPerson);

    void HandleTogglePerspective();
    void HandleInteract();
    void HandleToggleHUD();
    void HandleSprintStarted();
    void HandleSprintCompleted();

    bool bIsFirstPersonMode = true;
    bool bIsSwitchingPerspective = false;

    UPROPERTY(Transient)
    TObjectPtr<UAcousticDemoCharacterAudioBridgeComponent> ActivePawnBridge = nullptr;
};
