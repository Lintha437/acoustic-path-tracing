#include "AcousticDemoCharacterAudioBridgeComponent.h"

#include "AcousticAudioLibrary.h"
#include "AcousticAudioSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PhysicsVolume.h"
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
            nullptr, TEXT("/Game/Audio/Foley/SC_GaspFootstep_Walk.SC_GaspFootstep_Walk"));
        if (!FootstepSound)
        {
            FootstepSound = LoadObject<USoundBase>(
                nullptr, TEXT("/Game/Audio/Test/SW_AcousticFootstep.SW_AcousticFootstep"));
        }
    }
    if (!RunFootstepSound)
    {
        RunFootstepSound = LoadObject<USoundBase>(
            nullptr, TEXT("/Game/Audio/Foley/SC_GaspFootstep_Run.SC_GaspFootstep_Run"));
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
            // Realistic slight negative idle buoyancy (~0.95) with zero ground-style brake snapping
            // so FluidFriction governs drag cleanly and an idle swimmer slowly sinks after surfacing.
            MoveComp->GetNavAgentPropertiesRef().bCanSwim = true;
            MoveComp->Buoyancy = 0.95f;
            MoveComp->BrakingDecelerationSwimming = 0.0f;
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
        MoveComp->MaxSwimSpeed = FMath::Max(DefaultMaxSwimSpeed * 1.45f, 440.0f);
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
    ACharacter* TargetChar = Cast<ACharacter>(GetOwner());
    UCharacterMovementComponent* MoveComp = TargetChar ? TargetChar->GetCharacterMovement() : nullptr;
    if (!TargetChar || !MoveComp)
    {
        return;
    }

    // Rely on UE5's native APhysicsVolume(bWaterVolume) + UCharacterMovementComponent::PhysSwimming
    // for Archimedes buoyancy, gravity, fluid drag, and entry/exit transitions.
    if (MoveComp->UpdatedComponent)
    {
        MoveComp->UpdatedComponent->UpdatePhysicsVolume(true);
    }

    bInWater = MoveComp->IsSwimming() || (MoveComp->GetPhysicsVolume() && MoveComp->GetPhysicsVolume()->bWaterVolume);
    if (!MoveComp->IsSwimming())
    {
        return;
    }

    const APlayerController* PC = Cast<APlayerController>(TargetChar->GetController());
    const bool bSwimUpHeld = PC && PC->IsInputKeyDown(EKeys::SpaceBar);
    const bool bDiveHeld = PC && (PC->IsInputKeyDown(EKeys::C) || PC->IsInputKeyDown(EKeys::LeftControl));

    if (bSwimUpHeld)
    {
        TargetChar->AddMovementInput(FVector::UpVector, 1.0f);
    }
    else if (bDiveHeld)
    {
        TargetChar->AddMovementInput(FVector::DownVector, 1.0f);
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
        USoundBase* SelectedCue = (bSprinting && RunFootstepSound) ? RunFootstepSound.Get() : FootstepSound.Get();
        const float Gain = bSprinting ? 0.58f : 0.45f;
        UAcousticAudioLibrary::PlaySpatialFoleyEvent(TargetChar, SelectedCue, NextFootSide, Gain, 1.0f, false);
        NextFootSide = (NextFootSide == 0) ? 1 : 0;
    }
}
