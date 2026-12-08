#include "AcousticDemoPlayerController.h"

#include "AcousticDemoCharacter.h"
#include "AcousticDemoCharacterAudioBridgeComponent.h"
#include "AcousticDemoFixtures.h"
#include "AcousticDemoGameMode.h"
#include "AcousticDemoHUD.h"
#include "AcousticDemoPlayerCameraManager.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Sound/SoundBase.h"

AAcousticDemoPlayerController::AAcousticDemoPlayerController()
{
    PlayerCameraManagerClass = AAcousticDemoPlayerCameraManager::StaticClass();
}

void AAcousticDemoPlayerController::BeginPlay()
{
    Super::BeginPlay();
    EnsureMappingContextsInstalled();
    SyncPerspectiveFromPawn(GetPawn());
    ApplyCameraPerspectiveLimits();
}

void AAcousticDemoPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    EnsureMappingContextsInstalled();
    EnsurePawnBridgeAttached(InPawn);
    SyncPerspectiveFromPawn(InPawn);
    ApplyCameraPerspectiveLimits();
}

void AAcousticDemoPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    EnsureMappingContextsInstalled();

    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::V, IE_Pressed, this, &AAcousticDemoPlayerController::HandleTogglePerspective);
        InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AAcousticDemoPlayerController::HandleInteract);
        InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AAcousticDemoPlayerController::HandleToggleHUD);
        InputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AAcousticDemoPlayerController::HandleSprintStarted);
        InputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AAcousticDemoPlayerController::HandleSprintCompleted);
        InputComponent->BindKey(EKeys::RightShift, IE_Pressed, this, &AAcousticDemoPlayerController::HandleSprintStarted);
        InputComponent->BindKey(EKeys::RightShift, IE_Released, this, &AAcousticDemoPlayerController::HandleSprintCompleted);
    }
}

void AAcousticDemoPlayerController::EnsureMappingContextsInstalled()
{
    if (!IsLocalController())
    {
        return;
    }

    if (!DefaultMappingContext)
    {
        DefaultMappingContext = LoadObject<UInputMappingContext>(
            nullptr, TEXT("/Game/Input/IMC_Default.IMC_Default"));
    }
    if (!MouseLookMappingContext)
    {
        MouseLookMappingContext = LoadObject<UInputMappingContext>(
            nullptr, TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
    }

    const ULocalPlayer* LP = GetLocalPlayer();
    UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LP
        ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()
        : nullptr;
    if (!InputSubsystem)
    {
        return;
    }

    if (DefaultMappingContext)
    {
        InputSubsystem->RemoveMappingContext(DefaultMappingContext);
        InputSubsystem->AddMappingContext(DefaultMappingContext, MappingPriority);
    }
    if (MouseLookMappingContext)
    {
        InputSubsystem->RemoveMappingContext(MouseLookMappingContext);
        InputSubsystem->AddMappingContext(MouseLookMappingContext, MappingPriority);
    }
}

void AAcousticDemoPlayerController::EnsurePawnBridgeAttached(APawn* InPawn)
{
    ActivePawnBridge = nullptr;
    ACharacter* TargetCharacter = Cast<ACharacter>(InPawn);
    if (!TargetCharacter || TargetCharacter->IsA<AAcousticDemoCharacter>())
    {
        return;
    }

    if (UCharacterMovementComponent* MoveComp = TargetCharacter->GetCharacterMovement())
    {
        MoveComp->GetNavAgentPropertiesRef().bCanSwim = true;
        MoveComp->Buoyancy = 0.95f;
        MoveComp->BrakingDecelerationSwimming = 0.0f;
    }

    UAcousticDemoCharacterAudioBridgeComponent* Bridge =
        TargetCharacter->FindComponentByClass<UAcousticDemoCharacterAudioBridgeComponent>();
    if (!Bridge)
    {
        Bridge = NewObject<UAcousticDemoCharacterAudioBridgeComponent>(
            TargetCharacter, TEXT("AcousticCharacterAudioBridge"));
        if (Bridge)
        {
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
            Bridge->FootstepSound = FootstepSound;
            Bridge->RunFootstepSound = RunFootstepSound;
            Bridge->RegisterComponent();
        }
    }
    ActivePawnBridge = Bridge;
}

void AAcousticDemoPlayerController::SyncPerspectiveFromPawn(const APawn* InPawn)
{
    if (bIsSwitchingPerspective || !IsValid(InPawn))
    {
        return;
    }

    UClass* ThirdPersonClass = ResolvePawnClassForPerspective(false);
    UClass* FirstPersonClass = ResolvePawnClassForPerspective(true);
    if (ThirdPersonClass && FirstPersonClass && ThirdPersonClass != FirstPersonClass)
    {
        bIsFirstPersonMode = !InPawn->IsA(ThirdPersonClass);
    }
}

void AAcousticDemoPlayerController::ApplyCameraPerspectiveLimits()
{
    if (AAcousticDemoPlayerCameraManager* DemoCamMgr = Cast<AAcousticDemoPlayerCameraManager>(PlayerCameraManager))
    {
        DemoCamMgr->SetPerspectiveMode(bIsFirstPersonMode);
    }
}

TSubclassOf<APawn> AAcousticDemoPlayerController::ResolvePawnClassForPerspective(bool bFirstPerson)
{
    const UWorld* World = GetWorld();
    if (const AAcousticDemoGameMode* DemoGM = World ? World->GetAuthGameMode<AAcousticDemoGameMode>() : nullptr)
    {
        if (TSubclassOf<APawn> GMClass = DemoGM->GetCharacterClassForPerspective(bFirstPerson))
        {
            return GMClass;
        }
    }

    if (bFirstPerson)
    {
        if (!FirstPersonPawnClass)
        {
            FirstPersonPawnClass = LoadClass<APawn>(
                nullptr, TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
        }
        return FirstPersonPawnClass ? FirstPersonPawnClass : TSubclassOf<APawn>(AAcousticDemoCharacter::StaticClass());
    }

    if (!ThirdPersonPawnClass)
    {
        ThirdPersonPawnClass = LoadClass<APawn>(
            nullptr, TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
    }
    return ThirdPersonPawnClass ? ThirdPersonPawnClass : TSubclassOf<APawn>(AAcousticDemoCharacter::StaticClass());
}

void AAcousticDemoPlayerController::ToggleCharacterPerspective()
{
    SetCharacterPerspective(!bIsFirstPersonMode);
}

bool AAcousticDemoPlayerController::SetCharacterPerspective(bool bFirstPerson)
{
    UWorld* World = GetWorld();
    APawn* CurrentPawn = GetPawn();
    if (!World || !IsValid(CurrentPawn))
    {
        bIsFirstPersonMode = bFirstPerson;
        ApplyCameraPerspectiveLimits();
        return false;
    }

    TSubclassOf<APawn> TargetClass = ResolvePawnClassForPerspective(bFirstPerson);
    if (!TargetClass)
    {
        return false;
    }

    if (CurrentPawn->IsA(TargetClass) && ResolvePawnClassForPerspective(true) != ResolvePawnClassForPerspective(false))
    {
        bIsFirstPersonMode = bFirstPerson;
        ApplyCameraPerspectiveLimits();
        return true;
    }

    const FVector SavedLocation = CurrentPawn->GetActorLocation();
    const FRotator SavedControlRotation = GetControlRotation();
    const FRotator SavedRotation(0.0, SavedControlRotation.Yaw, 0.0);
    const FVector PreservedVelocity = CurrentPawn->GetVelocity();

    bool bWasSwimming = false;
    if (const ACharacter* CurrentCharacter = Cast<ACharacter>(CurrentPawn))
    {
        if (const UCharacterMovementComponent* CurrentMove = CurrentCharacter->GetCharacterMovement())
        {
            bWasSwimming = (CurrentMove->MovementMode == MOVE_Swimming);
        }
    }

    const bool bPreviousCollision = CurrentPawn->GetActorEnableCollision();
    const bool bPreviousHidden = CurrentPawn->IsHidden();

    bIsSwitchingPerspective = true;
    bIsFirstPersonMode = bFirstPerson;

    CurrentPawn->SetActorEnableCollision(false);
    CurrentPawn->SetActorHiddenInGame(true);
    UnPossess();

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    APawn* NewPawn = World->SpawnActor<APawn>(TargetClass, SavedLocation, SavedRotation, SpawnParams);
    if (!IsValid(NewPawn))
    {
        CurrentPawn->SetActorHiddenInGame(bPreviousHidden);
        CurrentPawn->SetActorEnableCollision(bPreviousCollision);
        Possess(CurrentPawn);
        SetControlRotation(SavedControlRotation);
        bIsSwitchingPerspective = false;
        return false;
    }

    CurrentPawn->Destroy();
    Possess(NewPawn);
    SetControlRotation(SavedControlRotation);

    if (ACharacter* NewCharacter = Cast<ACharacter>(NewPawn))
    {
        if (UCharacterMovementComponent* NewMove = NewCharacter->GetCharacterMovement())
        {
            if (bWasSwimming)
            {
                NewMove->SetMovementMode(MOVE_Swimming);
            }
            NewMove->Velocity = PreservedVelocity;
        }
    }

    if (AAcousticDemoCharacter* FallbackChar = Cast<AAcousticDemoCharacter>(NewPawn))
    {
        if (FallbackChar->IsFirstPersonCamera() != bIsFirstPersonMode)
        {
            FallbackChar->ToggleCameraPerspective();
        }
    }

    bIsSwitchingPerspective = false;
    ApplyCameraPerspectiveLimits();
    return true;
}

void AAcousticDemoPlayerController::InteractWithNearestButton()
{
    UWorld* World = GetWorld();
    const APawn* ControlledPawn = GetPawn();
    if (!World || !IsValid(ControlledPawn))
    {
        return;
    }

    AAcousticDemoButton* NearestButton = nullptr;
    float BestDistSq = FMath::Square(260.0f);
    const FVector Origin = ControlledPawn->GetActorLocation();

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

void AAcousticDemoPlayerController::HandleTogglePerspective()
{
    ToggleCharacterPerspective();
}

void AAcousticDemoPlayerController::HandleInteract()
{
    InteractWithNearestButton();
}

void AAcousticDemoPlayerController::HandleToggleHUD()
{
    if (AAcousticDemoHUD* DemoHUD = Cast<AAcousticDemoHUD>(GetHUD()))
    {
        DemoHUD->ToggleTelemetryOverlay();
    }
}

void AAcousticDemoPlayerController::HandleSprintStarted()
{
    if (IsValid(ActivePawnBridge))
    {
        ActivePawnBridge->SetSprintHeld(true);
    }
}

void AAcousticDemoPlayerController::HandleSprintCompleted()
{
    if (IsValid(ActivePawnBridge))
    {
        ActivePawnBridge->SetSprintHeld(false);
    }
}
