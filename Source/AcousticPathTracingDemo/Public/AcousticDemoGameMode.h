#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AcousticDemoGameMode.generated.h"

/**
 * Default game mode for the standalone AcousticPathTracing demonstration level.
 *
 * Defaults to Unreal Engine's First Person character template while providing runtime perspective
 * switching to the Third Person character template alongside the demo controller and HUD.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    /** Sets the default first-person pawn, third-person fallback, controller, and telemetry HUD. */
    AAcousticDemoGameMode();

    /** Pawn class spawned when first-person mode is active. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Classes")
    TSubclassOf<APawn> FirstPersonPawnClass;

    /** Pawn class spawned when third-person mode is active. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Classes")
    TSubclassOf<APawn> ThirdPersonPawnClass;

    /**
     * Resolves the configured character class for the requested view perspective.
     *
     * @param bFirstPerson True to return the first-person pawn class; false for third-person.
     * @return Spawnable pawn class for the requested perspective, or DefaultPawnClass as fallback.
     */
    UFUNCTION(BlueprintPure, Category = "Classes")
    TSubclassOf<APawn> GetCharacterClassForPerspective(bool bFirstPerson) const;
};
