#include "AcousticDemoCharacterAudioBridgeComponent.h"

#include "AcousticAudioLibrary.h"
#include "AcousticAudioSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Sound/SoundBase.h"

UAcousticDemoCharacterAudioBridgeComponent::UAcousticDemoCharacterAudioBridgeComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UAcousticDemoCharacterAudioBridgeComponent::BeginPlay()
{
    Super::BeginPlay();

    if (!FootstepSound)
    {
        FootstepSound = LoadObject<USoundBase>(
            nullptr, TEXT("/Game/Audio/Test/SW_AcousticFootstep.SW_AcousticFootstep"));
    }

    CaptureBaselineSpeeds();
}

void UAcousticDemoCharacterAudioBridgeComponent::CaptureBaselineSpeeds()
{
    if (bCapturedBaselineSpeeds)
    {
        return;
    }

    if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
    {
        if (const UCharacterMovementComponent* MoveComp = Character->GetCharacterMovement())
        {
            DefaultMaxWalkSpeed = MoveComp->MaxWalkSpeed;
            DefaultMaxSwimSpeed = MoveComp->MaxSwimSpeed;
            bCapturedBaselineSpeeds = true;
        }
    }
}

void UAcousticDemoCharacterAudioBridgeComponent::SetSprintHeld(bool bSprintHeld)
{
    CaptureBaselineSpeeds();
    bSprinting = bSprintHeld;

    ACharacter* Character = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* MoveComp = Character ? Character->GetCharacterMovement() : nullptr;
    if (!MoveComp)
    {
        return;
    }

    if (bSprinting)
    {
        MoveComp->MaxWalkSpeed = FMath::Max(DefaultMaxWalkSpeed * 1.4f, 660.0f);
        MoveComp->MaxSwimSpeed = FMath::Max(DefaultMaxSwimSpeed * 1.4f, 480.0f);
    }
    else
    {
        MoveComp->MaxWalkSpeed = DefaultMaxWalkSpeed;
        MoveComp->MaxSwimSpeed = DefaultMaxSwimSpeed;
    }
}

void UAcousticDemoCharacterAudioBridgeComponent::TickComponent(
    float DeltaTime,
    ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    CaptureBaselineSpeeds();
    UpdateWaterSwimming(DeltaTime);
    UpdateCadenceFootsteps(DeltaTime);
}

void UAcousticDemoCharacterAudioBridgeComponent::UpdateWaterSwimming(float DeltaTime)
{
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* MoveComp = Character ? Character->GetCharacterMovement() : nullptr;
    const UWorld* World = GetWorld();
    if (!Character || !MoveComp || !World)
    {
        return;
    }

    float WaterSurfaceZ = 0.0f;
    float ImmersionDepthCm = 0.0f;
    const bool bSubmergedCenter = UAcousticAudioSubsystem::EvaluateWaterSubmersionAtPoint(
        *World, Character->GetActorLocation(), WaterSurfaceZ, ImmersionDepthCm);

    if (bSubmergedCenter && ImmersionDepthCm > 45.0f)
    {
        bInWater = true;
        if (MoveComp->MovementMode != MOVE_Swimming)
        {
            MoveComp->SetMovementMode(MOVE_Swimming);
        }

        const APlayerController* PC = Cast<APlayerController>(Character->GetController());
        const bool bSwimUpHeld = PC && PC->IsInputKeyDown(EKeys::SpaceBar);
        const bool bDiveHeld = PC && PC->IsInputKeyDown(EKeys::C);

        FVector Velocity = MoveComp->Velocity;
        if (bSwimUpHeld)
        {
            Velocity.Z = FMath::FInterpTo(Velocity.Z, 220.0f, DeltaTime, 6.0f);
        }
        else if (bDiveHeld)
        {
            Velocity.Z = FMath::FInterpTo(Velocity.Z, -200.0f, DeltaTime, 6.0f);
        }
        else
        {
            // Gentle passive sink so players can evaluate both surface float and full head submersion.
            Velocity.Z = FMath::FInterpTo(Velocity.Z, -32.0f, DeltaTime, 3.0f);
        }

        const float MaxAllowedZ = WaterSurfaceZ + 32.0f;
        if (Character->GetActorLocation().Z > MaxAllowedZ && Velocity.Z > 0.0f)
        {
            Velocity.Z = 0.0f;
        }
        MoveComp->Velocity = Velocity;
    }
    else if (bInWater)
    {
        bInWater = false;
        if (MoveComp->MovementMode == MOVE_Swimming)
        {
            MoveComp->SetMovementMode(MOVE_Walking);
        }
    }
}

void UAcousticDemoCharacterAudioBridgeComponent::UpdateCadenceFootsteps(float DeltaTime)
{
    if (!FootstepSound || DeltaTime <= 0.0f)
    {
        return;
    }

    ACharacter* Character = Cast<ACharacter>(GetOwner());
    const UCharacterMovementComponent* MoveComp = Character ? Character->GetCharacterMovement() : nullptr;
    if (!Character || !MoveComp || (!MoveComp->IsMovingOnGround() && !bInWater))
    {
        return;
    }

    const float Speed2D = Character->GetVelocity().Size2D();
    if (Speed2D < 25.0f)
    {
        StepDistanceAccumCm = 0.0f;
        return;
    }

    if (bInWater && !MoveComp->IsMovingOnGround())
    {
        return;
    }

    StepDistanceAccumCm += Speed2D * DeltaTime;
    if (StepDistanceAccumCm >= FootstepStrideCm)
    {
        StepDistanceAccumCm = FMath::Fmod(StepDistanceAccumCm, FootstepStrideCm);
        const float Gain = bSprinting ? 1.15f : 0.90f;
        UAcousticAudioLibrary::PlaySpatialFoleyEvent(Character, FootstepSound, NextFootSide, Gain, 1.0f, false);
        NextFootSide = (NextFootSide == 0) ? 1 : 0;
    }
}
