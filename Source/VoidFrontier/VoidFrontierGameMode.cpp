#include "VoidFrontierGameMode.h"

#include "HexMapPlayerController.h"

AVoidFrontierGameMode::AVoidFrontierGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AHexMapPlayerController::StaticClass();
}
