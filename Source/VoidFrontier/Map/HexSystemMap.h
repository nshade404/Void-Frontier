#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Hex/HexCoord.h"
#include "Map/CelestialFeature.h"
#include "HexSystemMap.generated.h"

class AHexTileActor;

USTRUCT(BlueprintType)
struct VOIDFRONTIER_API FHexTileData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hex")
	FHexCoord Coord;

	/** Fixed for the whole campaign. */
	UPROPERTY(BlueprintReadOnly, Category = "Hex")
	ECelestialFeature Feature = ECelestialFeature::AsteroidBelt;

	/** Feature is visible. Once revealed, a hex stays revealed. */
	UPROPERTY(BlueprintReadOnly, Category = "Hex")
	bool bRevealed = false;

	/** Missions and threats are visible. Otherwise they show as "???". */
	UPROPERTY(BlueprintReadOnly, Category = "Hex")
	bool bScanned = false;
};

/**
 * The static hex system map. The layout is generated once from Seed, so the same seed always gives the same map.
 * Place one in a level to tweak it in the editor; otherwise the game mode spawns one with default settings.
 */
UCLASS()
class VOIDFRONTIER_API AHexSystemMap : public AActor
{
	GENERATED_BODY()

public:
	AHexSystemMap();

	/** Builds tile data from Seed and spawns tile actors. Calling it again rebuilds the map. */
	UFUNCTION(BlueprintCallable, Category = "System Map")
	void GenerateMap();

	const FHexTileData* FindTile(const FHexCoord& Coord) const { return Tiles.Find(Coord); }

	UFUNCTION(BlueprintPure, Category = "System Map")
	bool GetTile(const FHexCoord& Coord, FHexTileData& OutTile) const;

	UFUNCTION(BlueprintPure, Category = "System Map")
	bool IsValidCoord(const FHexCoord& Coord) const { return Tiles.Contains(Coord); }

	/** Reveals every hex within Radius of Center. Revealed hexes stay revealed. */
	UFUNCTION(BlueprintCallable, Category = "System Map")
	void RevealAround(const FHexCoord& Center, int32 Radius);

	UFUNCTION(BlueprintCallable, Category = "System Map")
	void ScanTile(const FHexCoord& Coord);

	/** Recolors tiles: reachable revealed hexes are bright, the rest are dimmed, unexplored hexes are dark. */
	void RefreshTileVisuals(const FHexCoord& ShipCoord, int32 JumpRange);

	UFUNCTION(BlueprintPure, Category = "System Map")
	FCelestialFeatureInfo GetFeatureInfo(ECelestialFeature Feature) const;

	UFUNCTION(BlueprintPure, Category = "System Map")
	FVector CoordToWorld(const FHexCoord& Coord) const;

	UFUNCTION(BlueprintPure, Category = "System Map")
	FHexCoord WorldToCoord(const FVector& WorldLocation) const;

	AHexTileActor* GetTileActor(const FHexCoord& Coord) const;

	FHexCoord GetStartCoord() const { return StartCoord; }
	int32 GetTileCount() const { return Tiles.Num(); }

	/** Hex math uses a 2D plane; this maps it so plane +X is screen-right and plane +Y is screen-down on the top-down camera. */
	static FVector PlaneToWorld(const FVector2D& PlanePoint) { return FVector(-PlanePoint.Y, PlanePoint.X, 0.f); }
	static FVector2D WorldToPlane(const FVector& World) { return FVector2D(World.Y, -World.X); }

protected:
	UPROPERTY(EditAnywhere, Category = "System Map|Generation", meta = (ClampMin = "1", ClampMax = "20"))
	int32 MapRadius = 8;

	/** Same seed, same map. */
	UPROPERTY(EditAnywhere, Category = "System Map|Generation")
	int32 Seed = 1337;

	UPROPERTY(EditAnywhere, Category = "System Map|Generation")
	FHexCoord StartCoord;

	/** The starting hex always gets this feature so a run starts somewhere safe. */
	UPROPERTY(EditAnywhere, Category = "System Map|Generation")
	ECelestialFeature StartFeature = ECelestialFeature::TradeStation;

	UPROPERTY(EditAnywhere, Category = "System Map|Generation")
	TMap<ECelestialFeature, FCelestialFeatureInfo> FeatureTable;

	UPROPERTY(EditAnywhere, Category = "System Map|Layout", meta = (ClampMin = "10.0"))
	float HexSize = 100.f;

	UPROPERTY(EditAnywhere, Category = "System Map|Layout", meta = (ClampMin = "1.0"))
	float TileHeight = 20.f;

	UPROPERTY(EditAnywhere, Category = "System Map|Layout", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float TileGap = 0.06f;

	UPROPERTY(EditAnywhere, Category = "System Map|Visuals")
	FLinearColor HiddenColor = FLinearColor(0.02f, 0.02f, 0.03f);

	/** Brightness multiplier for revealed hexes outside jump range. */
	UPROPERTY(EditAnywhere, Category = "System Map|Visuals", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OutOfRangeDim = 0.35f;

	UPROPERTY(EditAnywhere, Category = "System Map|Visuals")
	TSubclassOf<AHexTileActor> TileClass;

private:
	ECelestialFeature PickFeature(FRandomStream& Stream) const;
	void DestroyTileActors();

	UPROPERTY(VisibleInstanceOnly, Category = "System Map")
	TMap<FHexCoord, FHexTileData> Tiles;

	UPROPERTY(Transient)
	TMap<FHexCoord, TObjectPtr<AHexTileActor>> TileActors;
};
