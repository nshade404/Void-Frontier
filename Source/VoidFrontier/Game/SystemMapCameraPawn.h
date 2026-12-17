#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SystemMapCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

/** Top-down camera for the system map. WASD / arrow keys pan, mouse wheel zooms. */
UCLASS()
class VOIDFRONTIER_API ASystemMapCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ASystemMapCameraPawn();

	virtual void Tick(float DeltaSeconds) override;

	/** Positive zooms in, negative zooms out. */
	void Zoom(float Direction);

	void FocusOn(const FVector& WorldLocation);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float PanSpeed = 1500.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float ZoomStep = 250.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MinZoom = 600.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float MaxZoom = 6000.f;
};
