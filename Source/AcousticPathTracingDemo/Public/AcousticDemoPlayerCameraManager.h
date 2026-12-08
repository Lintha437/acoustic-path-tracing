#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "AcousticDemoPlayerCameraManager.generated.h"

/**
 * Player camera manager adapting pitch constraints between first-person and third-person views.
 *
 * Clamps look pitch to [-70, 80] degrees in first-person mode to avoid near-body clipping and
 * opens pitch range to [-89, 89] degrees in third-person orbit mode.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoPlayerCameraManager : public APlayerCameraManager
{
    GENERATED_BODY()

public:
    /** Initializes default first-person pitch bounds. */
    AAcousticDemoPlayerCameraManager();

    /**
     * Applies camera pitch constraints for the requested view perspective.
     *
     * @param bFirstPerson True to apply first-person pitch limits; false for third-person limits.
     */
    UFUNCTION(BlueprintCallable, Category = "Camera")
    void SetPerspectiveMode(bool bFirstPerson);
};
