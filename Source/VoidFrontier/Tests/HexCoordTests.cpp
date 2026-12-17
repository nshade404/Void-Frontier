#include "Hex/HexCoord.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexCoordDistanceTest, "VoidFrontier.Hex.Distance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHexCoordDistanceTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Same hex"), FHexCoord::Distance(FHexCoord(0, 0), FHexCoord(0, 0)), 0);
	TestEqual(TEXT("Neighbor"), FHexCoord::Distance(FHexCoord(0, 0), FHexCoord(1, -1)), 1);
	TestEqual(TEXT("Straight line"), FHexCoord::Distance(FHexCoord(0, 0), FHexCoord(3, 0)), 3);
	TestEqual(TEXT("Diagonal"), FHexCoord::Distance(FHexCoord(-2, 1), FHexCoord(1, -3)), 4);
	TestEqual(TEXT("Symmetric"), FHexCoord::Distance(FHexCoord(1, -3), FHexCoord(-2, 1)), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexCoordNeighborsTest, "VoidFrontier.Hex.Neighbors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHexCoordNeighborsTest::RunTest(const FString& Parameters)
{
	const FHexCoord Center(2, -1);
	const TArray<FHexCoord> Neighbors = Center.Neighbors();
	TestEqual(TEXT("Six neighbors"), Neighbors.Num(), 6);
	for (const FHexCoord& Neighbor : Neighbors)
	{
		TestEqual(TEXT("Neighbor is 1 away"), FHexCoord::Distance(Center, Neighbor), 1);
	}
	TestTrue(TEXT("Direction wraps"), FHexCoord::Direction(7) == FHexCoord::Direction(1));
	TestTrue(TEXT("Negative direction wraps"), FHexCoord::Direction(-1) == FHexCoord::Direction(5));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexCoordRangeTest, "VoidFrontier.Hex.Range",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHexCoordRangeTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Radius 0"), FHexCoord::Range(FHexCoord(), 0).Num(), 1);
	TestEqual(TEXT("Radius 1"), FHexCoord::Range(FHexCoord(), 1).Num(), 7);
	TestEqual(TEXT("Radius 8"), FHexCoord::Range(FHexCoord(), 8).Num(), 217);
	TestEqual(TEXT("Negative radius"), FHexCoord::Range(FHexCoord(), -1).Num(), 0);

	const FHexCoord Center(3, -2);
	for (const FHexCoord& Coord : FHexCoord::Range(Center, 4))
	{
		TestTrue(TEXT("Within radius"), FHexCoord::Distance(Center, Coord) <= 4);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHexCoordPlaneTest, "VoidFrontier.Hex.PlaneRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHexCoordPlaneTest::RunTest(const FString& Parameters)
{
	const double Size = 100.0;
	for (const FHexCoord& Coord : FHexCoord::Range(FHexCoord(), 6))
	{
		const FVector2D Center = Coord.ToPlane(Size);
		TestTrue(*FString::Printf(TEXT("Center of %s"), *Coord.ToString()), FHexCoord::FromPlane(Center, Size) == Coord);
		// A point well inside the hex (40% of the inner radius) still maps back to it.
		const FVector2D Nudged = Center + FVector2D(Size * 0.35, -Size * 0.2);
		TestTrue(*FString::Printf(TEXT("Inside %s"), *Coord.ToString()), FHexCoord::FromPlane(Nudged, Size) == Coord);
	}
	return true;
}

#endif
