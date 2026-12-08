#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "AcousticDemoCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class USoundBase;
class USpringArmComponent;
class UStaticMeshComponent;

/**
 * Lightweight native Unreal character for testing AcousticPathTracing without GASP dependencies.
 *
 * Supports Enhanced Input movement, sprinting, jumping, UE5 WaterBody swimming/diving,
 * first/third-person camera switching, button interaction, and cadence-driven spatial footsteps.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    /** Configures capsule dimensions, movement defaults, visual body meshes, and camera components. */
    AAcousticDemoCharacter();

    /** Enhanced Input action for planar movement (Axis2D). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction = nullptr;

    /** Enhanced Input action for camera yaw/pitch look (Axis2D). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> LookAction = nullptr;

    /** Enhanced Input action for jump on ground and upward swim in water. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> JumpAction = nullptr;

    /** Enhanced Input action for sprinting on ground and fast swimming in water. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> SprintAction = nullptr;

    /** Enhanced Input action for diving downward while submerged. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> DiveAction = nullptr;

    /** Enhanced Input action for interacting with nearby buttons and consoles. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    TObjectPtr<UInputAction> InteractAction = nullptr;

    /** Optional spatial walk footstep sound played along walking/wading cadence. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
    TObjectPtr<USoundBase> FootstepSound = nullptr;

    /** Optional spatial sprint footstep sound played while sprinting on land. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
    TObjectPtr<USoundBase> RunFootstepSound = nullptr;

    /** Stride length (cm) between alternating footstep audio events. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "50.0"))
    float FootstepStrideCm = 135.0f;

    /** Switches between over-the-shoulder third-person and eye-level first-person camera views. */
    UFUNCTION(BlueprintCallable, Category = "Camera")
    void ToggleCameraPerspective();

    /** Returns true when the camera is currently in first-person perspective. */
    UFUNCTION(BlueprintPure, Category = "Camera")
    bool IsFirstPersonCamera() const { return bFirstPersonCamera; }

    /** Returns true while the character is actively submerged inside a water body or volume. */
    UFUNCTION(BlueprintPure, Category = "Movement")
    bool IsSubmergedInWater() const { return bInWater; }

    /** Updates water submersion/buoyancy physics and cadence-driven spatial footsteps each frame. */
    virtual void Tick(float DeltaSeconds) override;

    /** Binds Enhanced Input callbacks to movement, camera, swim, and interact handlers. */
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
    /** Resolves default input/sound assets if unset on the class defaults. */
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UCameraComponent> FollowCamera = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> BodyMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> HeadMesh = nullptr;

    bool bFirstPersonCamera = false;
    bool bSprinting = false;
    bool bHoldingJumpOrSwimUp = false;
    bool bHoldingDive = false;
    bool bInWater = false;
    float StepDistanceAccumCm = 0.0f;
    uint8 NextFootSide = 0;

    void HandleMove(const FInputActionValue& Value);
    void HandleLook(const FInputActionValue& Value);
    void HandleJumpStarted(const FInputActionValue& Value);
    void HandleJumpCompleted(const FInputActionValue& Value);
    void HandleSprintStarted(const FInputActionValue& Value);
    void HandleSprintCompleted(const FInputActionValue& Value);
    void HandleDiveStarted(const FInputActionValue& Value);
    void HandleDiveCompleted(const FInputActionValue& Value);
    void HandleInteract(const FInputActionValue& Value);

    void UpdateWaterSwimming(float DeltaSeconds);
    void UpdateCadenceFootsteps(float DeltaSeconds);
    void ApplyCameraPerspective();
    void ResolveDefaultAssets();
};
