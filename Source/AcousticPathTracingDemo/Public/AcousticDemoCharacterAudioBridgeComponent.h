#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AcousticDemoCharacterAudioBridgeComponent.generated.h"

class USoundBase;

/**
 * Runtime character extension bridging UE template pawns with AcousticPathTracing level systems.
 *
 * Attaches cleanly to any ACharacter (first-person or third-person UE template pawns) to provide
 * Water Pool swimming buoyancy (Space swim up, C dive), optional sprint speed scaling, and
 * stride-driven spatial footstep events without modifying template Blueprint assets.
 */
UCLASS(ClassGroup = (Audio), meta = (BlueprintSpawnableComponent))
class ACOUSTICPATHTRACINGDEMO_API UAcousticDemoCharacterAudioBridgeComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    /** Configures tick execution and default spatial footstep parameters. */
    UAcousticDemoCharacterAudioBridgeComponent();

    /** Sound asset played at each ground footstep interval while walking. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
    TObjectPtr<USoundBase> FootstepSound = nullptr;

    /** Sound asset played at each ground footstep interval while sprinting. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
    TObjectPtr<USoundBase> RunFootstepSound = nullptr;

    /** Stride distance (cm) between alternating footstep foley triggers. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "50.0"))
    float FootstepStrideCm = 135.0f;

    /** Sets whether optional Shift-sprint acceleration is currently held. */
    UFUNCTION(BlueprintCallable, Category = "Movement")
    void SetSprintHeld(bool bSprintHeld);

    /** Sets whether the bridge is currently tracking an active water swimming state. */
    UFUNCTION(BlueprintPure, Category = "Movement")
    bool IsSubmergedInWater() const { return bInWater; }

    /** Evaluates water submersion swimming and ground footstep foley each frame. */
    virtual void TickComponent(
        float DeltaTime,
        ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

protected:
    /** Captures baseline character walk and swim speeds and loads default footstep audio if unset. */
    virtual void BeginPlay() override;

private:
    void CaptureBaselineSpeeds();
    void UpdateWaterSwimming(float DeltaTime);
    void UpdateCadenceFootsteps(float DeltaTime);

    float DefaultMaxWalkSpeed = 500.0f;
    float DefaultMaxSwimSpeed = 300.0f;
    bool bCapturedBaselineSpeeds = false;
    bool bSprinting = false;
    bool bInWater = false;
    float StepDistanceAccumCm = 0.0f;
    uint8 NextFootSide = 0;
};
