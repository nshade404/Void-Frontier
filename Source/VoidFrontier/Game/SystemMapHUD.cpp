#include "Game/SystemMapHUD.h"
#include "Game/SystemMapPlayerController.h"
#include "Game/VoidFrontierGameMode.h"
#include "Game/VoidFrontierGameState.h"
#include "Map/HexSystemMap.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void ASystemMapHUD::DrawHUD()
{
	Super::DrawHUD();

	const UWorld* World = GetWorld();
	const AVoidFrontierGameState* State = World ? World->GetGameState<AVoidFrontierGameState>() : nullptr;
	const AVoidFrontierGameMode* GameMode = World ? World->GetAuthGameMode<AVoidFrontierGameMode>() : nullptr;
	const AHexSystemMap* Map = GameMode ? GameMode->GetSystemMap() : nullptr;
	const ASystemMapPlayerController* PC = Cast<ASystemMapPlayerController>(GetOwningPlayerController());
	if (!State || !Map || !PC || !Canvas)
	{
		return;
	}

	const FShipEngineStats Engine = State->GetEngineStats();
	FHexTileData ShipTile;
	Map->GetTile(State->ShipCoord, ShipTile);

	// Run status, top-left.
	DrawPanel(20.f, 20.f, {
		TEXT("VOID FRONTIER  |  System Map"),
		FString::Printf(TEXT("Turn %d"), State->Turn),
		FString::Printf(TEXT("Fuel %d / %d"), State->Fuel, State->MaxFuel),
		FString::Printf(TEXT("Engine: %s  (range %d, %d fuel/jump, +%d%% dodge)"),
			*Engine.DisplayName.ToString(), Engine.JumpRange, Engine.FuelPerJump, FMath::RoundToInt(Engine.DodgeBonus * 100.f)),
		FString::Printf(TEXT("Location: %s %s"), *Map->GetFeatureInfo(ShipTile.Feature).DisplayName.ToString(), *State->ShipCoord.ToString()),
	});

	// Inspected hex, top-right.
	FHexCoord Inspected;
	FHexTileData Tile;
	if (PC->GetInspectedCoord(Inspected) && Map->GetTile(Inspected, Tile))
	{
		TArray<FString> Lines;
		Lines.Add(FString::Printf(TEXT("Hex %s  -  %d hex(es) away"), *Inspected.ToString(), FHexCoord::Distance(State->ShipCoord, Inspected)));
		if (Tile.bRevealed)
		{
			const FCelestialFeatureInfo Info = Map->GetFeatureInfo(Tile.Feature);
			Lines.Add(Info.DisplayName.ToString());
			Lines.Add(FString::Printf(TEXT("Offers: %s"), *Info.MissionSummary.ToString()));
			Lines.Add(Tile.bScanned ? TEXT("Missions: scanned (mission board arrives in step 3)") : TEXT("Missions: ???"));
		}
		else
		{
			Lines.Add(TEXT("Unexplored"));
		}
		FText Reason;
		const bool bCanJump = GameMode->CanTravelTo(Inspected, Reason);
		Lines.Add(bCanJump ? FString::Printf(TEXT("%s  Right-click to jump."), *Reason.ToString()) : Reason.ToString());
		DrawPanel(Canvas->ClipX - 20.f, 20.f, Lines, true);
	}

	// Last event and controls, bottom-left.
	DrawPanel(20.f, Canvas->ClipY - 110.f, {
		PC->GetLastMessage().ToString(),
		TEXT("LMB select  |  RMB jump  |  Space/Enter jump to selected  |  WASD pan  |  Wheel zoom  |  F focus ship"),
		TEXT("Debug: 1 Heavy Thruster  |  2 Standard Drive  |  3 Jump Drive"),
	});
}

void ASystemMapHUD::DrawPanel(float X, float Y, const TArray<FString>& Lines, bool bAnchorRight)
{
	const float Padding = 10.f;
	float MaxWidth = 0.f;
	float LineHeight = 0.f;
	for (const FString& Line : Lines)
	{
		float Width = 0.f;
		float Height = 0.f;
		GetTextSize(Line, Width, Height, nullptr, TextScale);
		MaxWidth = FMath::Max(MaxWidth, Width);
		LineHeight = FMath::Max(LineHeight, Height);
	}

	const float PanelWidth = MaxWidth + Padding * 2.f;
	const float PanelHeight = LineHeight * Lines.Num() + Padding * 2.f;
	const float Left = bAnchorRight ? X - PanelWidth : X;

	DrawRect(PanelColor, Left, Y, PanelWidth, PanelHeight);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		const FLinearColor Color = i == 0 ? FLinearColor(1.f, 0.6f, 0.2f) : FLinearColor::White;
		DrawText(Lines[i], Color, Left + Padding, Y + Padding + LineHeight * i, nullptr, TextScale);
	}
}
