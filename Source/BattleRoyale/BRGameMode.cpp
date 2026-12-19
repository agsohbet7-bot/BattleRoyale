#include "BRGameMode.h"
#include "BRCharacter.h"
#include "BRMobileController.h"
#include "BRMatchState.h"
ABRGameMode::ABRGameMode()
{
 DefaultPawnClass = ABRCharacter::StaticClass();
 PlayerControllerClass = ABRMobileController::StaticClass();
 GameStateClass = ABRMatchState::StaticClass();
}
