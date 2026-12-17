#include "Map/HexTileActor.h"
#include "Map/HexSystemMap.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AHexTileActor::AHexTileActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Mesh"));
	Mesh->bUseAsyncCooking = true;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCastShadow(false);
	RootComponent = Mesh;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (DefaultMaterial.Succeeded())
	{
		BaseMaterial = DefaultMaterial.Object;
	}
}

void AHexTileActor::InitTile(const FHexCoord& InCoord, float HexSize, float Height, float Gap)
{
	Coord = InCoord;
	BuildMesh(HexSize * (1.f - Gap), Height);

	if (BaseMaterial && !MaterialInstance)
	{
		MaterialInstance = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Mesh->SetMaterial(0, MaterialInstance);
	}
	UpdateMaterial();
}

void AHexTileActor::BuildMesh(float Radius, float Height)
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;

	FVector Corners[6];
	for (int32 i = 0; i < 6; ++i)
	{
		const float AngleRad = FMath::DegreesToRadians(60.f * i - 30.f);
		const FVector2D PlanePoint(Radius * FMath::Cos(AngleRad), Radius * FMath::Sin(AngleRad));
		Corners[i] = AHexSystemMap::PlaneToWorld(PlanePoint);
	}

	// Triangles are added with both windings so the tile renders regardless of the engine's front-face convention.
	auto AddDoubleSidedTriangle = [&Triangles](int32 A, int32 B, int32 C)
	{
		Triangles.Append({ A, B, C, A, C, B });
	};

	// Top face: center fan.
	const FVector Up(0.f, 0.f, 1.f);
	const FVector TopOffset(0.f, 0.f, Height);
	Vertices.Add(TopOffset);
	Normals.Add(Up);
	for (int32 i = 0; i < 6; ++i)
	{
		Vertices.Add(Corners[i] + TopOffset);
		Normals.Add(Up);
	}
	for (int32 i = 0; i < 6; ++i)
	{
		AddDoubleSidedTriangle(0, 1 + i, 1 + (i + 1) % 6);
	}

	// Side walls.
	for (int32 i = 0; i < 6; ++i)
	{
		const FVector& C0 = Corners[i];
		const FVector& C1 = Corners[(i + 1) % 6];
		const FVector Outward = ((C0 + C1) * 0.5f).GetSafeNormal();
		const int32 Base = Vertices.Num();
		Vertices.Append({ C0 + TopOffset, C1 + TopOffset, C1, C0 });
		Normals.Append({ Outward, Outward, Outward, Outward });
		AddDoubleSidedTriangle(Base, Base + 1, Base + 2);
		AddDoubleSidedTriangle(Base, Base + 2, Base + 3);
	}

	Mesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), true);
}

void AHexTileActor::SetBaseColor(const FLinearColor& InColor)
{
	BaseColor = InColor;
	UpdateMaterial();
}

void AHexTileActor::SetHovered(bool bInHovered)
{
	bHovered = bInHovered;
	UpdateMaterial();
}

void AHexTileActor::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	UpdateMaterial();
}

void AHexTileActor::UpdateMaterial()
{
	if (!MaterialInstance)
	{
		return;
	}
	FLinearColor Color = BaseColor;
	if (bHovered)
	{
		Color = FLinearColor::LerpUsingHSV(Color, FLinearColor::White, 0.3f);
	}
	if (bSelected)
	{
		Color = FLinearColor::LerpUsingHSV(Color, FLinearColor::White, 0.55f);
	}
	MaterialInstance->SetVectorParameterValue(ColorParameterName, Color);
}
