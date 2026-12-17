#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Hex/HexCoord.h"
#include "Ship/ShipEngine.h"
#include "VoidFrontierGameState.generated.h"

/** State of the current run on the system map. */
UCLASS()
class VOIDFRONTIER_API AVoidFrontierGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Run")
	FShipEngineStats GetEngineStats() const { return UShipEngineLibrary::GetEngineStats(EngineType); }

	UPROPERTY(BlueprintReadOnly, Category = "Run")
	int32 Turn = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run")
	int32 MaxFuel = 30;

	UPROPERTY(BlueprintReadOnly, Category = "Run")
	int32 Fuel = 30;

	UPROPERTY(BlueprintReadOnly, Category = "Run")
	FHexCoord ShipCoord;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run")
	EShipEngineType EngineType = EShipEngineType::StandardDrive;

	/** Hexes within this distance of the ship are revealed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run")
	int32 SensorRange = 3;
};
