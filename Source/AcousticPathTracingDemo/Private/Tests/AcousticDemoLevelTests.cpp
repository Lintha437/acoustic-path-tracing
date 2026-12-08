#include "AcousticAudioSubsystem.h"
#include "AcousticDemoCharacter.h"
#include "AcousticDemoFixtures.h"
#include "AcousticDemoFloatingTextSubsystem.h"
#include "AcousticDemoGameMode.h"
#include "AcousticDemoHUD.h"
#include "AcousticDemoPlayerController.h"
#include "AcousticObstructionController.h"
#include "AcousticSurfaceBeacon.h"
#include "OrbitAudioEmitter.h"
#include "WaterBodyLakeActor.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/BrushComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/OverlapResult.h"
#include "Engine/TextRenderActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameFramework/WorldSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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
        UMaterialInterface* GridMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_AcousticGrid.M_AcousticGrid"));
        Block->OverrideMaterial = GridMat;
        Block->bUseThemeColor = true;
        Block->ColorGroup = EAcousticDemoColorGroup::Blocks;
        Block->ApplyThemeColor(FLinearColor(0.2f, 0.4f, 0.8f, 1.0f));
        UStaticMeshComponent* BlockMeshComp = Block->FindComponentByClass<UStaticMeshComponent>();
        UMaterialInstanceDynamic* BlockMID = BlockMeshComp ? Cast<UMaterialInstanceDynamic>(BlockMeshComp->GetMaterial(0)) : nullptr;
        TestNotNull(TEXT("Themed block with OverrideMaterial creates dynamic material on theme switch"), BlockMID);
        if (BlockMID)
        {
            FLinearColor AppliedColor = FLinearColor::Black;
            TestTrue(TEXT("Dynamic material exposes BaseColor"), BlockMID->GetVectorParameterValue(TEXT("BaseColor"), AppliedColor));
            TestTrue(TEXT("Applied theme color updates BaseColor"), AppliedColor.Equals(FLinearColor(0.2f, 0.4f, 0.8f, 1.0f), 0.01f));
        }

        AAcousticDemoButton* ThemeBtn0 = TestWorld->SpawnActor<AAcousticDemoButton>(FVector(-400.0, 0.0, 0.0), FRotator::ZeroRotator, SpawnParams);
        AAcousticDemoButton* ThemeBtn1 = TestWorld->SpawnActor<AAcousticDemoButton>(FVector(-400.0, 200.0, 0.0), FRotator::ZeroRotator, SpawnParams);
        const FTransform ThemeMgrTransform(FRotator::ZeroRotator, FVector(-400.0, 400.0, 0.0));
        AAcousticDemoThemeManager* ThemeMgr = TestWorld->SpawnActorDeferred<AAcousticDemoThemeManager>(
            AAcousticDemoThemeManager::StaticClass(), ThemeMgrTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (ThemeBtn0 && ThemeBtn1 && ThemeMgr)
        {
            TestEqual(TEXT("Theme manager defaults to Light (white) theme"), ThemeMgr->StyleIndex, 1);
            ThemeMgr->ThemeButtons = { ThemeBtn0, ThemeBtn1 };
            ThemeMgr->FinishSpawning(ThemeMgrTransform);
            ThemeBtn0->PressButton();
            TestEqual(TEXT("Pressing Dark theme button updates StyleIndex to 0"), ThemeMgr->StyleIndex, 0);
            if (BlockMID)
            {
                FLinearColor DarkColor = FLinearColor::White;
                BlockMID->GetVectorParameterValue(TEXT("BaseColor"), DarkColor);
                TestTrue(TEXT("Dark theme button darkens themed block BaseColor"), DarkColor.R < 0.25f);
            }
            ThemeBtn1->PressButton();
            TestEqual(TEXT("Pressing Light theme button updates StyleIndex to 1"), ThemeMgr->StyleIndex, 1);
            if (BlockMID)
            {
                FLinearColor LightColor = FLinearColor::Black;
                BlockMID->GetVectorParameterValue(TEXT("BaseColor"), LightColor);
                TestTrue(TEXT("Light theme button brightens themed block BaseColor"), LightColor.R > 0.70f);
            }
        }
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

            // Verify native UE5 Water PhysicsVolume + PhysSwimming idle sinking physics (no zero-G lock).
            if (APhysicsVolume* WaterVol = AAcousticDemoGameMode::SpawnNativeWaterPhysicsVolume(
                    *TestWorld, FVector(1750.0, 16000.0, 145.0), FVector(500.0, 390.0, 145.0), 0.85f))
            {
                if (ACharacter* ActiveChar = Cast<ACharacter>(PC->GetPawn()))
                {
                    ActiveChar->SetActorLocation(FVector(1750.0, 16000.0, 240.0));
                    if (UCharacterMovementComponent* MoveComp = ActiveChar->GetCharacterMovement())
                    {
                        MoveComp->UpdatedComponent->UpdateOverlaps();
                        MoveComp->UpdatedComponent->UpdatePhysicsVolume(true);

                        TestTrue(TEXT("Character detects native UE5 WaterVolume"),
                            MoveComp->GetPhysicsVolume() && MoveComp->GetPhysicsVolume()->bWaterVolume);
                        TestTrue(TEXT("WaterVolume transitions character into MOVE_Swimming"), MoveComp->IsSwimming());
                        TestTrue(TEXT("Character idle buoyancy supports slow natural sink without zero-G suspension"),
                            MoveComp->Buoyancy >= 0.85f && MoveComp->Buoyancy < 1.0f);
                        TestTrue(TEXT("Swimming braking deceleration disabled so FluidFriction preserves gentle sink"),
                            FMath::IsNearlyZero(MoveComp->BrakingDecelerationSwimming));

                        PC->UnPossess();
                        MoveComp->bRunPhysicsWithNoController = true;
                        const double StartWaterZ = ActiveChar->GetActorLocation().Z;
                        for (int32 TickIdx = 0; TickIdx < 24; ++TickIdx)
                        {
                            MoveComp->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
                        }
                        const double EndWaterZ = ActiveChar->GetActorLocation().Z;
                        TestTrue(TEXT("Idle swimmer slowly descends from near waterline without walking input"),
                            EndWaterZ < StartWaterZ - 2.0);
                    }
                }
            }

            // Verify near-field footsteps excite enclosed hall reverb while remaining dry outdoors.
            FAcousticEnvironmentState OutdoorEnv = UAcousticAudioSubsystem::EvaluateEnvironmentFromRayMetrics(0.18f, 0.0f, 3800.0f);
            FAcousticEnvironmentState EnclosedHallEnv = UAcousticAudioSubsystem::EvaluateEnvironmentFromRayMetrics(0.92f, 1.0f, 1850.0f);
            TArray<const AActor*> NoIgnored;
            const FAcousticSourcePathResult OutdoorStep = UAcousticAudioSubsystem::EvaluateSourceAcousticPath(
                *TestWorld, FVector(-5000.0, 0.0, 10.0), FVector(-5000.0, 0.0, 160.0), OutdoorEnv, NoIgnored, 0.5f, false);
            const FAcousticSourcePathResult IndoorStep = UAcousticAudioSubsystem::EvaluateSourceAcousticPath(
                *TestWorld, FVector(-5000.0, 0.0, 10.0), FVector(-5000.0, 0.0, 160.0), EnclosedHallEnv, NoIgnored, 0.5f, false);
            TestTrue(TEXT("Near-field footstep keeps low reverb send outdoors"), OutdoorStep.ReverbSendLevel <= 0.30f);
            TestTrue(TEXT("Near-field footstep strongly excites diffuse reverb in enclosed halls"),
                IndoorStep.ReverbSendLevel >= 0.70f);
            TestNotNull(TEXT("GASP walk footstep cue loads"),
                LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Foley/SC_GaspFootstep_Walk.SC_GaspFootstep_Walk")));
            TestNotNull(TEXT("GASP run footstep cue loads"),
                LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Foley/SC_GaspFootstep_Run.SC_GaspFootstep_Run")));

            // Verify all floating UTextRenderComponent labels orient along both yaw and pitch toward the camera.
            UAcousticDemoFloatingTextSubsystem* FloatingTextSub = TestWorld->GetSubsystem<UAcousticDemoFloatingTextSubsystem>();
            TestNotNull(TEXT("UAcousticDemoFloatingTextSubsystem active in game world"), FloatingTextSub);
            if (FloatingTextSub)
            {
                ATextRenderActor* SignActor = TestWorld->SpawnActor<ATextRenderActor>(
                    FVector(1000.0, 0.0, 300.0), FRotator::ZeroRotator, SpawnParams);
                TestNotNull(TEXT("Spawned ATextRenderActor for billboard test"), SignActor);
                UTextRenderComponent* SignText = SignActor ? SignActor->GetTextRender() : nullptr;
                TestNotNull(TEXT("ATextRenderActor owns UTextRenderComponent"), SignText);
                if (SignText)
                {
                    TestEqual(TEXT("Floating text subsystem promotes static sign to Movable"),
                        SignText->Mobility.GetValue(), EComponentMobility::Movable);

                    UFont* DefaultFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
                    if (DefaultFont && SignText->Font)
                    {
                        TestTrue(TEXT("Floating text subsystem assigns padded runtime UFont copy"),
                            SignText->Font != DefaultFont);
                        const TCHAR SampleChar = TEXT('o');
                        if (DefaultFont->Characters.IsValidIndex(SampleChar) && SignText->Font->Characters.IsValidIndex(SampleChar))
                        {
                            const FFontCharacter& OrigChar = DefaultFont->Characters[SampleChar];
                            const FFontCharacter& PaddedChar = SignText->Font->Characters[SampleChar];
                            TestTrue(TEXT("Padded glyph widens quad/UV horizontally without stretching"),
                                PaddedChar.USize > OrigChar.USize && PaddedChar.StartU < OrigChar.StartU);
                            TestTrue(TEXT("Padded glyph expands quad/UV vertically without stretching"),
                                PaddedChar.VSize > OrigChar.VSize && PaddedChar.StartV < OrigChar.StartV);
                            TestTrue(TEXT("Padded font compensates kerning for tighter visual letter spacing"),
                                SignText->Font->Kerning < DefaultFont->Kerning);
                        }
                    }

                    UMaterialInterface* OutlinedMat = FloatingTextSub->GetOutlinedTextMaterial();
                    TestNotNull(TEXT("Outlined floating text material loads"), OutlinedMat);
                    if (OutlinedMat)
                    {
                        TestTrue(TEXT("Floating text subsystem applies outlined material to signs"),
                            SignText->TextMaterial == OutlinedMat);
                        TestEqual(TEXT("Outlined text material uses Translucent blend mode for anti-aliased thin border"),
                            OutlinedMat->GetBlendMode(), BLEND_Translucent);
                        TestTrue(TEXT("Outlined text material is Unlit"),
                            OutlinedMat->GetShadingModels().HasShadingModel(MSM_Unlit));

                        TArray<FMaterialParameterInfo> FontParams;
                        TArray<FGuid> FontParamIds;
                        OutlinedMat->GetAllFontParameterInfo(FontParams, FontParamIds);
                        TestTrue(TEXT("Outlined text material exposes Font parameter for UTextRenderComponent"),
                            FontParams.Num() > 0);

                        float DefaultBrightness = 0.0f;
                        TestTrue(TEXT("Outlined text material exposes TextBrightness scalar parameter"),
                            OutlinedMat->GetScalarParameterDefaultValue(FHashedMaterialParameterInfo(TEXT("TextBrightness")), DefaultBrightness));
                        TestTrue(TEXT("TextBrightness is positive"), DefaultBrightness > 0.0f);
                    }

                    const FVector LowerCamera(1200.0, 200.0, 100.0);
                    FloatingTextSub->UpdateTrackedTextComponents(LowerCamera);
                    const FRotator LowerRot = SignText->GetComponentRotation();
                    const FVector LowerAim = (LowerCamera - SignText->GetComponentLocation()).GetSafeNormal();
                    TestTrue(TEXT("Floating text aims directly at lower-right camera across yaw and pitch"),
                        FVector::DotProduct(SignText->GetForwardVector(), LowerAim) > 0.999);
                    TestTrue(TEXT("Floating text pitches downward when camera is below"), LowerRot.Pitch < -20.0);
                    TestTrue(TEXT("Floating text keeps zero roll when tilted downward"), FMath::IsNearlyZero(LowerRot.Roll, 0.01));

                    const FVector UpperCamera(800.0, -200.0, 500.0);
                    FloatingTextSub->UpdateTrackedTextComponents(UpperCamera);
                    const FRotator UpperRot = SignText->GetComponentRotation();
                    const FVector UpperAim = (UpperCamera - SignText->GetComponentLocation()).GetSafeNormal();
                    TestTrue(TEXT("Floating text aims directly at upper-left camera across yaw and pitch"),
                        FVector::DotProduct(SignText->GetForwardVector(), UpperAim) > 0.999);
                    TestTrue(TEXT("Floating text pitches upward when camera is above"), UpperRot.Pitch > 20.0);
                    TestTrue(TEXT("Floating text keeps zero roll when tilted upward"), FMath::IsNearlyZero(UpperRot.Roll, 0.01));
                }
            }
        }
    }

    TestWorld->DestroyWorld(false);
    return true;
}

#endif
