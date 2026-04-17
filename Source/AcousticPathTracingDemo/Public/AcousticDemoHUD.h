#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AcousticDemoHUD.generated.h"

/**
 * Lightweight Canvas HUD rendering real-time AcousticPathTracing environmental metrics,
 * active obstruction path attenuation, and keyboard controls.
 */
UCLASS()
class ACOUSTICPATHTRACINGDEMO_API AAcousticDemoHUD : public AHUD
{
    GENERATED_BODY()

public:
    /** Controls whether the live acoustic telemetry panel is drawn on screen. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
    bool bShowTelemetryOverlay = true;

    /** Toggles visibility of the acoustic telemetry overlay. */
    UFUNCTION(BlueprintCallable, Category = "HUD")
    void ToggleTelemetryOverlay() { bShowTelemetryOverlay = !bShowTelemetryOverlay; }

    /** Draws the acoustic environment metrics, nearest source evaluation, and controls legend. */
    virtual void DrawHUD() override;
};
