#include "AcousticDemoGameMode.h"
#include "AcousticDemoCharacter.h"
#include "AcousticDemoHUD.h"
#include "AcousticDemoPlayerController.h"

AAcousticDemoGameMode::AAcousticDemoGameMode()
{
    DefaultPawnClass = AAcousticDemoCharacter::StaticClass();
    PlayerControllerClass = AAcousticDemoPlayerController::StaticClass();
    HUDClass = AAcousticDemoHUD::StaticClass();
}
