#pragma once

#include "CoreMinimal.h"
#include "Misc/EnumRange.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CelestialFeature.generated.h"

/** The fixed celestial body of a hex. Decides which missions and hazards it rolls each turn. */
UENUM(BlueprintType)
enum class ECelestialFeature : uint8
{
	AsteroidBelt UMETA(DisplayName = "Asteroid Belt"),
	GasGiant UMETA(DisplayName = "Gas Giant"),
	RockyPlanet UMETA(DisplayName = "Rocky Planet / Moon"),
	IceField UMETA(DisplayName = "Ice Field"),
	Nebula UMETA(DisplayName = "Nebula"),
	Derelict UMETA(DisplayName = "Derelict / Station Ruins"),
	TradeStation UMETA(DisplayName = "Trade Station"),
	StarCorona UMETA(DisplayName = "Star Corona / Binary Star")
};
ENUM_RANGE_BY_FIRST_AND_LAST(ECelestialFeature, ECelestialFeature::AsteroidBelt, ECelestialFeature::StarCorona);

USTRUCT(BlueprintType)
struct VOIDFRONTIER_API FCelestialFeatureInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Celestial")
	FText DisplayName;

	/** Short summary of the mission types this feature offers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Celestial", meta = (MultiLine = true))
	FText MissionSummary;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Celestial")
	FLinearColor Color = FLinearColor::Gray;

	/** Relative chance of this feature when generating the system map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Celestial", meta = (ClampMin = "0.0"))
	float GenerationWeight = 1.f;
};

UCLASS()
class VOIDFRONTIER_API UCelestialFeatureLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Celestial")
	static FCelestialFeatureInfo GetDefaultFeatureInfo(ECelestialFeature Feature);

	static TMap<ECelestialFeature, FCelestialFeatureInfo> MakeDefaultFeatureTable();
};
