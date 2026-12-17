#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ShipEngine.generated.h"

/** Engines trade travel range against combat agility (see docs/DESIGN.md 3.3). */
UENUM(BlueprintType)
enum class EShipEngineType : uint8
{
	HeavyThruster UMETA(DisplayName = "Heavy Thruster"),
	StandardDrive UMETA(DisplayName = "Standard Drive"),
	JumpDrive UMETA(DisplayName = "Jump Drive")
};

USTRUCT(BlueprintType)
struct VOIDFRONTIER_API FShipEngineStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine")
	FText DisplayName;

	/** Max hex distance per jump. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine", meta = (ClampMin = "1"))
	int32 JumpRange = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine", meta = (ClampMin = "0"))
	int32 FuelPerJump = 2;

	/** Added to dodge chance in ship combat (0.15 = +15%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Engine")
	float DodgeBonus = 0.05f;
};

UCLASS()
class VOIDFRONTIER_API UShipEngineLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Engine")
	static FShipEngineStats GetEngineStats(EShipEngineType Engine);
};
