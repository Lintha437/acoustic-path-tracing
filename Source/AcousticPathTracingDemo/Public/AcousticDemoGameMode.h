#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AcousticDemoGameMode.generated.h"

/**
 * Default game mode for the standalone AcousticPathTracing demonstration level.
 *
 * Configures the native C++ demo character, player controller, and real-time acoustic HUD
 * with zero dependency on external character or locomotion sample assets.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    /** Sets the default pawn, player controller, and acoustic telemetry HUD classes. */
    AAcousticDemoGameMode();
};
