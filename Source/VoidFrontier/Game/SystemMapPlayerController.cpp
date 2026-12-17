#include "Game/SystemMapPlayerController.h"
#include "Game/SystemMapCameraPawn.h"
#include "Game/VoidFrontierGameMode.h"
#include "Map/HexSystemMap.h"
#include "Map/HexTileActor.h"
#include "Map/ShipMarker.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

#define LOCTEXT_NAMESPACE "SystemMapPlayerController"

ASystemMapPlayerController::ASystemMapPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	CameraPawnClass = ASystemMapCameraPawn::StaticClass();
}

void ASystemMapPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	if (IsLocalController() && !GetPawn())
	{
		FVector SpawnLocation = FVector::ZeroVector;
		if (const AVoidFrontierGameMode* GameMode = GetVoidFrontierGameMode())
		{
			if (const AShipMarker* Ship = GameMode->GetShipMarker())
			{
				SpawnLocation = Ship->GetActorLocation();
				SpawnLocation.Z = 0.f;
			}
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const TSubclassOf<ASystemMapCameraPawn> PawnClass = CameraPawnClass ? CameraPawnClass : TSubclassOf<ASystemMapCameraPawn>(ASystemMapCameraPawn::StaticClass());
		if (ASystemMapCameraPawn* CameraPawn = GetWorld()->SpawnActor<ASystemMapCameraPawn>(PawnClass, SpawnLocation, FRotator::ZeroRotator, Params))
		{
			Possess(CameraPawn);
		}
	}

	LastMessage = LOCTEXT("Welcome", "Left-click a hex to inspect it. Right-click a highlighted hex to jump.");
}

void ASystemMapPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	check(InputComponent);

	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ASystemMapPlayerController::OnSelectPressed);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ASystemMapPlayerController::OnJumpUnderCursorPressed);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ASystemMapPlayerController::OnJumpToSelectedPressed);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ASystemMapPlayerController::OnJumpToSelectedPressed);
	InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ASystemMapPlayerController::OnZoomIn);
	InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ASystemMapPlayerController::OnZoomOut);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASystemMapPlayerController::OnFocusShip);
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ASystemMapPlayerController::OnEngineHeavy);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ASystemMapPlayerController::OnEngineStandard);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ASystemMapPlayerController::OnEngineJump);
}

void ASystemMapPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	AHexTileActor* NewHovered = GetTileUnderCursor();
	if (NewHovered != HoveredTile.Get())
	{
		if (AHexTileActor* OldHovered = HoveredTile.Get())
		{
			OldHovered->SetHovered(false);
		}
		if (NewHovered)
		{
			NewHovered->SetHovered(true);
		}
		HoveredTile = NewHovered;
	}
}

bool ASystemMapPlayerController::GetInspectedCoord(FHexCoord& OutCoord) const
{
	if (const AHexTileActor* Tile = HoveredTile.Get())
	{
		OutCoord = Tile->GetCoord();
		return true;
	}
	if (const AHexTileActor* Tile = SelectedTile.Get())
	{
		OutCoord = Tile->GetCoord();
		return true;
	}
	return false;
}

void ASystemMapPlayerController::OnSelectPressed()
{
	SetSelectedTile(GetTileUnderCursor());
}

void ASystemMapPlayerController::OnJumpUnderCursorPressed()
{
	if (AHexTileActor* Tile = GetTileUnderCursor())
	{
		SetSelectedTile(Tile);
		JumpTo(Tile->GetCoord());
	}
}

void ASystemMapPlayerController::OnJumpToSelectedPressed()
{
	if (const AHexTileActor* Tile = SelectedTile.Get())
	{
		JumpTo(Tile->GetCoord());
	}
	else
	{
		LastMessage = LOCTEXT("NothingSelected", "Select a hex first.");
	}
}

void ASystemMapPlayerController::JumpTo(const FHexCoord& Target)
{
	if (AVoidFrontierGameMode* GameMode = GetVoidFrontierGameMode())
	{
		GameMode->TryTravelTo(Target, LastMessage);
	}
}

void ASystemMapPlayerController::OnZoomIn()
{
	if (ASystemMapCameraPawn* CameraPawn = GetCameraPawn())
	{
		CameraPawn->Zoom(1.f);
	}
}

void ASystemMapPlayerController::OnZoomOut()
{
	if (ASystemMapCameraPawn* CameraPawn = GetCameraPawn())
	{
		CameraPawn->Zoom(-1.f);
	}
}

void ASystemMapPlayerController::OnFocusShip()
{
	const AVoidFrontierGameMode* GameMode = GetVoidFrontierGameMode();
	ASystemMapCameraPawn* CameraPawn = GetCameraPawn();
	if (GameMode && CameraPawn && GameMode->GetShipMarker())
	{
		CameraPawn->FocusOn(GameMode->GetShipMarker()->GetActorLocation());
	}
}

void ASystemMapPlayerController::OnEngineHeavy()
{
	if (AVoidFrontierGameMode* GameMode = GetVoidFrontierGameMode())
	{
		GameMode->SetShipEngine(EShipEngineType::HeavyThruster);
	}
}

void ASystemMapPlayerController::OnEngineStandard()
{
	if (AVoidFrontierGameMode* GameMode = GetVoidFrontierGameMode())
	{
		GameMode->SetShipEngine(EShipEngineType::StandardDrive);
	}
}

void ASystemMapPlayerController::OnEngineJump()
{
	if (AVoidFrontierGameMode* GameMode = GetVoidFrontierGameMode())
	{
		GameMode->SetShipEngine(EShipEngineType::JumpDrive);
	}
}

void ASystemMapPlayerController::SetSelectedTile(AHexTileActor* Tile)
{
	if (AHexTileActor* OldSelected = SelectedTile.Get())
	{
		OldSelected->SetSelected(false);
	}
	SelectedTile = Tile;
	if (Tile)
	{
		Tile->SetSelected(true);
	}
}

AHexTileActor* ASystemMapPlayerController::GetTileUnderCursor() const
{
	FHitResult Hit;
	if (GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		return Cast<AHexTileActor>(Hit.GetActor());
	}
	return nullptr;
}

AVoidFrontierGameMode* ASystemMapPlayerController::GetVoidFrontierGameMode() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetAuthGameMode<AVoidFrontierGameMode>() : nullptr;
}

ASystemMapCameraPawn* ASystemMapPlayerController::GetCameraPawn() const
{
	return Cast<ASystemMapCameraPawn>(GetPawn());
}

#undef LOCTEXT_NAMESPACE
