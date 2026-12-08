#include "AcousticDemoFixtures.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    UStaticMesh* FindBasicCubeMesh()
    {
        return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    }

    UMaterialInterface* FindBaseGridMaterial()
    {
        if (UMaterialInterface* CustomGrid = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_AcousticGrid.M_AcousticGrid")))
        {
            return CustomGrid;
        }
        return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"));
    }

    UMaterialInterface* FindBaseSolidMaterial()
    {
        if (UMaterialInterface* CustomSolid = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_AcousticSolid.M_AcousticSolid")))
        {
            return CustomSolid;
        }
        return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
    }
}

AAcousticDemoBlock::AAcousticDemoBlock()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    BlockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockMesh"));
    BlockMesh->SetupAttachment(SceneRoot);
    // Offset center-pivoted 100cm cube so [0..100] cm aligns with architectural corner placement.
    BlockMesh->SetRelativeLocation(FVector(50.0, 50.0, 50.0));
    BlockMesh->SetCollisionProfileName(TEXT("BlockAll"));
    BlockMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    BlockMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeFinder.Succeeded())
    {
        BlockMesh->SetStaticMesh(CubeFinder.Object);
    }
}

void AAcousticDemoBlock::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    if (IsValid(BlockMesh))
    {
        if (IsValid(OverrideMaterial))
        {
            BlockMesh->SetMaterial(0, OverrideMaterial);
        }
        else if (!BlockMesh->GetMaterial(0))
        {
            if (UMaterialInterface* GridMat = FindBaseGridMaterial())
            {
                BlockMesh->SetMaterial(0, GridMat);
            }
        }
    }
}

void AAcousticDemoBlock::ApplyThemeColor(const FLinearColor& Color)
{
    if (!IsValid(BlockMesh) || !bUseThemeColor)
    {
        return;
    }

    if (!IsValid(DynamicMaterial))
    {
        UMaterialInterface* BaseMat = IsValid(OverrideMaterial) ? OverrideMaterial.Get() : BlockMesh->GetMaterial(0);
        if (!BaseMat)
        {
            BaseMat = FindBaseGridMaterial();
        }
        if (BaseMat)
        {
            DynamicMaterial = UMaterialInstanceDynamic::Create(BaseMat, this);
            BlockMesh->SetMaterial(0, DynamicMaterial);
        }
    }

    if (IsValid(DynamicMaterial))
    {
        DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
        DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Color);
    }
}

AAcousticDemoButton::AAcousticDemoButton()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    BasePlateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BasePlateMesh"));
    BasePlateMesh->SetupAttachment(SceneRoot);
    BasePlateMesh->SetRelativeLocation(FVector(0.0, 0.0, 4.0));
    BasePlateMesh->SetRelativeScale3D(FVector(1.3, 1.3, 0.08));
    BasePlateMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    CapMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CapMesh"));
    CapMesh->SetupAttachment(SceneRoot);
    CapMesh->SetRelativeLocation(FVector(0.0, 0.0, 9.0));
    CapMesh->SetRelativeScale3D(FVector(1.0, 1.0, 0.06));
    CapMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    TriggerBox->SetupAttachment(SceneRoot);
    TriggerBox->SetRelativeLocation(FVector(0.0, 0.0, 45.0));
    TriggerBox->SetBoxExtent(FVector(72.0, 72.0, 45.0));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
    LabelText->SetupAttachment(SceneRoot);
    LabelText->SetRelativeLocation(FVector(0.0, 0.0, 46.0));
    LabelText->SetHorizontalAlignment(EHTA_Center);
    LabelText->SetVerticalAlignment(EVRTA_TextCenter);
    LabelText->SetWorldSize(20.0f);
    LabelText->SetTextRenderColor(FColor(230, 245, 255));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeFinder.Succeeded())
    {
        BasePlateMesh->SetStaticMesh(CubeFinder.Object);
        CapMesh->SetStaticMesh(CubeFinder.Object);
    }
}

void AAcousticDemoButton::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshVisuals();
}

void AAcousticDemoButton::BeginPlay()
{
    Super::BeginPlay();
    RefreshVisuals();

    if (IsValid(TriggerBox))
    {
        TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AAcousticDemoButton::HandleTriggerBeginOverlap);
    }
}

void AAcousticDemoButton::RefreshVisuals()
{
    if (IsValid(LabelText))
    {
        LabelText->SetText(ButtonLabel);
    }

    if (IsValid(CapMesh))
    {
        if (!IsValid(CapMaterial))
        {
            if (UMaterialInterface* SolidMat = FindBaseSolidMaterial())
            {
                CapMaterial = UMaterialInstanceDynamic::Create(SolidMat, this);
                CapMesh->SetMaterial(0, CapMaterial);
            }
        }
        if (IsValid(CapMaterial))
        {
            CapMaterial->SetVectorParameterValue(TEXT("BaseColor"), ButtonColor);
            CapMaterial->SetVectorParameterValue(TEXT("Color"), ButtonColor);
        }
    }
}

void AAcousticDemoButton::HandleTriggerBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    if (!IsValid(OtherActor) || OtherActor == this)
    {
        return;
    }

    const UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const double Now = World->GetTimeSeconds();
    if (const double* Previous = LastOverlapTimeByActor.Find(OtherActor))
    {
        if ((Now - *Previous) < static_cast<double>(OverlapCooldownSeconds))
        {
            return;
        }
    }

    LastOverlapTimeByActor.Add(OtherActor, Now);
    PressButton();
}

void AAcousticDemoButton::PressButton()
{
    ButtonPressed.Broadcast();
}

AAcousticDemoTeleporterDest::AAcousticDemoTeleporterDest()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
    PadMesh->SetupAttachment(SceneRoot);
    PadMesh->SetRelativeLocation(FVector(0.0, 0.0, 4.0));
    PadMesh->SetRelativeScale3D(FVector(1.8, 1.8, 0.08));
    PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
    LabelText->SetupAttachment(SceneRoot);
    LabelText->SetRelativeLocation(FVector(0.0, 0.0, 56.0));
    LabelText->SetHorizontalAlignment(EHTA_Center);
    LabelText->SetVerticalAlignment(EVRTA_TextCenter);
    LabelText->SetWorldSize(22.0f);
    LabelText->SetTextRenderColor(FColor(180, 255, 210));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderFinder.Succeeded())
    {
        PadMesh->SetStaticMesh(CylinderFinder.Object);
    }
}

void AAcousticDemoTeleporterDest::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshVisuals();
}

void AAcousticDemoTeleporterDest::RefreshVisuals()
{
    if (IsValid(LabelText))
    {
        LabelText->SetText(DestinationName);
    }

    if (IsValid(PadMesh))
    {
        if (!IsValid(PadMaterial))
        {
            if (UMaterialInterface* SolidMat = FindBaseSolidMaterial())
            {
                PadMaterial = UMaterialInstanceDynamic::Create(SolidMat, this);
                PadMesh->SetMaterial(0, PadMaterial);
            }
        }
        if (IsValid(PadMaterial))
        {
            PadMaterial->SetVectorParameterValue(TEXT("BaseColor"), PadColor);
            PadMaterial->SetVectorParameterValue(TEXT("Color"), PadColor);
        }
    }
}

FTransform AAcousticDemoTeleporterDest::GetArrivalTransform() const
{
    FTransform Arrival = GetActorTransform();
    Arrival.AddToTranslation(FVector(0.0, 0.0, 96.0));
    Arrival.SetScale3D(FVector::OneVector);
    return Arrival;
}

AAcousticDemoTeleporterSender::AAcousticDemoTeleporterSender()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
    PadMesh->SetupAttachment(SceneRoot);
    PadMesh->SetRelativeLocation(FVector(0.0, 0.0, 4.0));
    PadMesh->SetRelativeScale3D(FVector(1.8, 1.8, 0.08));
    PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
    TriggerBox->SetupAttachment(SceneRoot);
    TriggerBox->SetRelativeLocation(FVector(0.0, 0.0, 60.0));
    TriggerBox->SetBoxExtent(FVector(85.0, 85.0, 60.0));
    TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
    LabelText->SetupAttachment(SceneRoot);
    LabelText->SetRelativeLocation(FVector(0.0, 0.0, 68.0));
    LabelText->SetHorizontalAlignment(EHTA_Center);
    LabelText->SetVerticalAlignment(EVRTA_TextCenter);
    LabelText->SetWorldSize(22.0f);
    LabelText->SetTextRenderColor(FColor(180, 225, 255));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderFinder.Succeeded())
    {
        PadMesh->SetStaticMesh(CylinderFinder.Object);
    }
}

void AAcousticDemoTeleporterSender::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshVisuals();
}

void AAcousticDemoTeleporterSender::BeginPlay()
{
    Super::BeginPlay();
    RefreshVisuals();

    if (IsValid(TriggerBox))
    {
        TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AAcousticDemoTeleporterSender::HandleTriggerBeginOverlap);
    }
}

void AAcousticDemoTeleporterSender::RefreshVisuals()
{
    if (IsValid(LabelText))
    {
        const FText EffectiveText = !SenderLabel.IsEmpty()
            ? SenderLabel
            : (IsValid(Destination) ? Destination->DestinationName : FText::FromString(TEXT("Unlinked")));
        LabelText->SetText(EffectiveText);
    }

    if (IsValid(PadMesh))
    {
        if (!IsValid(PadMaterial))
        {
            if (UMaterialInterface* SolidMat = FindBaseSolidMaterial())
            {
                PadMaterial = UMaterialInstanceDynamic::Create(SolidMat, this);
                PadMesh->SetMaterial(0, PadMaterial);
            }
        }
        if (IsValid(PadMaterial))
        {
            const FLinearColor EffectiveColor = IsValid(Destination) ? Destination->PadColor : PadColor;
            PadMaterial->SetVectorParameterValue(TEXT("BaseColor"), EffectiveColor);
            PadMaterial->SetVectorParameterValue(TEXT("Color"), EffectiveColor);
        }
    }
}

void AAcousticDemoTeleporterSender::HandleTriggerBeginOverlap(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    if (!IsValid(Destination) || !IsValid(OtherActor) || OtherActor == this)
    {
        return;
    }

    APawn* OverlappingPawn = Cast<APawn>(OtherActor);
    if (!OverlappingPawn)
    {
        return;
    }

    const UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const double Now = World->GetTimeSeconds();
    if (const double* Previous = LastTeleportTimeByActor.Find(OverlappingPawn))
    {
        if ((Now - *Previous) < static_cast<double>(CooldownSeconds))
        {
            return;
        }
    }
    LastTeleportTimeByActor.Add(OverlappingPawn, Now);

    const FTransform TargetTransform = Destination->GetArrivalTransform();
    OverlappingPawn->TeleportTo(TargetTransform.GetLocation(), TargetTransform.Rotator(), false, true);
    if (AController* PawnController = OverlappingPawn->GetController())
    {
        PawnController->SetControlRotation(TargetTransform.Rotator());
    }
}

AAcousticDemoThemeManager::AAcousticDemoThemeManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AAcousticDemoThemeManager::BeginPlay()
{
    Super::BeginPlay();

    for (int32 Index = 0; Index < ThemeButtons.Num(); ++Index)
    {
        AAcousticDemoButton* Button = ThemeButtons[Index];
        if (!IsValid(Button))
        {
            continue;
        }
        if (Index == 0)
        {
            Button->ButtonPressed.AddDynamic(this, &AAcousticDemoThemeManager::HandleThemeButtonZero);
        }
        else if (Index == 1)
        {
            Button->ButtonPressed.AddDynamic(this, &AAcousticDemoThemeManager::HandleThemeButtonOne);
        }
        else if (Index == 2)
        {
            Button->ButtonPressed.AddDynamic(this, &AAcousticDemoThemeManager::HandleThemeButtonTwo);
        }
    }

    SetLevelStyle(StyleIndex);
}

void AAcousticDemoThemeManager::SetLevelStyle(int32 NewStyleIndex)
{
    StyleIndex = FMath::Clamp(NewStyleIndex, 0, 2);

    FLinearColor FloorColor(0.258f, 0.237f, 0.542f, 1.0f);
    FLinearColor BlockColor(0.32f, 0.36f, 0.44f, 1.0f);

    if (StyleIndex == 0)
    {
        // Dark
        FloorColor = FLinearColor(0.122f, 0.122f, 0.122f, 1.0f);
        BlockColor = FLinearColor(0.20f, 0.21f, 0.23f, 1.0f);
    }
    else if (StyleIndex == 1)
    {
        // Light
        FloorColor = FLinearColor(0.510f, 0.510f, 0.510f, 1.0f);
        BlockColor = FLinearColor(0.74f, 0.76f, 0.78f, 1.0f);
    }

    if (UWorld* World = GetWorld())
    {
        for (TActorIterator<AAcousticDemoBlock> It(World); It; ++It)
        {
            AAcousticDemoBlock* Block = *It;
            if (!IsValid(Block) || !Block->bUseThemeColor)
            {
                continue;
            }
            if (Block->ColorGroup == EAcousticDemoColorGroup::Floor)
            {
                Block->ApplyThemeColor(FloorColor);
            }
            else if (Block->ColorGroup == EAcousticDemoColorGroup::Blocks)
            {
                Block->ApplyThemeColor(BlockColor);
            }
        }
    }
}

void AAcousticDemoThemeManager::HandleThemeButtonZero()
{
    SetLevelStyle(0);
}

void AAcousticDemoThemeManager::HandleThemeButtonOne()
{
    SetLevelStyle(1);
}

void AAcousticDemoThemeManager::HandleThemeButtonTwo()
{
    SetLevelStyle(2);
}
