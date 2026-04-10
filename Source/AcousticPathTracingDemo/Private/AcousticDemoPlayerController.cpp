#include "AcousticDemoPlayerController.h"

#include "AcousticDemoCharacter.h"
#include "AcousticDemoHUD.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

void AAcousticDemoPlayerController::BeginPlay()
{
    Super::BeginPlay();
    EnsureMappingContextInstalled();
}

void AAcousticDemoPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    EnsureMappingContextInstalled();
}

void AAcousticDemoPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::V, IE_Pressed, this, &AAcousticDemoPlayerController::HandleToggleCamera);
        InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AAcousticDemoPlayerController::HandleToggleHUD);
    }
}

void AAcousticDemoPlayerController::EnsureMappingContextInstalled()
{
    if (!IsLocalController())
    {
        return;
    }

    if (!DefaultMappingContext)
    {
        DefaultMappingContext = LoadObject<UInputMappingContext>(
            nullptr, TEXT("/Game/Input/IMC_AcousticDemo.IMC_AcousticDemo"));
    }

    if (!DefaultMappingContext)
    {
        return;
    }

    if (const ULocalPlayer* LP = GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            InputSubsystem->RemoveMappingContext(DefaultMappingContext);
            InputSubsystem->AddMappingContext(DefaultMappingContext, MappingPriority);
        }
    }
}

void AAcousticDemoPlayerController::HandleToggleCamera()
{
    if (AAcousticDemoCharacter* DemoChar = Cast<AAcousticDemoCharacter>(GetPawn()))
    {
        DemoChar->ToggleCameraPerspective();
    }
}

void AAcousticDemoPlayerController::HandleToggleHUD()
{
    if (AAcousticDemoHUD* DemoHUD = Cast<AAcousticDemoHUD>(GetHUD()))
    {
        DemoHUD->ToggleTelemetryOverlay();
    }
}
