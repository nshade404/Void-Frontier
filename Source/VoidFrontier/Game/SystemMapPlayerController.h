#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Hex/HexCoord.h"
#include "SystemMapPlayerController.generated.h"

class AHexTileActor;
class ASystemMapCameraPawn;
class AVoidFrontierGameMode;

/**
 * Mouse-driven system map controls:
 * left-click selects a hex, right-click (or Space/Enter on the selection) jumps there,
 * F focuses the ship, and 1/2/3 swap engines (debug, for testing range).
 */
UCLASS()
class VOIDFRONTIER_API ASystemMapPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASystemMapPlayerController();

	/** The hovered hex if there is one, otherwise the selected hex. */
	UFUNCTION(BlueprintPure, Category = "System Map")
	bool GetInspectedCoord(FHexCoord& OutCoord) const;

	UFUNCTION(BlueprintPure, Category = "System Map")
	FText GetLastMessage() const { return LastMessage; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	UPROPERTY(EditDefaultsOnly, Category = "System Map")
	TSubclassOf<ASystemMapCameraPawn> CameraPawnClass;

private:
	void OnSelectPressed();
	void OnJumpUnderCursorPressed();
	void OnJumpToSelectedPressed();
	void OnZoomIn();
	void OnZoomOut();
	void OnFocusShip();
	void OnEngineHeavy();
	void OnEngineStandard();
	void OnEngineJump();

	void JumpTo(const FHexCoord& Target);
	void SetSelectedTile(AHexTileActor* Tile);
	AHexTileActor* GetTileUnderCursor() const;
	AVoidFrontierGameMode* GetVoidFrontierGameMode() const;
	ASystemMapCameraPawn* GetCameraPawn() const;

	TWeakObjectPtr<AHexTileActor> HoveredTile;
	TWeakObjectPtr<AHexTileActor> SelectedTile;
	FText LastMessage;
};
