#include "Game/SystemMapCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

ASystemMapCameraPawn::ASystemMapCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	SpringArm->TargetArmLength = 2500.f;
	SpringArm->bDoCollisionTest = false;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 8.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
}

void ASystemMapCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	FVector Direction = FVector::ZeroVector;
	if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) { Direction.X += 1.f; }
	if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) { Direction.X -= 1.f; }
	if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) { Direction.Y += 1.f; }
	if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) { Direction.Y -= 1.f; }

	if (!Direction.IsNearlyZero())
	{
		// Pan faster when zoomed out.
		const float ZoomFactor = SpringArm->TargetArmLength / 2500.f;
		AddActorWorldOffset(Direction.GetSafeNormal() * PanSpeed * ZoomFactor * DeltaSeconds);
	}
}

void ASystemMapCameraPawn::Zoom(float Direction)
{
	SpringArm->TargetArmLength = FMath::Clamp(SpringArm->TargetArmLength - Direction * ZoomStep, MinZoom, MaxZoom);
}

void ASystemMapCameraPawn::FocusOn(const FVector& WorldLocation)
{
	SetActorLocation(FVector(WorldLocation.X, WorldLocation.Y, GetActorLocation().Z));
}
