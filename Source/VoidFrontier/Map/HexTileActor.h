#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Hex/HexCoord.h"
#include "HexTileActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

/** One clickable hex prism on the system map. Visual only; tile data lives in AHexSystemMap. */
UCLASS()
class VOIDFRONTIER_API AHexTileActor : public AActor
{
	GENERATED_BODY()

public:
	AHexTileActor();

	/** Builds the hex mesh. HexSize is the circumradius, Gap is the fraction trimmed off for spacing. */
	void InitTile(const FHexCoord& InCoord, float HexSize, float Height, float Gap);

	void SetBaseColor(const FLinearColor& InColor);
	void SetHovered(bool bInHovered);
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintPure, Category = "Hex")
	FHexCoord GetCoord() const { return Coord; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Hex")
	TObjectPtr<UProceduralMeshComponent> Mesh;

	/** Needs a vector parameter named ColorParameterName. */
	UPROPERTY(EditDefaultsOnly, Category = "Hex")
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Hex")
	FName ColorParameterName = TEXT("Color");

private:
	void BuildMesh(float Radius, float Height);
	void UpdateMaterial();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MaterialInstance;

	FHexCoord Coord;
	FLinearColor BaseColor = FLinearColor::Black;
	bool bHovered = false;
	bool bSelected = false;
};
