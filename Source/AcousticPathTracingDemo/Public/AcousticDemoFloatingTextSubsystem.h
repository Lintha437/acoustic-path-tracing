#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AcousticDemoFloatingTextSubsystem.generated.h"

class AActor;
class UFont;
class UMaterialInterface;
class UTextRenderComponent;

/**
 * World subsystem that orients all world-space floating text components toward the active camera.
 *
 * Automatically discovers every UTextRenderComponent in the active game world at BeginPlay and
 * on dynamic actor spawn, promotes static text components to Movable at runtime, and rotates
 * each text component along both horizontal (yaw) and vertical (pitch) axes with zero roll so
 * floating labels remain legible from any viewing angle.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API UAcousticDemoFloatingTextSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    /** Creates the subsystem only for runtime game and PIE worlds to avoid mutating editor maps. */
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

    /** Discovers existing floating text components and subscribes to future actor spawns. */
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    /** Unsubscribes from actor spawn notifications and clears tracked references. */
    virtual void Deinitialize() override;

    /** Rotates all tracked floating text components to face the active player camera. */
    virtual void Tick(float DeltaTime) override;

    /** Returns the profiling stat identifier required by UTickableWorldSubsystem. */
    virtual TStatId GetStatId() const override;

    /**
     * Scans an actor and registers all owned UTextRenderComponent instances for camera billboarding.
     *
     * @param Actor Actor whose text render components should be tracked.
     */
    void RegisterActorTextComponents(AActor* Actor);

    /**
     * Registers a single text render component for two-axis camera billboarding.
     *
     * @param TextComponent Text component to track; static components are promoted to Movable.
     */
    void RegisterTextComponent(UTextRenderComponent* TextComponent);

    /**
     * Orients all currently tracked floating text components toward the specified world-space camera position.
     *
     * @param CameraLocation World-space location of the viewer camera in centimeters.
     */
    void UpdateTrackedTextComponents(const FVector& CameraLocation);

    /**
     * Returns the number of currently valid floating text components tracked by this subsystem.
     *
     * @return Count of live tracked UTextRenderComponent instances.
     */
    int32 GetTrackedTextComponentCount() const;

    /**
     * Returns the unlit outlined SDF text material applied to tracked floating text components.
     *
     * @return Loaded outlined text material, or nullptr if the asset is unavailable.
     */
    UMaterialInterface* GetOutlinedTextMaterial() const;

    /**
     * Returns a transient runtime copy of SourceFont whose glyph atlas rectangles are padded outward
     * on all four sides (clamped safely against neighboring glyphs and texture borders) with kerning
     * compensated so outer SDF outlines render without quad-edge clipping and without UV stretching.
     *
     * @param SourceFont Original offline UFont assigned to a UTextRenderComponent.
     * @return Cached padded UFont copy, or SourceFont if padding is not applicable.
     */
    UFont* GetOrCreatePaddedFont(UFont* SourceFont);

    /**
     * Computes a world-space rotation whose +X front face aims directly at the camera along both
     * horizontal (yaw) and vertical (pitch) axes while keeping roll locked to zero.
     *
     * @param TextLocation     World-space location of the floating text component.
     * @param CameraLocation   World-space location of the camera.
     * @param FallbackRotation Existing rotation used when the camera coincides with or sits directly over the text.
     * @param MaxPitchDegrees  Maximum absolute pitch angle in degrees to prevent zenith gimbal flips.
     * @return Camera-facing world rotation with zero roll.
     */
    static FRotator ComputeCameraFacingRotation(
        const FVector& TextLocation,
        const FVector& CameraLocation,
        const FRotator& FallbackRotation,
        float MaxPitchDegrees = 85.0f);

private:
    /** Handles newly spawned actors by registering any UTextRenderComponent they own. */
    void HandleActorSpawned(AActor* SpawnedActor);

    /** Resolves the active local player camera location for the given world. */
    static bool ResolveCameraLocation(const UWorld& World, FVector& OutCameraLocation);

    /** Maximum vertical tilt applied when aiming text toward an elevated or lowered camera. */
    static constexpr float DefaultMaxPitchDegrees = 85.0f;

    /** Target per-side atlas padding in texels expanded 1:1 on both glyph quad and UV rectangle. */
    static constexpr int32 DesiredGlyphAtlasPadPx = 3;

    /** Net extra character advance in font texels after compensating for padded glyph quad width. */
    static constexpr int32 DesiredVisualKerningBiasPx = 1;

    /** Asset path of the unlit translucent SDF material adding a thin black outer outline around floating text. */
    static constexpr const TCHAR* OutlinedTextMaterialPath = TEXT("/Game/Materials/M_FloatingText_Outlined.M_FloatingText_Outlined");

    /** Cached outlined text material applied to all tracked floating text components. */
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> OutlinedTextMaterial = nullptr;

    /** Cache mapping original offline UFont assets to runtime padded copies with unstretched UVs. */
    UPROPERTY(Transient)
    TMap<TObjectPtr<UFont>, TObjectPtr<UFont>> PaddedFontCache;

    /** Weak references to all floating text components currently oriented toward the camera. */
    TArray<TWeakObjectPtr<UTextRenderComponent>> TrackedTextComponents;

    /** Delegate handle for world actor spawn notifications. */
    FDelegateHandle ActorSpawnedHandle;
};
