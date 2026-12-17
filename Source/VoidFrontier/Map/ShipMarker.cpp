#include "Map/ShipMarker.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AShipMarker::AShipMarker()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.6f));
	RootComponent = Mesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(ConeMesh.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (ShapeMaterial.Succeeded())
	{
		Mesh->SetMaterial(0, ShapeMaterial.Object);
	}
}

void AShipMarker::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void AShipMarker::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FVector Current = GetActorLocation();
	if (!Current.Equals(TargetLocation, 0.5f))
	{
		SetActorLocation(FMath::VInterpTo(Current, TargetLocation, DeltaSeconds, MoveInterpSpeed));
	}
}

void AShipMarker::MoveTo(const FVector& HexCenter)
{
	TargetLocation = HexCenter + FVector(0.f, 0.f, HoverHeight);
}

void AShipMarker::SnapTo(const FVector& HexCenter)
{
	MoveTo(HexCenter);
	SetActorLocation(TargetLocation);
}
