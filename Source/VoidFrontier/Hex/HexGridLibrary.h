#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Hex/HexCoord.h"
#include "HexGridLibrary.generated.h"

/** Blueprint access to FHexCoord math. */
UCLASS()
class VOIDFRONTIER_API UHexGridLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Hex")
	static int32 HexDistance(const FHexCoord& A, const FHexCoord& B) { return FHexCoord::Distance(A, B); }

	UFUNCTION(BlueprintPure, Category = "Hex")
	static TArray<FHexCoord> HexNeighbors(const FHexCoord& Coord) { return Coord.Neighbors(); }

	UFUNCTION(BlueprintPure, Category = "Hex")
	static TArray<FHexCoord> HexRange(const FHexCoord& Center, int32 Radius) { return FHexCoord::Range(Center, Radius); }

	UFUNCTION(BlueprintPure, Category = "Hex", meta = (DisplayName = "To String (HexCoord)", CompactNodeTitle = "->", BlueprintAutocast))
	static FString HexToString(const FHexCoord& Coord) { return Coord.ToString(); }

	UFUNCTION(BlueprintPure, Category = "Hex", meta = (DisplayName = "Equal (HexCoord)", CompactNodeTitle = "=="))
	static bool HexEquals(const FHexCoord& A, const FHexCoord& B) { return A == B; }
};
