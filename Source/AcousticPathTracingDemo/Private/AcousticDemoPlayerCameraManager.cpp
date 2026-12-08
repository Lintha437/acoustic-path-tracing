#include "AcousticDemoPlayerCameraManager.h"

AAcousticDemoPlayerCameraManager::AAcousticDemoPlayerCameraManager()
{
    SetPerspectiveMode(true);
}

void AAcousticDemoPlayerCameraManager::SetPerspectiveMode(bool bFirstPerson)
{
    if (bFirstPerson)
    {
        ViewPitchMin = -70.0f;
        ViewPitchMax = 80.0f;
    }
    else
    {
        ViewPitchMin = -89.0f;
        ViewPitchMax = 89.0f;
    }
}
