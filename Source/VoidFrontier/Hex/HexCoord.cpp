#include "Hex/HexCoord.h"

namespace HexCoordPrivate
{
	constexpr double Sqrt3 = 1.7320508075688772;

	const FHexCoord Directions[6] = {
		FHexCoord(1, 0), FHexCoord(1, -1), FHexCoord(0, -1),
		FHexCoord(-1, 0), FHexCoord(-1, 1), FHexCoord(0, 1)
	};
}

int32 FHexCoord::Distance(const FHexCoord& A, const FHexCoord& B)
{
	const int32 DQ = A.Q - B.Q;
	const int32 DR = A.R - B.R;
	return (FMath::Abs(DQ) + FMath::Abs(DR) + FMath::Abs(DQ + DR)) / 2;
}

FHexCoord FHexCoord::Direction(int32 Index)
{
	return HexCoordPrivate::Directions[((Index % 6) + 6) % 6];
}

TArray<FHexCoord> FHexCoord::Neighbors() const
{
	TArray<FHexCoord> Result;
	Result.Reserve(6);
	for (int32 Dir = 0; Dir < 6; ++Dir)
	{
		Result.Add(Neighbor(Dir));
	}
	return Result;
}

TArray<FHexCoord> FHexCoord::Range(const FHexCoord& Center, int32 Radius)
{
	TArray<FHexCoord> Result;
	if (Radius < 0)
	{
		return Result;
	}
	Result.Reserve(1 + 3 * Radius * (Radius + 1));
	for (int32 DQ = -Radius; DQ <= Radius; ++DQ)
	{
		const int32 MinR = FMath::Max(-Radius, -DQ - Radius);
		const int32 MaxR = FMath::Min(Radius, -DQ + Radius);
		for (int32 DR = MinR; DR <= MaxR; ++DR)
		{
			Result.Add(Center + FHexCoord(DQ, DR));
		}
	}
	return Result;
}

FVector2D FHexCoord::ToPlane(double HexSize) const
{
	using namespace HexCoordPrivate;
	const double X = HexSize * (Sqrt3 * Q + Sqrt3 / 2.0 * R);
	const double Y = HexSize * (1.5 * R);
	return FVector2D(X, Y);
}

FHexCoord FHexCoord::FromPlane(const FVector2D& Point, double HexSize)
{
	using namespace HexCoordPrivate;
	const double FracQ = (Sqrt3 / 3.0 * Point.X - 1.0 / 3.0 * Point.Y) / HexSize;
	const double FracR = (2.0 / 3.0 * Point.Y) / HexSize;
	return Round(FracQ, FracR);
}

FHexCoord FHexCoord::Round(double FracQ, double FracR)
{
	const double FracS = -FracQ - FracR;
	double RQ = FMath::RoundToDouble(FracQ);
	double RR = FMath::RoundToDouble(FracR);
	const double RS = FMath::RoundToDouble(FracS);

	const double DiffQ = FMath::Abs(RQ - FracQ);
	const double DiffR = FMath::Abs(RR - FracR);
	const double DiffS = FMath::Abs(RS - FracS);

	if (DiffQ > DiffR && DiffQ > DiffS)
	{
		RQ = -RR - RS;
	}
	else if (DiffR > DiffS)
	{
		RR = -RQ - RS;
	}
	return FHexCoord(static_cast<int32>(RQ), static_cast<int32>(RR));
}
