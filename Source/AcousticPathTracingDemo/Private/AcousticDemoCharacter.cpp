#include "AcousticDemoCharacter.h"

#include "AcousticAudioLibrary.h"
#include "AcousticAudioSubsystem.h"
#include "AcousticDemoFixtures.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AAcousticDemoCharacter::AAcousticDemoCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    MoveComp->bOrientRotationToMovement = true;
    MoveComp->RotationRate = FRotator(0.0, 540.0, 0.0);
    MoveComp->JumpZVelocity = 520.0f;
    MoveComp->AirControl = 0.35f;
    MoveComp->MaxWalkSpeed = 420.0f;
    MoveComp->MaxSwimSpeed = 340.0f;
    MoveComp->Buoyancy = 0.98f;
    MoveComp->MaxStepHeight = 45.0f;
    MoveComp->SetWalkableFloorAngle(50.0f);

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(GetCapsuleComponent());
    BodyMesh->SetRelativeLocation(FVector(0.0, 0.0, -14.0));
    BodyMesh->SetRelativeScale3D(FVector(0.55, 0.55, 1.15));
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BodyMesh->SetCastShadow(true);

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(GetCapsuleComponent());
    HeadMesh->SetRelativeLocation(FVector(0.0, 0.0, 62.0));
    HeadMesh->SetRelativeScale3D(FVector(0.36, 0.36, 0.36));
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeadMesh->SetCastShadow(true);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderFinder.Succeeded())
    {
        BodyMesh->SetStaticMesh(CylinderFinder.Object);
    }

    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (SphereFinder.Succeeded())
    {
        HeadMesh->SetStaticMesh(SphereFinder.Object);
    }

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetCapsuleComponent());
    CameraBoom->SetRelativeLocation(FVector(0.0, 0.0, 56.0));
    CameraBoom->TargetArmLength = 320.0f;
    CameraBoom->SocketOffset = FVector(0.0, 40.0, 22.0);
    CameraBoom->bUsePawnControlRotation = true;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
}

void AAcousticDemoCharacter::ResolveDefaultAssets()
{
    if (!MoveAction)
    {
        MoveAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Move.IA_Move"));
    }
    if (!LookAction)
    {
        LookAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Look.IA_Look"));
    }
    if (!JumpAction)
    {
        JumpAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Jump.IA_Jump"));
    }
    if (!SprintAction)
    {
        SprintAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Sprint.IA_Sprint"));
    }
    if (!DiveAction)
    {
        DiveAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Dive.IA_Dive"));
    }
    if (!InteractAction)
    {
        InteractAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Interact.IA_Interact"));
    }
    if (!FootstepSound)
    {
        FootstepSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Test/SW_AcousticFootstep.SW_AcousticFootstep"));
    }
}

void AAcousticDemoCharacter::BeginPlay()
{
    Super::BeginPlay();
    ResolveDefaultAssets();
    ApplyCameraPerspective();
}

void AAcousticDemoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    ResolveDefaultAssets();

    UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!EnhancedInput)
    {
        return;
    }

    if (MoveAction)
    {
        EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAcousticDemoCharacter::HandleMove);
    }
    if (LookAction)
    {
        EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAcousticDemoCharacter::HandleLook);
    }
    if (JumpAction)
    {
        EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &AAcousticDemoCharacter::HandleJumpStarted);
        EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &AAcousticDemoCharacter::HandleJumpCompleted);
        EnhancedInput->BindAction(JumpAction, ETriggerEvent::Canceled, this, &AAcousticDemoCharacter::HandleJumpCompleted);
    }
    if (SprintAction)
    {
        EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AAcousticDemoCharacter::HandleSprintStarted);
        EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AAcousticDemoCharacter::HandleSprintCompleted);
        EnhancedInput->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AAcousticDemoCharacter::HandleSprintCompleted);
    }
    if (DiveAction)
    {
        EnhancedInput->BindAction(DiveAction, ETriggerEvent::Started, this, &AAcousticDemoCharacter::HandleDiveStarted);
        EnhancedInput->BindAction(DiveAction, ETriggerEvent::Completed, this, &AAcousticDemoCharacter::HandleDiveCompleted);
        EnhancedInput->BindAction(DiveAction, ETriggerEvent::Canceled, this, &AAcousticDemoCharacter::HandleDiveCompleted);
    }
    if (InteractAction)
    {
        EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AAcousticDemoCharacter::HandleInteract);
    }
}

void AAcousticDemoCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateWaterSwimming(DeltaSeconds);
    UpdateCadenceFootsteps(DeltaSeconds);
}

void AAcousticDemoCharacter::UpdateWaterSwimming(float DeltaSeconds)
{
    const UWorld* World = GetWorld();
    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (!World || !MoveComp)
    {
        return;
    }

    float WaterSurfaceZ = 0.0f;
    float ImmersionDepthCm = 0.0f;
    const FVector ProbePoint = GetActorLocation();
    const bool bSubmergedCenter = UAcousticAudioSubsystem::EvaluateWaterSubmersionAtPoint(
        *World, ProbePoint, WaterSurfaceZ, ImmersionDepthCm);

    if (bSubmergedCenter && ImmersionDepthCm > 45.0f)
    {
        bInWater = true;
        if (MoveComp->MovementMode != MOVE_Swimming)
        {
            MoveComp->SetMovementMode(MOVE_Swimming);
        }

        FVector Velocity = MoveComp->Velocity;
        if (bHoldingJumpOrSwimUp)
        {
            Velocity.Z = FMath::FInterpTo(Velocity.Z, 220.0f, DeltaSeconds, 6.0f);
        }
        else if (bHoldingDive)
        {
            Velocity.Z = FMath::FInterpTo(Velocity.Z, -200.0f, DeltaSeconds, 6.0f);
        }
        else
        {
            // Gentle passive sink so players naturally experience both surface float and head submersion.
            Velocity.Z = FMath::FInterpTo(Velocity.Z, -32.0f, DeltaSeconds, 3.0f);
        }

        const float MaxAllowedZ = WaterSurfaceZ + 32.0f;
        if (GetActorLocation().Z > MaxAllowedZ && Velocity.Z > 0.0f)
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

void AAcousticDemoCharacter::UpdateCadenceFootsteps(float DeltaSeconds)
{
    if (!FootstepSound || DeltaSeconds <= 0.0f)
    {
        return;
    }

    const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    if (!MoveComp || (!MoveComp->IsMovingOnGround() && !bInWater))
    {
        return;
    }

    const float Speed2D = GetVelocity().Size2D();
    if (Speed2D < 25.0f)
    {
        StepDistanceAccumCm = 0.0f;
        return;
    }

    // While swimming near the pool bottom, allow gentle wading steps; suppress mid-water floating steps.
    if (bInWater && !MoveComp->IsMovingOnGround())
    {
        return;
    }

    StepDistanceAccumCm += Speed2D * DeltaSeconds;
    if (StepDistanceAccumCm >= FootstepStrideCm)
    {
        StepDistanceAccumCm = FMath::Fmod(StepDistanceAccumCm, FootstepStrideCm);
        const float Gain = bSprinting ? 0.575f : 0.45f;
        UAcousticAudioLibrary::PlaySpatialFoleyEvent(this, FootstepSound, NextFootSide, Gain, 1.0f, false);
        NextFootSide = (NextFootSide == 0) ? 1 : 0;
    }
}

void AAcousticDemoCharacter::HandleMove(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    if (!Controller || Axis.IsNearlyZero())
    {
        return;
    }

    const FRotator ControlRot = Controller->GetControlRotation();
    const FRotator YawOnly(0.0, ControlRot.Yaw, 0.0);
    const FVector ForwardDir = FRotationMatrix(YawOnly).GetUnitAxis(EAxis::X);
    const FVector RightDir = FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y);

    AddMovementInput(ForwardDir, Axis.Y);
    AddMovementInput(RightDir, Axis.X);
}

void AAcousticDemoCharacter::HandleLook(const FInputActionValue& Value)
{
    const FVector2D LookAxis = Value.Get<FVector2D>();
    AddControllerYawInput(LookAxis.X);
    AddControllerPitchInput(LookAxis.Y);
}

void AAcousticDemoCharacter::HandleJumpStarted(const FInputActionValue& Value)
{
    bHoldingJumpOrSwimUp = true;
    if (!bInWater)
    {
        Jump();
    }
}

void AAcousticDemoCharacter::HandleJumpCompleted(const FInputActionValue& Value)
{
    bHoldingJumpOrSwimUp = false;
    StopJumping();
}

void AAcousticDemoCharacter::HandleSprintStarted(const FInputActionValue& Value)
{
    bSprinting = true;
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        MoveComp->MaxWalkSpeed = 660.0f;
        MoveComp->MaxSwimSpeed = 480.0f;
    }
}

void AAcousticDemoCharacter::HandleSprintCompleted(const FInputActionValue& Value)
{
    bSprinting = false;
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        MoveComp->MaxWalkSpeed = 420.0f;
        MoveComp->MaxSwimSpeed = 340.0f;
    }
}

void AAcousticDemoCharacter::HandleDiveStarted(const FInputActionValue& Value)
{
    bHoldingDive = true;
}

void AAcousticDemoCharacter::HandleDiveCompleted(const FInputActionValue& Value)
{
    bHoldingDive = false;
}

void AAcousticDemoCharacter::HandleInteract(const FInputActionValue& Value)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    AAcousticDemoButton* NearestButton = nullptr;
    float BestDistSq = FMath::Square(260.0f);
    const FVector Origin = GetActorLocation();

    for (TActorIterator<AAcousticDemoButton> It(World); It; ++It)
    {
        AAcousticDemoButton* Candidate = *It;
        if (!IsValid(Candidate))
        {
            continue;
        }
        const float DistSq = FVector::DistSquared(Origin, Candidate->GetActorLocation());
        if (DistSq <= BestDistSq)
        {
            BestDistSq = DistSq;
            NearestButton = Candidate;
        }
    }

    if (IsValid(NearestButton))
    {
        NearestButton->PressButton();
    }
}

void AAcousticDemoCharacter::ToggleCameraPerspective()
{
    bFirstPersonCamera = !bFirstPersonCamera;
    ApplyCameraPerspective();
}

void AAcousticDemoCharacter::ApplyCameraPerspective()
{
    if (!IsValid(CameraBoom))
    {
        return;
    }

    if (bFirstPersonCamera)
    {
        CameraBoom->TargetArmLength = 0.0f;
        CameraBoom->SocketOffset = FVector::ZeroVector;
        CameraBoom->SetRelativeLocation(FVector(0.0, 0.0, 64.0));
        bUseControllerRotationYaw = true;
        if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
        {
            MoveComp->bOrientRotationToMovement = false;
        }
    }
    else
    {
        CameraBoom->TargetArmLength = 320.0f;
        CameraBoom->SocketOffset = FVector(0.0, 40.0, 22.0);
        CameraBoom->SetRelativeLocation(FVector(0.0, 0.0, 56.0));
        bUseControllerRotationYaw = false;
        if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
        {
            MoveComp->bOrientRotationToMovement = true;
        }
    }

    if (IsValid(BodyMesh))
    {
        BodyMesh->SetOwnerNoSee(bFirstPersonCamera);
    }
    if (IsValid(HeadMesh))
    {
        HeadMesh->SetOwnerNoSee(bFirstPersonCamera);
    }
}
