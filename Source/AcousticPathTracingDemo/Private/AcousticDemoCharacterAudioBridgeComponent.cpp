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

    if (const ACharacter* TargetChar = Cast<ACharacter>(GetOwner()))
    {
        if (UCharacterMovementComponent* MoveComp = TargetChar->GetCharacterMovement())
        {
            DefaultMaxWalkSpeed = MoveComp->MaxWalkSpeed;
            DefaultMaxSwimSpeed = MoveComp->MaxSwimSpeed;
            AddTickPrerequisiteComponent(MoveComp);
            bCapturedBaselineSpeeds = true;
        }
    }
}

void UAcousticDemoCharacterAudioBridgeComponent::SetSprintHeld(bool bSprintHeld)
{
    CaptureBaselineSpeeds();
    bSprinting = bSprintHeld;

    ACharacter* TargetChar = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* MoveComp = TargetChar ? TargetChar->GetCharacterMovement() : nullptr;
    if (!MoveComp)
    {
        return;
    }

    if (bSprinting)
    {
        MoveComp->MaxWalkSpeed = FMath::Max(DefaultMaxWalkSpeed * 1.4f, 660.0f);
        MoveComp->MaxSwimSpeed = FMath::Max(DefaultMaxSwimSpeed * 1.4f, 480.0f);
        MoveComp->MaxFlySpeed = MoveComp->MaxSwimSpeed;
    }
    else
    {
        MoveComp->MaxWalkSpeed = DefaultMaxWalkSpeed;
        MoveComp->MaxSwimSpeed = DefaultMaxSwimSpeed;
        MoveComp->MaxFlySpeed = DefaultMaxSwimSpeed;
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
    ACharacter* TargetChar = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* MoveComp = TargetChar ? TargetChar->GetCharacterMovement() : nullptr;
    const UWorld* World = GetWorld();
    if (!TargetChar || !MoveComp || !World)
    {
        return;
    }

    float WaterSurfaceZ = 0.0f;
    float ImmersionDepthCm = 0.0f;
    const bool bSubmergedCenter = UAcousticAudioSubsystem::EvaluateWaterSubmersionAtPoint(
        *World, TargetChar->GetActorLocation(), WaterSurfaceZ, ImmersionDepthCm);

    FFindFloorResult FloorResult;
    if (MoveComp->UpdatedComponent)
    {
        MoveComp->FindFloor(MoveComp->UpdatedComponent->GetComponentLocation(), FloorResult, false);
    }
    const bool bHasWalkableFloorClose = FloorResult.IsWalkableFloor() && FloorResult.FloorDist <= 6.0f;

    const APlayerController* PC = Cast<APlayerController>(TargetChar->GetController());
    const bool bSwimUpHeld = PC && PC->IsInputKeyDown(EKeys::SpaceBar);
    const bool bDiveHeld = PC && (PC->IsInputKeyDown(EKeys::C) || PC->IsInputKeyDown(EKeys::LeftControl));

    if (bSubmergedCenter && ImmersionDepthCm > 45.0f)
    {
        bInWater = true;
        MoveComp->MaxFlySpeed = bSprinting ? FMath::Max(DefaultMaxSwimSpeed * 1.4f, 480.0f) : FMath::Max(DefaultMaxSwimSpeed, 340.0f);
        MoveComp->BrakingDecelerationFlying = 900.0f;

        if (bSwimUpHeld)
        {
            // Holding Space underwater always lifts smoothly upward, even from pool bottom walking.
            TargetChar->StopJumping();
            if (MoveComp->MovementMode != MOVE_Flying)
            {
                MoveComp->SetMovementMode(MOVE_Flying);
            }
            FVector Velocity = MoveComp->Velocity;
            Velocity.Z = FMath::FInterpTo(Velocity.Z, 240.0f, DeltaTime, 7.0f);
            const float MaxAllowedZ = WaterSurfaceZ + 28.0f;
            if (TargetChar->GetActorLocation().Z > MaxAllowedZ && Velocity.Z > 0.0f)
            {
                Velocity.Z = 0.0f;
            }
            MoveComp->Velocity = Velocity;
            return;
        }

        if (bHasWalkableFloorClose && !bDiveHeld && MoveComp->Velocity.Z <= 50.0f)
        {
            // Touching the pool floor or exit ramp restores normal ground walking cleanly.
            if (MoveComp->MovementMode != MOVE_Walking)
            {
                MoveComp->Velocity.Z = 0.0f;
                MoveComp->SetMovementMode(MOVE_Walking);
            }
            return;
        }

        if (MoveComp->MovementMode != MOVE_Walking || bDiveHeld || MoveComp->IsFalling())
        {
            // Mid-water swimming uses MOVE_Flying (zero gravity / no PhysicsVolume water lockup).
            if (MoveComp->MovementMode != MOVE_Flying)
            {
                MoveComp->SetMovementMode(MOVE_Flying);
            }

            FVector Velocity = MoveComp->Velocity;
            const float TargetZ = bDiveHeld ? -220.0f : -36.0f;
            Velocity.Z = FMath::FInterpTo(Velocity.Z, TargetZ, DeltaTime, bDiveHeld ? 7.0f : 3.5f);
            const float MaxAllowedZ = WaterSurfaceZ + 28.0f;
            if (TargetChar->GetActorLocation().Z > MaxAllowedZ && Velocity.Z > 0.0f)
            {
                Velocity.Z = 0.0f;
            }
            MoveComp->Velocity = Velocity;
        }
    }
    else if (bInWater)
    {
        bInWater = false;
        if (MoveComp->MovementMode == MOVE_Flying || MoveComp->MovementMode == MOVE_Swimming)
        {
            MoveComp->SetMovementMode(bHasWalkableFloorClose ? MOVE_Walking : MOVE_Falling);
        }
    }
}

void UAcousticDemoCharacterAudioBridgeComponent::UpdateCadenceFootsteps(float DeltaTime)
{
    if (!FootstepSound || DeltaTime <= 0.0f)
    {
        return;
    }

    ACharacter* TargetChar = Cast<ACharacter>(GetOwner());
    const UCharacterMovementComponent* MoveComp = TargetChar ? TargetChar->GetCharacterMovement() : nullptr;
    if (!TargetChar || !MoveComp || !MoveComp->IsMovingOnGround())
    {
        return;
    }

    const float Speed2D = TargetChar->GetVelocity().Size2D();
    if (Speed2D < 25.0f)
    {
        StepDistanceAccumCm = 0.0f;
        return;
    }

    StepDistanceAccumCm += Speed2D * DeltaTime;
    if (StepDistanceAccumCm >= FootstepStrideCm)
    {
        StepDistanceAccumCm = FMath::Fmod(StepDistanceAccumCm, FootstepStrideCm);
        const float Gain = bSprinting ? 0.575f : 0.45f;
        UAcousticAudioLibrary::PlaySpatialFoleyEvent(TargetChar, FootstepSound, NextFootSide, Gain, 1.0f, false);
        NextFootSide = (NextFootSide == 0) ? 1 : 0;
    }
}
