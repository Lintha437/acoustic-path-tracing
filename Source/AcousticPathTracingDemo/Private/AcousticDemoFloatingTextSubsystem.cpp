#include "AcousticDemoFloatingTextSubsystem.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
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
    PaddedFontCache.Reset();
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

    if (UFont* PaddedFont = GetOrCreatePaddedFont(TextComponent->Font))
    {
        if (TextComponent->Font != PaddedFont)
        {
            TextComponent->SetFont(PaddedFont);
        }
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

UFont* UAcousticDemoFloatingTextSubsystem::GetOrCreatePaddedFont(UFont* SourceFont)
{
    if (!IsValid(SourceFont) || SourceFont->FontCacheType != EFontCacheType::Offline || SourceFont->Characters.IsEmpty())
    {
        return SourceFont;
    }

    if (TObjectPtr<UFont>* Cached = PaddedFontCache.Find(SourceFont))
    {
        return Cached->Get();
    }

    for (const TPair<TObjectPtr<UFont>, TObjectPtr<UFont>>& Pair : PaddedFontCache)
    {
        if (Pair.Value.Get() == SourceFont)
        {
            return SourceFont;
        }
    }

    UFont* PaddedFont = DuplicateObject<UFont>(SourceFont, this);
    if (!IsValid(PaddedFont))
    {
        return SourceFont;
    }

    const TArray<FFontCharacter>& OrigChars = SourceFont->Characters;
    int64 TotalPadX = 0;
    int32 PaddedGlyphCount = 0;

    for (int32 Index = 0; Index < OrigChars.Num(); ++Index)
    {
        const FFontCharacter& Orig = OrigChars[Index];
        if (Orig.USize <= 0 || Orig.VSize <= 0 || !SourceFont->Textures.IsValidIndex(Orig.TextureIndex))
        {
            continue;
        }
        if (Index < 256 && FChar::IsWhitespace(static_cast<TCHAR>(Index)))
        {
            continue;
        }

        UTexture2D* PageTexture = SourceFont->Textures[Orig.TextureIndex];
        if (!IsValid(PageTexture))
        {
            continue;
        }

        const FIntPoint TexSize = PageTexture->GetImportedSize();
        const int32 Left1 = Orig.StartU;
        const int32 Top1 = Orig.StartV;
        const int32 Right1 = Orig.StartU + Orig.USize;
        const int32 Bottom1 = Orig.StartV + Orig.VSize;

        int32 LeftGap = Left1;
        int32 RightGap = FMath::Max(0, TexSize.X - Right1);
        int32 TopGap = Top1;
        int32 BottomGap = FMath::Max(0, TexSize.Y - Bottom1);

        for (int32 OtherIdx = 0; OtherIdx < OrigChars.Num(); ++OtherIdx)
        {
            if (OtherIdx == Index)
            {
                continue;
            }
            const FFontCharacter& Other = OrigChars[OtherIdx];
            if (Other.TextureIndex != Orig.TextureIndex || Other.USize <= 0 || Other.VSize <= 0)
            {
                continue;
            }

            const int32 Left2 = Other.StartU;
            const int32 Top2 = Other.StartV;
            const int32 Right2 = Other.StartU + Other.USize;
            const int32 Bottom2 = Other.StartV + Other.VSize;

            if (Top1 < Bottom2 && Top2 < Bottom1)
            {
                if (Right2 <= Left1)
                {
                    LeftGap = FMath::Min(LeftGap, Left1 - Right2);
                }
                else if (Left2 >= Right1)
                {
                    RightGap = FMath::Min(RightGap, Left2 - Right1);
                }
            }

            if (Left1 < Right2 && Left2 < Right1)
            {
                if (Bottom2 <= Top1)
                {
                    TopGap = FMath::Min(TopGap, Top1 - Bottom2);
                }
                else if (Top2 >= Bottom1)
                {
                    BottomGap = FMath::Min(BottomGap, Top2 - Bottom1);
                }
            }
        }

        const int32 PadLeft = FMath::Clamp(FMath::Min(DesiredGlyphAtlasPadPx, LeftGap / 2), 0, DesiredGlyphAtlasPadPx);
        const int32 PadRight = FMath::Clamp(FMath::Min(DesiredGlyphAtlasPadPx, RightGap / 2), 0, DesiredGlyphAtlasPadPx);
        const int32 PadTop = FMath::Clamp(FMath::Min(DesiredGlyphAtlasPadPx, TopGap / 2), 0, DesiredGlyphAtlasPadPx);
        const int32 PadBottom = FMath::Clamp(FMath::Min(DesiredGlyphAtlasPadPx, BottomGap / 2), 0, DesiredGlyphAtlasPadPx);

        FFontCharacter& Dest = PaddedFont->Characters[Index];
        Dest.StartU = Orig.StartU - PadLeft;
        Dest.USize = Orig.USize + PadLeft + PadRight;
        Dest.StartV = Orig.StartV - PadTop;
        Dest.VSize = Orig.VSize + PadTop + PadBottom;
        Dest.VerticalOffset = Orig.VerticalOffset - PadTop;

        if (Index >= 33 && Index <= 126)
        {
            TotalPadX += (PadLeft + PadRight);
            ++PaddedGlyphCount;
        }
    }

    if (PaddedGlyphCount > 0)
    {
        const int32 AveragePadX = static_cast<int32>(FMath::RoundToInt(static_cast<double>(TotalPadX) / static_cast<double>(PaddedGlyphCount)));
        PaddedFont->Kerning = SourceFont->Kerning - AveragePadX + DesiredVisualKerningBiasPx;
    }

    PaddedFontCache.Add(SourceFont, PaddedFont);
    return PaddedFont;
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
