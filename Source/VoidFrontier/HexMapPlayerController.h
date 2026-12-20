#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HexMapPlayerController.generated.h"

class AHexMapActor;

/** Point-and-click control for the system map: hover highlights reachable hexes, left-click travels. */
UCLASS()
class VOIDFRONTIER_API AHexMapPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AHexMapPlayerController();

	virtual void PlayerTick(float DeltaTime) override;

	UFUNCTION(Exec) void VFTravel(int32 Col, int32 Row);
	UFUNCTION(Exec) void VFRevealAll();
	UFUNCTION(Exec) void VFNewMap(int32 NewSeed);
	/** Test helper: clicks the screen position of a random reachable hex through the normal mouse path. */
	UFUNCTION(Exec) void VFTestClick();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	AHexMapActor* GetMap();
	bool ScreenToCell(const FVector2D& ScreenPos, int32& OutCol, int32& OutRow);
	bool ClickAt(const FVector2D& ScreenPos);
	void OnLeftClick();

	TWeakObjectPtr<AHexMapActor> Map;
};
