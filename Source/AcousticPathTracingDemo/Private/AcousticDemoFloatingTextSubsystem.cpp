#include "AcousticDemoFloatingTextSubsystem.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

bool UAcousticDemoFloatingTextSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }

    const UWorld* World = Cast<UWorld>(Outer);
    return World != nullptr && World->IsGameWorld();
}

void UAcousticDemoFloatingTextSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);

    TrackedTextComponents.Reset();
    OutlinedTextMaterial = LoadObject<UMaterialInterface>(nullptr, OutlinedTextMaterialPath);

    for (TActorIterator<AActor> It(&InWorld); It; ++It)
    {
        RegisterActorTextComponents(*It);
    }

    ActorSpawnedHandle = InWorld.AddOnActorSpawnedHandler(
        FOnActorSpawned::FDelegate::CreateUObject(this, &UAcousticDemoFloatingTextSubsystem::HandleActorSpawned));
}

void UAcousticDemoFloatingTextSubsystem::Deinitialize()
{
    if (UWorld* World = GetWorld())
    {
        if (ActorSpawnedHandle.IsValid())
        {
            World->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
            ActorSpawnedHandle.Reset();
        }
    }

    TrackedTextComponents.Reset();
    OutlinedTextMaterial = nullptr;
    Super::Deinitialize();
}

void UAcousticDemoFloatingTextSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const UWorld* World = GetWorld();
    if (!World || TrackedTextComponents.IsEmpty())
    {
        return;
    }

    FVector CameraLocation = FVector::ZeroVector;
    if (!ResolveCameraLocation(*World, CameraLocation))
    {
        return;
    }

    UpdateTrackedTextComponents(CameraLocation);
}

TStatId UAcousticDemoFloatingTextSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UAcousticDemoFloatingTextSubsystem, STATGROUP_Tickables);
}

void UAcousticDemoFloatingTextSubsystem::RegisterActorTextComponents(AActor* Actor)
{
    if (!IsValid(Actor))
    {
        return;
    }

    TInlineComponentArray<UTextRenderComponent*> TextComponents;
    Actor->GetComponents<UTextRenderComponent>(TextComponents);
    for (UTextRenderComponent* TextComponent : TextComponents)
    {
        RegisterTextComponent(TextComponent);
    }
}

void UAcousticDemoFloatingTextSubsystem::RegisterTextComponent(UTextRenderComponent* TextComponent)
{
    if (!IsValid(TextComponent))
    {
        return;
    }

    if (TextComponent->Mobility != EComponentMobility::Movable)
    {
        TextComponent->SetMobility(EComponentMobility::Movable);
    }

    if (!IsValid(OutlinedTextMaterial))
    {
        OutlinedTextMaterial = LoadObject<UMaterialInterface>(nullptr, OutlinedTextMaterialPath);
    }
    if (IsValid(OutlinedTextMaterial) && TextComponent->TextMaterial != OutlinedTextMaterial)
    {
        TextComponent->SetTextMaterial(OutlinedTextMaterial);
    }

    if (TextComponent->HorizSpacingAdjust < DefaultHorizSpacingAdjust)
    {
        TextComponent->SetHorizSpacingAdjust(DefaultHorizSpacingAdjust);
    }
    if (TextComponent->VertSpacingAdjust < DefaultVertSpacingAdjust)
    {
        TextComponent->SetVertSpacingAdjust(DefaultVertSpacingAdjust);
    }

    const TWeakObjectPtr<UTextRenderComponent> WeakText(TextComponent);
    if (!TrackedTextComponents.Contains(WeakText))
    {
        TrackedTextComponents.Add(WeakText);
    }
}

void UAcousticDemoFloatingTextSubsystem::UpdateTrackedTextComponents(const FVector& CameraLocation)
{
    for (int32 Index = TrackedTextComponents.Num() - 1; Index >= 0; --Index)
    {
        UTextRenderComponent* TextComponent = TrackedTextComponents[Index].Get();
        if (!IsValid(TextComponent))
        {
            TrackedTextComponents.RemoveAtSwap(Index, EAllowShrinking::No);
            continue;
        }

        if (!TextComponent->IsRegistered())
        {
            continue;
        }

        const FRotator TargetRotation = ComputeCameraFacingRotation(
            TextComponent->GetComponentLocation(),
            CameraLocation,
            TextComponent->GetComponentRotation(),
            DefaultMaxPitchDegrees);

        TextComponent->SetWorldRotation(TargetRotation, false, nullptr, ETeleportType::TeleportPhysics);
    }
}

int32 UAcousticDemoFloatingTextSubsystem::GetTrackedTextComponentCount() const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<UTextRenderComponent>& WeakText : TrackedTextComponents)
    {
        if (WeakText.IsValid())
        {
            ++Count;
        }
    }
    return Count;
}

UMaterialInterface* UAcousticDemoFloatingTextSubsystem::GetOutlinedTextMaterial() const
{
    return OutlinedTextMaterial;
}

FRotator UAcousticDemoFloatingTextSubsystem::ComputeCameraFacingRotation(
    const FVector& TextLocation,
    const FVector& CameraLocation,
    const FRotator& FallbackRotation,
    float MaxPitchDegrees)
{
    const FVector ToCamera = CameraLocation - TextLocation;
    if (ToCamera.SizeSquared() <= KINDA_SMALL_NUMBER)
    {
        return FRotator(
            FMath::Clamp(FallbackRotation.Pitch, static_cast<double>(-MaxPitchDegrees), static_cast<double>(MaxPitchDegrees)),
            FallbackRotation.Yaw,
            0.0);
    }

    const double HorizontalDistance = FMath::Sqrt(ToCamera.X * ToCamera.X + ToCamera.Y * ToCamera.Y);
    const double YawDegrees = (HorizontalDistance > KINDA_SMALL_NUMBER)
        ? FMath::RadiansToDegrees(FMath::Atan2(ToCamera.Y, ToCamera.X))
        : FallbackRotation.Yaw;

    const double PitchDegrees = FMath::Clamp(
        FMath::RadiansToDegrees(FMath::Atan2(ToCamera.Z, FMath::Max(HorizontalDistance, static_cast<double>(KINDA_SMALL_NUMBER)))),
        static_cast<double>(-MaxPitchDegrees),
        static_cast<double>(MaxPitchDegrees));

    return FRotator(PitchDegrees, YawDegrees, 0.0);
}

void UAcousticDemoFloatingTextSubsystem::HandleActorSpawned(AActor* SpawnedActor)
{
    RegisterActorTextComponents(SpawnedActor);
}

bool UAcousticDemoFloatingTextSubsystem::ResolveCameraLocation(const UWorld& World, FVector& OutCameraLocation)
{
    const APlayerController* PlayerController = World.GetFirstPlayerController();
    if (!IsValid(PlayerController))
    {
        return false;
    }

    if (IsValid(PlayerController->PlayerCameraManager))
    {
        OutCameraLocation = PlayerController->PlayerCameraManager->GetCameraLocation();
        return true;
    }

    FRotator ViewRotation = FRotator::ZeroRotator;
    PlayerController->GetPlayerViewPoint(OutCameraLocation, ViewRotation);
    return true;
}
