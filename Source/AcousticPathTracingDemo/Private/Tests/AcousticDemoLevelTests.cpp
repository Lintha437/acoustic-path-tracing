#include "AcousticAudioSubsystem.h"
#include "AcousticDemoCharacter.h"
#include "AcousticDemoFixtures.h"
#include "AcousticDemoGameMode.h"
#include "AcousticDemoHUD.h"
#include "AcousticDemoPlayerController.h"
#include "AcousticObstructionController.h"
#include "AcousticSurfaceBeacon.h"
#include "OrbitAudioEmitter.h"
#include "WaterBodyLakeActor.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/BrushComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BoxElem.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FAcousticDemoStandaloneLevelTest,
    "AcousticPathTracingDemo.Level.StandaloneParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FAcousticDemoStandaloneLevelTest::RunTest(const FString& Parameters)
{
    const FName LevelPackageName(TEXT("/Game/Levels/AcousticLevel"));
    IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();

    TArray<FName> Dependencies;
    AssetRegistry.GetDependencies(LevelPackageName, Dependencies);
    for (const FName Dep : Dependencies)
    {
        const FString DepStr = Dep.ToString();
        TestFalse(
            FString::Printf(TEXT("AcousticLevel must not depend on GASP assets (%s)"), *DepStr),
            DepStr.Contains(TEXT("Sandbox")) || DepStr.Contains(TEXT("LevelPrototyping")) || DepStr.Contains(TEXT("Mover")));
    }

    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    TestNotNull(TEXT("Transient demo world created"), TestWorld);
    if (!TestWorld)
    {
        return false;
    }
    TestWorld->InitializeActorsForPlay(FURL());
    TestWorld->BeginPlay();
    if (AWorldSettings* WorldSettings = TestWorld->GetWorldSettings())
    {
        WorldSettings->NotifyBeginPlay();
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AAcousticDemoBlock* Block = TestWorld->SpawnActor<AAcousticDemoBlock>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    TestNotNull(TEXT("Spawned AAcousticDemoBlock"), Block);
    if (Block)
    {
        Block->ApplyThemeColor(FLinearColor(0.2f, 0.4f, 0.8f, 1.0f));
    }

    AAcousticDemoButton* Button = TestWorld->SpawnActor<AAcousticDemoButton>(FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator, SpawnParams);
    AAcousticObstructionController* Controller = TestWorld->SpawnActor<AAcousticObstructionController>(FVector(400.0, 0.0, 0.0), FRotator::ZeroRotator, SpawnParams);
    TestNotNull(TEXT("Spawned AAcousticDemoButton"), Button);
    TestNotNull(TEXT("Spawned AAcousticObstructionController"), Controller);

    if (Button && Controller)
    {
        Controller->TriggerButtonActor = Button;
        TestEqual(TEXT("Initial obstruction mode is Unobstructed"), Controller->GetObstructionMode(), EAcousticObstructionMode::Unobstructed);
        Controller->CycleObstructionMode();
        TestEqual(TEXT("First cycle switches to PartialObstacle"), Controller->GetObstructionMode(), EAcousticObstructionMode::PartialObstacle);
        Controller->CycleObstructionMode();
        TestEqual(TEXT("Second cycle switches to FullObstacle"), Controller->GetObstructionMode(), EAcousticObstructionMode::FullObstacle);
        Controller->CycleObstructionMode();
        TestEqual(TEXT("Third cycle wraps to Unobstructed"), Controller->GetObstructionMode(), EAcousticObstructionMode::Unobstructed);
    }

    AAcousticDemoTeleporterDest* Dest = TestWorld->SpawnActor<AAcousticDemoTeleporterDest>(FVector(1200.0, 0.0, 0.0), FRotator::ZeroRotator, SpawnParams);
    AAcousticDemoTeleporterSender* Sender = TestWorld->SpawnActor<AAcousticDemoTeleporterSender>(FVector(600.0, 0.0, 0.0), FRotator::ZeroRotator, SpawnParams);
    TestNotNull(TEXT("Spawned AAcousticDemoTeleporterDest"), Dest);
    TestNotNull(TEXT("Spawned AAcousticDemoTeleporterSender"), Sender);
    if (Sender && Dest)
    {
        Sender->Destination = Dest;
        TestTrue(TEXT("Arrival transform adds standing capsule Z offset"), Dest->GetArrivalTransform().GetLocation().Z > 50.0);
    }

    const AAcousticDemoGameMode* DefaultGM = GetDefault<AAcousticDemoGameMode>();
    TestNotNull(TEXT("DefaultGameMode FirstPersonPawnClass resolved"), DefaultGM->FirstPersonPawnClass.Get());
    TestNotNull(TEXT("DefaultGameMode ThirdPersonPawnClass resolved"), DefaultGM->ThirdPersonPawnClass.Get());
    TestTrue(TEXT("DefaultGameMode defaults to FirstPersonPawnClass"), DefaultGM->DefaultPawnClass == DefaultGM->FirstPersonPawnClass);
    TestTrue(TEXT("DefaultGameMode uses AAcousticDemoPlayerController"), DefaultGM->PlayerControllerClass == AAcousticDemoPlayerController::StaticClass());
    TestTrue(TEXT("DefaultGameMode uses AAcousticDemoHUD"), DefaultGM->HUDClass == AAcousticDemoHUD::StaticClass());

    if (TSubclassOf<APawn> FPClass = DefaultGM->GetCharacterClassForPerspective(true))
    {
        AAcousticDemoPlayerController* PC = TestWorld->SpawnActor<AAcousticDemoPlayerController>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
        APawn* InitialPawn = TestWorld->SpawnActor<APawn>(FPClass, FVector(0.0, 0.0, 120.0), FRotator::ZeroRotator, SpawnParams);
        TestNotNull(TEXT("Spawned AAcousticDemoPlayerController for perspective switch test"), PC);
        TestNotNull(TEXT("Spawned initial First Person pawn"), InitialPawn);

        if (PC && InitialPawn)
        {
            PC->Possess(InitialPawn);
            PC->SetControlRotation(FRotator(-10.0, 45.0, 0.0));
            TestTrue(TEXT("Controller starts in First Person mode"), PC->IsFirstPersonMode());

            PC->ToggleCharacterPerspective();
            TestFalse(TEXT("First toggle switches to Third Person mode"), PC->IsFirstPersonMode());
            const APawn* ThirdPersonPawn = PC->GetPawn();
            TestNotNull(TEXT("Controller possesses Third Person pawn"), ThirdPersonPawn);
            if (ThirdPersonPawn && DefaultGM->ThirdPersonPawnClass)
            {
                TestTrue(TEXT("Possessed pawn matches ThirdPersonPawnClass"), ThirdPersonPawn->IsA(DefaultGM->ThirdPersonPawnClass));
                TestTrue(TEXT("Control rotation pitch preserved on 1P->3P switch"), FMath::IsNearlyEqual(PC->GetControlRotation().Pitch, -10.0, 0.5));
            }

            PC->ToggleCharacterPerspective();
            TestTrue(TEXT("Second toggle restores First Person mode"), PC->IsFirstPersonMode());
            if (PC->GetPawn() && DefaultGM->FirstPersonPawnClass)
            {
                TestTrue(TEXT("Possessed pawn matches FirstPersonPawnClass"), PC->GetPawn()->IsA(DefaultGM->FirstPersonPawnClass));
            }

            // Verify native UE5 Water PhysicsVolume + PhysSwimming buoyancy integration.
            if (APhysicsVolume* WaterVol = AAcousticDemoGameMode::SpawnNativeWaterPhysicsVolume(
                    *TestWorld, FVector(1750.0, 16000.0, 145.0), FVector(500.0, 390.0, 145.0), 0.45f))
            {
                if (ACharacter* ActiveChar = Cast<ACharacter>(PC->GetPawn()))
                {
                    ActiveChar->SetActorLocation(FVector(1750.0, 16000.0, 150.0));
                    if (UCharacterMovementComponent* MoveComp = ActiveChar->GetCharacterMovement())
                    {
                        MoveComp->UpdatedComponent->UpdateOverlaps();
                        MoveComp->UpdatedComponent->UpdatePhysicsVolume(true);

                        TestTrue(TEXT("Character detects native UE5 WaterVolume"),
                            MoveComp->GetPhysicsVolume() && MoveComp->GetPhysicsVolume()->bWaterVolume);
                        TestTrue(TEXT("WaterVolume transitions character into MOVE_Swimming"), MoveComp->IsSwimming());
                        TestTrue(TEXT("Character buoyancy exceeds 1.0 for realistic waterline float"), MoveComp->Buoyancy > 1.0f);
                        TestTrue(TEXT("ImmersionDepth reports full submersion deep in water volume"),
                            MoveComp->ImmersionDepth() > 0.9f);
                    }
                }
            }
        }
    }

    TestWorld->DestroyWorld(false);
    return true;
}

#endif
