#include "HexMapPlayerController.h"

#include "EngineUtils.h"
#include "HexMapActor.h"

AHexMapPlayerController::AHexMapPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	DefaultMouseCursor = EMouseCursor::Hand;
}

void AHexMapPlayerController::BeginPlay()
{
	Super::BeginPlay();
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
}

void AHexMapPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AHexMapPlayerController::OnLeftClick);
}

AHexMapActor* AHexMapPlayerController::GetMap()
{
	if (!Map.IsValid() && GetWorld())
	{
		for (TActorIterator<AHexMapActor> It(GetWorld()); It; ++It)
		{
			Map = *It;
			break;
		}
	}
	return Map.Get();
}

bool AHexMapPlayerController::ScreenToCell(const FVector2D& ScreenPos, int32& OutCol, int32& OutRow)
{
	AHexMapActor* HexMap = GetMap();
	FVector Origin, Dir;
	if (!HexMap || !DeprojectScreenPositionToWorld(ScreenPos.X, ScreenPos.Y, Origin, Dir) || FMath::IsNearlyZero(Dir.Z))
	{
		return false;
	}
	const float T = (HexMap->GetActorLocation().Z - Origin.Z) / Dir.Z;
	return HexMap->WorldToCell(Origin + Dir * T, OutCol, OutRow);
}

void AHexMapPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	AHexMapActor* HexMap = GetMap();
	float X, Y;
	if (!HexMap || !GetMousePosition(X, Y))
	{
		return;
	}
	int32 Col, Row;
	if (ScreenToCell(FVector2D(X, Y), Col, Row))
	{
		HexMap->SetHovered(Col, Row);
	}
	else
	{
		HexMap->SetHovered(-1, -1);
	}
}

bool AHexMapPlayerController::ClickAt(const FVector2D& ScreenPos)
{
	int32 Col, Row;
	AHexMapActor* HexMap = GetMap();
	return HexMap && ScreenToCell(ScreenPos, Col, Row) && HexMap->TravelTo(Col, Row);
}

void AHexMapPlayerController::OnLeftClick()
{
	float X, Y;
	if (GetMousePosition(X, Y))
	{
		ClickAt(FVector2D(X, Y));
	}
}

void AHexMapPlayerController::VFTravel(int32 Col, int32 Row)
{
	if (AHexMapActor* HexMap = GetMap())
	{
		HexMap->TravelTo(Col, Row);
	}
}

void AHexMapPlayerController::VFRevealAll()
{
	if (AHexMapActor* HexMap = GetMap())
	{
		HexMap->RevealAll();
	}
}

void AHexMapPlayerController::VFNewMap(int32 NewSeed)
{
	if (AHexMapActor* HexMap = GetMap())
	{
		HexMap->Generate(NewSeed);
	}
}

void AHexMapPlayerController::VFTestClick()
{
	AHexMapActor* HexMap = GetMap();
	if (!HexMap)
	{
		return;
	}
	TArray<FIntPoint> Targets;
	for (int32 R = 0; R < HexMap->Rows; ++R)
	{
		for (int32 C = 0; C < HexMap->Columns; ++C)
		{
			if (HexMap->CanTravelTo(C, R))
			{
				Targets.Add(FIntPoint(C, R));
			}
		}
	}
	if (Targets.Num() == 0)
	{
		return;
	}
	const FIntPoint Target = Targets[FMath::RandRange(0, Targets.Num() - 1)];
	FVector2D Screen;
	const bool bProjected = ProjectWorldLocationToScreen(HexMap->CellToWorld(Target.X, Target.Y), Screen);
	const bool bMoved = bProjected && ClickAt(Screen);
	UE_LOG(LogTemp, Log, TEXT("VF_TESTCLICK target=(%d,%d) screen=(%.0f,%.0f) moved=%d now=(%d,%d)"), Target.X, Target.Y, Screen.X, Screen.Y, bMoved, HexMap->GetPlayerCell().X, HexMap->GetPlayerCell().Y);
}
