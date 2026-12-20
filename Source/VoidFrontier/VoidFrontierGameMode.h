#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VoidFrontierGameMode.generated.h"

/** System map game mode: no pawn, point-and-click player controller. */
UCLASS()
class VOIDFRONTIER_API AVoidFrontierGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AVoidFrontierGameMode();
};
