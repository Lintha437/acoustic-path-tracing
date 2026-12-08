#include "AcousticDemoGameMode.h"

#include "AcousticDemoCharacter.h"
#include "AcousticDemoHUD.h"
#include "AcousticDemoPlayerController.h"
#include "Components/BrushComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PhysicsVolume.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BoxElem.h"
#include "UObject/ConstructorHelpers.h"
#include "WaterBodyActor.h"
#include "WaterBodyComponent.h"

AAcousticDemoGameMode::AAcousticDemoGameMode()
{
    static ConstructorHelpers::FClassFinder<APawn> FirstPersonFinder(
        TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
    static ConstructorHelpers::FClassFinder<APawn> ThirdPersonFinder(
        TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));

    FirstPersonPawnClass = FirstPersonFinder.Succeeded()
        ? FirstPersonFinder.Class
        : TSubclassOf<APawn>(AAcousticDemoCharacter::StaticClass());
    ThirdPersonPawnClass = ThirdPersonFinder.Succeeded()
        ? ThirdPersonFinder.Class
        : TSubclassOf<APawn>(AAcousticDemoCharacter::StaticClass());

    DefaultPawnClass = FirstPersonPawnClass;
    PlayerControllerClass = AAcousticDemoPlayerController::StaticClass();
    HUDClass = AAcousticDemoHUD::StaticClass();
}

APhysicsVolume* AAcousticDemoGameMode::SpawnNativeWaterPhysicsVolume(
    UWorld& World,
    const FVector& Center,
    const FVector& HalfExtent,
    float FluidFriction)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    APhysicsVolume* WaterVol = World.SpawnActor<APhysicsVolume>(Center, FRotator::ZeroRotator, Params);
    if (!WaterVol)
    {
        return nullptr;
    }

    WaterVol->bWaterVolume = true;
    WaterVol->bPhysicsOnContact = false;
    WaterVol->FluidFriction = FluidFriction;
    WaterVol->Priority = 1;
    WaterVol->TerminalVelocity = 1200.0f;

    if (UBrushComponent* BrushComp = WaterVol->GetBrushComponent())
    {
        BrushComp->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
        BrushComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        BrushComp->SetGenerateOverlapEvents(true);
        BrushComp->BrushBodySetup = NewObject<UBodySetup>(BrushComp);
        if (BrushComp->BrushBodySetup)
        {
            BrushComp->BrushBodySetup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
            FKBoxElem BoxElem(
                static_cast<float>(HalfExtent.X * 2.0),
                static_cast<float>(HalfExtent.Y * 2.0),
                static_cast<float>(HalfExtent.Z * 2.0));
            BrushComp->BrushBodySetup->AggGeom.BoxElems.Add(BoxElem);
            BrushComp->BrushBodySetup->InvalidatePhysicsData();
            BrushComp->BrushBodySetup->CreatePhysicsMeshes();
        }
        BrushComp->RecreatePhysicsState();
        BrushComp->UpdateBounds();
        BrushComp->UpdateOverlaps();
    }

    return WaterVol;
}

void AAcousticDemoGameMode::StartPlay()
{
    UWorld* World = GetWorld();
    if (World)
    {
        TArray<const APhysicsVolume*> ExistingWaterVolumes;
        for (TActorIterator<APhysicsVolume> It(World); It; ++It)
        {
            if (IsValid(*It) && It->bWaterVolume)
            {
                ExistingWaterVolumes.Add(*It);
            }
        }

        // Ensure every AWaterBody basin has an overlapping UE5 PhysicsVolume(bWaterVolume=true)
        // so UCharacterMovementComponent::PhysSwimming provides native buoyancy and fluid drag.
        for (TActorIterator<AWaterBody> It(World); It; ++It)
        {
            const AWaterBody* WaterBody = *It;
            const UWaterBodyComponent* Comp = IsValid(WaterBody) ? WaterBody->GetWaterBodyComponent() : nullptr;
            if (!Comp || !Comp->IsRegistered())
            {
                continue;
            }

            const FBox Bounds = Comp->Bounds.GetBox();
            if (!Bounds.IsValid)
            {
                continue;
            }

            const float SurfaceZ = Comp->GetConstantSurfaceZ();
            const FVector ProbeCenter(Bounds.GetCenter().X, Bounds.GetCenter().Y, SurfaceZ - 50.0);
            bool bCovered = false;
            for (const APhysicsVolume* ExistingVol : ExistingWaterVolumes)
            {
                if (ExistingVol->EncompassesPoint(ProbeCenter))
                {
                    bCovered = true;
                    break;
                }
            }
            if (bCovered)
            {
                continue;
            }

            const double MinZ = Bounds.Min.Z - 40.0;
            const double MaxZ = static_cast<double>(SurfaceZ);
            const FVector HalfExtent(
                FMath::Max(100.0, Bounds.GetExtent().X - 40.0),
                FMath::Max(100.0, Bounds.GetExtent().Y - 40.0),
                FMath::Max(50.0, (MaxZ - MinZ) * 0.5));
            const FVector VolumeCenter(Bounds.GetCenter().X, Bounds.GetCenter().Y, (MinZ + MaxZ) * 0.5);

            if (APhysicsVolume* WaterVol = SpawnNativeWaterPhysicsVolume(*World, VolumeCenter, HalfExtent, 0.85f))
            {
                ExistingWaterVolumes.Add(WaterVol);
            }
        }
    }

    Super::StartPlay();
}

TSubclassOf<APawn> AAcousticDemoGameMode::GetCharacterClassForPerspective(bool bFirstPerson) const
{
    if (bFirstPerson && FirstPersonPawnClass)
    {
        return FirstPersonPawnClass;
    }
    if (!bFirstPerson && ThirdPersonPawnClass)
    {
        return ThirdPersonPawnClass;
    }
    return DefaultPawnClass ? DefaultPawnClass : TSubclassOf<APawn>(AAcousticDemoCharacter::StaticClass());
}
