#include "AcousticDemoGameMode.h"

#include "AcousticDemoCharacter.h"
#include "AcousticDemoHUD.h"
#include "AcousticDemoPlayerController.h"
#include "UObject/ConstructorHelpers.h"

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
