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
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"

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
    TestTrue(TEXT("DefaultGameMode uses AAcousticDemoCharacter"), DefaultGM->DefaultPawnClass == AAcousticDemoCharacter::StaticClass());
    TestTrue(TEXT("DefaultGameMode uses AAcousticDemoPlayerController"), DefaultGM->PlayerControllerClass == AAcousticDemoPlayerController::StaticClass());
    TestTrue(TEXT("DefaultGameMode uses AAcousticDemoHUD"), DefaultGM->HUDClass == AAcousticDemoHUD::StaticClass());

    TestWorld->DestroyWorld(false);
    return true;
}

#endif
