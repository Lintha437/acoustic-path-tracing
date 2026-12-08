#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AcousticDemoFixtures.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Color palette category applied to level geometry blocks by AAcousticDemoThemeManager. */
UENUM(BlueprintType)
enum class EAcousticDemoColorGroup : uint8
{
    /** Ground floor plane. */
    Floor UMETA(DisplayName = "Floor"),
    /** Structural walls, ceilings, pool walls, and ramps. */
    Blocks UMETA(DisplayName = "Blocks"),
    /** Accent barriers or markers that retain explicit material overrides. */
    Custom UMETA(DisplayName = "Custom")
};

/** Multicast delegate broadcast when an AAcousticDemoButton is pressed or stepped on. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAcousticDemoButtonPressed);

/**
 * Corner-anchored geometric block or ramp used to build GASP-free acoustic test chambers, pools, and halls.
 *
 * Uses Unreal Engine's built-in Cube mesh offset to [0..100] cm per axis in local space so actor transforms
 * match standard 1-meter corner-aligned architectural layout coordinates.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoBlock : public AActor
{
    GENERATED_BODY()

public:
    /** Creates the corner-aligned cube mesh component with visibility and pawn collision enabled. */
    AAcousticDemoBlock();

    /** When true, AAcousticDemoThemeManager updates this block's base color according to ColorGroup. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo Block")
    bool bUseThemeColor = true;

    /** Theme palette group assigned when bUseThemeColor is enabled. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo Block")
    EAcousticDemoColorGroup ColorGroup = EAcousticDemoColorGroup::Blocks;

    /** Optional explicit material override applied to the cube mesh. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo Block")
    TObjectPtr<UMaterialInterface> OverrideMaterial = nullptr;

    /**
     * Updates the block's visual material color using a dynamic material instance.
     *
     * @param Color Linear tint color applied to the block surface.
     */
    UFUNCTION(BlueprintCallable, Category = "Demo Block")
    void ApplyThemeColor(const FLinearColor& Color);

    /** Returns the primary static mesh component for material or collision inspection. */
    UStaticMeshComponent* GetBlockMesh() const { return BlockMesh; }

protected:
    /** Applies any configured OverrideMaterial on construction. */
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> BlockMesh = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial = nullptr;
};

/**
 * Interactive floor pressure plate and E-key button exposing a zero-parameter ButtonPressed delegate.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoButton : public AActor
{
    GENERATED_BODY()

public:
    /** Creates the pressure-plate trigger box, plate meshes, and floating label. */
    AAcousticDemoButton();

    /** Broadcast whenever a player steps onto the trigger or activates the button manually. */
    UPROPERTY(BlueprintAssignable, Category = "Demo Button")
    FOnAcousticDemoButtonPressed ButtonPressed;

    /** Label text displayed above the button. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo Button")
    FText ButtonLabel = FText::FromString(TEXT("Press"));

    /** Tint color applied to the active pressure-plate cap. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo Button")
    FLinearColor ButtonColor = FLinearColor(0.10f, 0.72f, 0.92f, 1.0f);

    /** Optional theme index applied when linked to AAcousticDemoThemeManager (-1 = unused). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo Button")
    int32 TargetThemeIndex = -1;

    /** Minimum seconds between consecutive overlap activations per actor. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Demo Button", meta = (ClampMin = "0.05"))
    float OverlapCooldownSeconds = 0.25f;

    /** Immediately broadcasts ButtonPressed without waiting for overlap cooldown. */
    UFUNCTION(BlueprintCallable, Category = "Demo Button")
    void PressButton();

protected:
    /** Registers overlap binding and synchronizes label visuals. */
    virtual void BeginPlay() override;

    /** Updates label text and plate color in editor and runtime construction. */
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> BasePlateMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> CapMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UBoxComponent> TriggerBox = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UTextRenderComponent> LabelText = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> CapMaterial = nullptr;

    TMap<TWeakObjectPtr<AActor>, double> LastOverlapTimeByActor;

    UFUNCTION()
    void HandleTriggerBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);

    void RefreshVisuals();
};

/**
 * Arrival pad marking an intra-level teleport destination inside the AcousticLevel test lab.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoTeleporterDest : public AActor
{
    GENERATED_BODY()

public:
    /** Creates the destination pad mesh and floating station title. */
    AAcousticDemoTeleporterDest();

    /** Display title rendered above the arrival pad. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleporter")
    FText DestinationName = FText::FromString(TEXT("Destination"));

    /** Tint color applied to the arrival pad. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleporter")
    FLinearColor PadColor = FLinearColor(0.12f, 0.78f, 0.45f, 1.0f);

    /** Returns the world transform where an arriving pawn capsule should be placed. */
    UFUNCTION(BlueprintPure, Category = "Teleporter")
    FTransform GetArrivalTransform() const;

protected:
    /** Updates pad label and color. */
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> PadMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UTextRenderComponent> LabelText = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> PadMaterial = nullptr;

    void RefreshVisuals();
};

/**
 * Sender pressure plate that teleports an overlapping player pawn to a linked AAcousticDemoTeleporterDest.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoTeleporterSender : public AActor
{
    GENERATED_BODY()

public:
    /** Creates the sender pad mesh, trigger box, and destination label. */
    AAcousticDemoTeleporterSender();

    /** Target arrival pad receiving overlapping pawns. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleporter")
    TObjectPtr<AAcousticDemoTeleporterDest> Destination = nullptr;

    /** Optional override label when Destination is not yet assigned. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleporter")
    FText SenderLabel = FText::GetEmpty();

    /** Pad accent tint color. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleporter")
    FLinearColor PadColor = FLinearColor(0.12f, 0.52f, 0.95f, 1.0f);

    /** Minimum seconds between teleports for the same actor. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleporter", meta = (ClampMin = "0.1"))
    float CooldownSeconds = 0.75f;

protected:
    /** Binds overlap dispatch and refreshes pad labels. */
    virtual void BeginPlay() override;

    /** Updates pad label and color in editor and runtime construction. */
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> PadMesh = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UBoxComponent> TriggerBox = nullptr;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UTextRenderComponent> LabelText = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> PadMaterial = nullptr;

    TMap<TWeakObjectPtr<AActor>, double> LastTeleportTimeByActor;

    UFUNCTION()
    void HandleTriggerBeginOverlap(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);

    void RefreshVisuals();
};

/**
 * Coordinates level color themes (Dark, Light, Colorful) across AAcousticDemoBlock actors.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoThemeManager : public AActor
{
    GENERATED_BODY()

public:
    /** Initializes default Dark, Light, and Colorful theme presets. */
    AAcousticDemoThemeManager();

    /** Currently active theme index (0 = Dark, 1 = Light, 2 = Colorful). Defaults to Light. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
    int32 StyleIndex = 1;

    /** Optional buttons mapped to themes 0, 1, and 2. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
    TArray<TObjectPtr<AAcousticDemoButton>> ThemeButtons;

    /** Applies the selected theme index to all themed AAcousticDemoBlock actors in the world. */
    UFUNCTION(BlueprintCallable, Category = "Theme")
    void SetLevelStyle(int32 NewStyleIndex);

protected:
    /** Binds linked ThemeButtons and applies initial theme colors. */
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void HandleThemeButtonZero();

    UFUNCTION()
    void HandleThemeButtonOne();

    UFUNCTION()
    void HandleThemeButtonTwo();
};
