#include "Map/HexSystemMap.h"
#include "Map/HexTileActor.h"
#include "Engine/World.h"
#include "Math/RandomStream.h"
#include "VoidFrontier.h"

AHexSystemMap::AHexSystemMap()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	FeatureTable = UCelestialFeatureLibrary::MakeDefaultFeatureTable();
	TileClass = AHexTileActor::StaticClass();
}

void AHexSystemMap::GenerateMap()
{
	DestroyTileActors();
	Tiles.Reset();

	FRandomStream Stream(Seed);
	for (const FHexCoord& Coord : FHexCoord::Range(FHexCoord(), MapRadius))
	{
		FHexTileData Tile;
		Tile.Coord = Coord;
		Tile.Feature = PickFeature(Stream);
		Tiles.Add(Coord, Tile);
	}

	if (!Tiles.Contains(StartCoord))
	{
		UE_LOG(LogVoidFrontier, Warning, TEXT("StartCoord %s is outside the map, using (0, 0)."), *StartCoord.ToString());
		StartCoord = FHexCoord();
	}
	Tiles[StartCoord].Feature = StartFeature;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const TSubclassOf<AHexTileActor> ClassToSpawn = TileClass ? TileClass : TSubclassOf<AHexTileActor>(AHexTileActor::StaticClass());
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const TPair<FHexCoord, FHexTileData>& Pair : Tiles)
	{
		AHexTileActor* TileActor = World->SpawnActor<AHexTileActor>(ClassToSpawn, CoordToWorld(Pair.Key), FRotator::ZeroRotator, Params);
		if (TileActor)
		{
			TileActor->InitTile(Pair.Key, HexSize, TileHeight, TileGap);
			TileActor->SetBaseColor(HiddenColor);
			TileActors.Add(Pair.Key, TileActor);
		}
	}

	UE_LOG(LogVoidFrontier, Log, TEXT("Generated system map: %d hexes (radius %d, seed %d)."), Tiles.Num(), MapRadius, Seed);
}

ECelestialFeature AHexSystemMap::PickFeature(FRandomStream& Stream) const
{
	float TotalWeight = 0.f;
	for (ECelestialFeature Feature : TEnumRange<ECelestialFeature>())
	{
		TotalWeight += FMath::Max(0.f, GetFeatureInfo(Feature).GenerationWeight);
	}
	if (TotalWeight <= 0.f)
	{
		return ECelestialFeature::AsteroidBelt;
	}

	float Roll = Stream.FRandRange(0.f, TotalWeight);
	ECelestialFeature Last = ECelestialFeature::AsteroidBelt;
	for (ECelestialFeature Feature : TEnumRange<ECelestialFeature>())
	{
		const float Weight = FMath::Max(0.f, GetFeatureInfo(Feature).GenerationWeight);
		if (Weight <= 0.f)
		{
			continue;
		}
		Last = Feature;
		if (Roll < Weight)
		{
			return Feature;
		}
		Roll -= Weight;
	}
	return Last;
}

bool AHexSystemMap::GetTile(const FHexCoord& Coord, FHexTileData& OutTile) const
{
	if (const FHexTileData* Tile = Tiles.Find(Coord))
	{
		OutTile = *Tile;
		return true;
	}
	return false;
}

void AHexSystemMap::RevealAround(const FHexCoord& Center, int32 Radius)
{
	for (const FHexCoord& Coord : FHexCoord::Range(Center, Radius))
	{
		if (FHexTileData* Tile = Tiles.Find(Coord))
		{
			Tile->bRevealed = true;
		}
	}
}

void AHexSystemMap::ScanTile(const FHexCoord& Coord)
{
	if (FHexTileData* Tile = Tiles.Find(Coord))
	{
		Tile->bRevealed = true;
		Tile->bScanned = true;
	}
}

void AHexSystemMap::RefreshTileVisuals(const FHexCoord& ShipCoord, int32 JumpRange)
{
	for (const TPair<FHexCoord, FHexTileData>& Pair : Tiles)
	{
		AHexTileActor* TileActor = GetTileActor(Pair.Key);
		if (!TileActor)
		{
			continue;
		}
		const FHexTileData& Tile = Pair.Value;
		if (!Tile.bRevealed)
		{
			TileActor->SetBaseColor(HiddenColor);
			continue;
		}
		const FLinearColor FeatureColor = GetFeatureInfo(Tile.Feature).Color;
		const bool bInRange = FHexCoord::Distance(ShipCoord, Tile.Coord) <= JumpRange;
		TileActor->SetBaseColor(bInRange ? FeatureColor : FeatureColor * OutOfRangeDim);
	}
}

FCelestialFeatureInfo AHexSystemMap::GetFeatureInfo(ECelestialFeature Feature) const
{
	if (const FCelestialFeatureInfo* Info = FeatureTable.Find(Feature))
	{
		return *Info;
	}
	return UCelestialFeatureLibrary::GetDefaultFeatureInfo(Feature);
}

FVector AHexSystemMap::CoordToWorld(const FHexCoord& Coord) const
{
	return GetActorLocation() + PlaneToWorld(Coord.ToPlane(HexSize));
}

FHexCoord AHexSystemMap::WorldToCoord(const FVector& WorldLocation) const
{
	return FHexCoord::FromPlane(WorldToPlane(WorldLocation - GetActorLocation()), HexSize);
}

AHexTileActor* AHexSystemMap::GetTileActor(const FHexCoord& Coord) const
{
	const TObjectPtr<AHexTileActor>* Found = TileActors.Find(Coord);
	return Found ? Found->Get() : nullptr;
}

void AHexSystemMap::DestroyTileActors()
{
	for (const TPair<FHexCoord, TObjectPtr<AHexTileActor>>& Pair : TileActors)
	{
		if (Pair.Value)
		{
			Pair.Value->Destroy();
		}
	}
	TileActors.Reset();
}
