#include "Game/VoidFrontierGameMode.h"
#include "Game/VoidFrontierGameState.h"
#include "Game/SystemMapPlayerController.h"
#include "Game/SystemMapHUD.h"
#include "Map/HexSystemMap.h"
#include "Map/ShipMarker.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "VoidFrontierGameMode"

AVoidFrontierGameMode::AVoidFrontierGameMode()
{
	GameStateClass = AVoidFrontierGameState::StaticClass();
	PlayerControllerClass = ASystemMapPlayerController::StaticClass();
	HUDClass = ASystemMapHUD::StaticClass();
	// The player controller spawns and possesses its own camera pawn, so no PlayerStart is needed.
	DefaultPawnClass = nullptr;
	SystemMapClass = AHexSystemMap::StaticClass();
	ShipMarkerClass = AShipMarker::StaticClass();
}

void AVoidFrontierGameMode::StartPlay()
{
	UWorld* World = GetWorld();
	check(World);

	if (bSpawnDefaultLighting)
	{
		SpawnDefaultLighting();
	}

	for (TActorIterator<AHexSystemMap> It(World); It; ++It)
	{
		SystemMap = *It;
		break;
	}
	if (!SystemMap)
	{
		const TSubclassOf<AHexSystemMap> MapClass = SystemMapClass ? SystemMapClass : TSubclassOf<AHexSystemMap>(AHexSystemMap::StaticClass());
		SystemMap = World->SpawnActor<AHexSystemMap>(MapClass, FTransform::Identity);
	}
	SystemMap->GenerateMap();

	AVoidFrontierGameState* State = GetRunState();
	State->ShipCoord = SystemMap->GetStartCoord();
	State->Fuel = State->MaxFuel;
	SystemMap->RevealAround(State->ShipCoord, State->SensorRange);
	SystemMap->ScanTile(State->ShipCoord);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const TSubclassOf<AShipMarker> MarkerClass = ShipMarkerClass ? ShipMarkerClass : TSubclassOf<AShipMarker>(AShipMarker::StaticClass());
	const FVector StartLocation = SystemMap->CoordToWorld(State->ShipCoord);
	ShipMarker = World->SpawnActor<AShipMarker>(MarkerClass, StartLocation, FRotator::ZeroRotator, Params);
	if (ShipMarker)
	{
		ShipMarker->SnapTo(StartLocation);
	}

	RefreshMapVisuals();

	Super::StartPlay();
}

bool AVoidFrontierGameMode::CanTravelTo(const FHexCoord& Target, FText& OutReason) const
{
	const AVoidFrontierGameState* State = GetRunState();
	if (!SystemMap || !State)
	{
		OutReason = LOCTEXT("NotReady", "System map is not ready.");
		return false;
	}
	const FHexTileData* Tile = SystemMap->FindTile(Target);
	if (!Tile)
	{
		OutReason = LOCTEXT("OutsideMap", "Outside the system.");
		return false;
	}
	if (Target == State->ShipCoord)
	{
		OutReason = LOCTEXT("AlreadyHere", "You are here.");
		return false;
	}
	if (!Tile->bRevealed && !bAllowBlindJumps)
	{
		OutReason = LOCTEXT("Unexplored", "Unexplored: move closer to reveal it.");
		return false;
	}
	const FShipEngineStats Engine = State->GetEngineStats();
	const int32 Distance = FHexCoord::Distance(State->ShipCoord, Target);
	if (Distance > Engine.JumpRange)
	{
		OutReason = FText::Format(LOCTEXT("OutOfRange", "Out of jump range ({0} hexes, {1} has range {2})."), Distance, Engine.DisplayName, Engine.JumpRange);
		return false;
	}
	if (State->Fuel < Engine.FuelPerJump)
	{
		OutReason = FText::Format(LOCTEXT("NoFuel", "Not enough fuel (need {0}, have {1})."), Engine.FuelPerJump, State->Fuel);
		return false;
	}
	OutReason = FText::Format(LOCTEXT("CanJump", "Jump: {0} hex(es), costs {1} fuel."), Distance, Engine.FuelPerJump);
	return true;
}

bool AVoidFrontierGameMode::TryTravelTo(const FHexCoord& Target, FText& OutMessage)
{
	if (!CanTravelTo(Target, OutMessage))
	{
		return false;
	}

	AVoidFrontierGameState* State = GetRunState();
	const FShipEngineStats Engine = State->GetEngineStats();
	State->Fuel -= Engine.FuelPerJump;
	State->ShipCoord = Target;
	++State->Turn;

	SystemMap->RevealAround(Target, State->SensorRange);
	SystemMap->ScanTile(Target);

	const FHexTileData* Tile = SystemMap->FindTile(Target);
	const FCelestialFeatureInfo Info = SystemMap->GetFeatureInfo(Tile->Feature);
	OutMessage = FText::Format(LOCTEXT("Arrived", "Turn {0}: arrived at {1} {2}."), State->Turn, Info.DisplayName, FText::FromString(Target.ToString()));

	if (bTradeStationsRefuel && Tile->Feature == ECelestialFeature::TradeStation && State->Fuel < State->MaxFuel)
	{
		State->Fuel = State->MaxFuel;
		OutMessage = FText::Format(LOCTEXT("Refueled", "{0} Refueled to {1}."), OutMessage, State->MaxFuel);
	}

	if (ShipMarker)
	{
		ShipMarker->MoveTo(SystemMap->CoordToWorld(Target));
	}
	RefreshMapVisuals();
	OnShipTraveled.Broadcast(Target);
	return true;
}

void AVoidFrontierGameMode::SetShipEngine(EShipEngineType NewEngine)
{
	if (AVoidFrontierGameState* State = GetRunState())
	{
		State->EngineType = NewEngine;
		RefreshMapVisuals();
	}
}

void AVoidFrontierGameMode::SpawnDefaultLighting()
{
	UWorld* World = GetWorld();
	if (TActorIterator<ADirectionalLight>(World))
	{
		return;
	}
	ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 2000.f), FRotator(-60.f, 30.f, 0.f));
	if (Sun && Sun->GetLightComponent())
	{
		Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Sun->GetLightComponent()->SetIntensity(5.f);
	}
}

void AVoidFrontierGameMode::RefreshMapVisuals()
{
	const AVoidFrontierGameState* State = GetRunState();
	if (SystemMap && State)
	{
		SystemMap->RefreshTileVisuals(State->ShipCoord, State->GetEngineStats().JumpRange);
	}
}

AVoidFrontierGameState* AVoidFrontierGameMode::GetRunState() const
{
	return GetGameState<AVoidFrontierGameState>();
}

#undef LOCTEXT_NAMESPACE
