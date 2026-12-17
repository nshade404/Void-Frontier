#pragma once

#include "CoreMinimal.h"
#include "HexCoord.generated.h"

/**
 * Axial hex coordinate (pointy-top layout, see redblobgames.com/grids/hexagons).
 * The third cube coordinate is derived: S = -Q - R.
 */
USTRUCT(BlueprintType)
struct VOIDFRONTIER_API FHexCoord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hex")
	int32 Q = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hex")
	int32 R = 0;

	FHexCoord() = default;
	FHexCoord(int32 InQ, int32 InR) : Q(InQ), R(InR) {}

	int32 S() const { return -Q - R; }

	bool operator==(const FHexCoord& Other) const { return Q == Other.Q && R == Other.R; }
	bool operator!=(const FHexCoord& Other) const { return !(*this == Other); }
	FHexCoord operator+(const FHexCoord& Other) const { return FHexCoord(Q + Other.Q, R + Other.R); }
	FHexCoord operator-(const FHexCoord& Other) const { return FHexCoord(Q - Other.Q, R - Other.R); }

	static int32 Distance(const FHexCoord& A, const FHexCoord& B);

	/** One of the 6 neighbor offsets. Index wraps, so any integer is valid. */
	static FHexCoord Direction(int32 Index);

	FHexCoord Neighbor(int32 DirectionIndex) const { return *this + Direction(DirectionIndex); }
	TArray<FHexCoord> Neighbors() const;

	/** All hexes within Radius of Center (inclusive), in a deterministic order. */
	static TArray<FHexCoord> Range(const FHexCoord& Center, int32 Radius);

	/** Hex center on a 2D plane, for hexes with circumradius HexSize. */
	FVector2D ToPlane(double HexSize) const;
	static FHexCoord FromPlane(const FVector2D& Point, double HexSize);

	/** Rounds fractional axial coordinates to the nearest hex. */
	static FHexCoord Round(double FracQ, double FracR);

	FString ToString() const { return FString::Printf(TEXT("(%d, %d)"), Q, R); }

	friend uint32 GetTypeHash(const FHexCoord& Coord)
	{
		return HashCombine(::GetTypeHash(Coord.Q), ::GetTypeHash(Coord.R));
	}
};
