#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShipMarker.generated.h"

class UStaticMeshComponent;

/** The player's ship on the system map. Glides to its target hex. */
UCLASS()
class VOIDFRONTIER_API AShipMarker : public AActor
{
	GENERATED_BODY()

public:
	AShipMarker();

	virtual void Tick(float DeltaSeconds) override;

	void MoveTo(const FVector& HexCenter);
	void SnapTo(const FVector& HexCenter);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Ship")
	float HoverHeight = 60.f;

	UPROPERTY(EditAnywhere, Category = "Ship")
	float MoveInterpSpeed = 4.f;

	UPROPERTY(EditAnywhere, Category = "Ship")
	FLinearColor Color = FLinearColor(1.f, 0.4f, 0.05f);

private:
	FVector TargetLocation = FVector::ZeroVector;
};
