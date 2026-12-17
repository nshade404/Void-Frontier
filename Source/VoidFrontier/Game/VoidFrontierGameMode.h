#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Hex/HexCoord.h"
#include "Ship/ShipEngine.h"
#include "VoidFrontierGameMode.generated.h"

class AHexSystemMap;
class AShipMarker;
class AVoidFrontierGameState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShipTraveled, FHexCoord, NewCoord);

/** Sets up the system map and owns the travel rules. */
UCLASS()
class VOIDFRONTIER_API AVoidFrontierGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AVoidFrontierGameMode();

	virtual void StartPlay() override;

	/** Checks range, fuel and fog of war. OutReason explains why not, or gives the fuel cost. */
	UFUNCTION(BlueprintPure, Category = "Travel")
	bool CanTravelTo(const FHexCoord& Target, FText& OutReason) const;

	/** Jumps the ship, spends fuel, advances the turn, then reveals and scans around the destination. */
	UFUNCTION(BlueprintCallable, Category = "Travel")
	bool TryTravelTo(const FHexCoord& Target, FText& OutMessage);

	UFUNCTION(BlueprintCallable, Category = "Travel")
	void SetShipEngine(EShipEngineType NewEngine);

	UFUNCTION(BlueprintPure, Category = "System Map")
	AHexSystemMap* GetSystemMap() const { return SystemMap; }

	UFUNCTION(BlueprintPure, Category = "System Map")
	AShipMarker* GetShipMarker() const { return ShipMarker; }

	UPROPERTY(BlueprintAssignable, Category = "Travel")
	FOnShipTraveled OnShipTraveled;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "System Map")
	TSubclassOf<AHexSystemMap> SystemMapClass;

	UPROPERTY(EditDefaultsOnly, Category = "System Map")
	TSubclassOf<AShipMarker> ShipMarkerClass;

	/** Adds a directional light if the level has none, so an empty level is playable. */
	UPROPERTY(EditDefaultsOnly, Category = "System Map")
	bool bSpawnDefaultLighting = true;

	/** Allows jumping into unexplored hexes that are within range. */
	UPROPERTY(EditDefaultsOnly, Category = "Travel")
	bool bAllowBlindJumps = false;

	/** Placeholder until the station economy exists: docking at a Trade Station refills fuel. */
	UPROPERTY(EditDefaultsOnly, Category = "Travel")
	bool bTradeStationsRefuel = true;

private:
	void SpawnDefaultLighting();
	void RefreshMapVisuals();
	AVoidFrontierGameState* GetRunState() const;

	UPROPERTY(Transient)
	TObjectPtr<AHexSystemMap> SystemMap;

	UPROPERTY(Transient)
	TObjectPtr<AShipMarker> ShipMarker;
};
