#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HexMapActor.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;

UENUM(BlueprintType)
enum class EHexFeature : uint8
{
	Empty,
	Station,
	Nebula,
	AsteroidBelt,
	Planet,
	Star,
	BlackHole,
	IonStar
};

USTRUCT(BlueprintType)
struct FHexCell
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hex")
	EHexFeature Feature = EHexFeature::Empty;

	UPROPERTY(BlueprintReadOnly, Category = "Hex")
	bool bRevealed = false;

	UPROPERTY()
	TObjectPtr<UTexture2D> ContentTexture;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Content;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Fog;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FrameMaterial;
};

/** Generates a new random hex system map on BeginPlay and handles travel and fog of war. */
UCLASS()
class VOIDFRONTIER_API AHexMapActor : public AActor
{
	GENERATED_BODY()

public:
	AHexMapActor();

	UPROPERTY(EditAnywhere, Category = "Map") int32 Columns = 12;
	UPROPERTY(EditAnywhere, Category = "Map") int32 Rows = 6;
	/** Outer radius of a hex in world units. */
	UPROPERTY(EditAnywhere, Category = "Map") float HexRadius = 180.f;
	/** 0 = new random map every play. */
	UPROPERTY(EditAnywhere, Category = "Map") int32 Seed = 0;
	UPROPERTY(EditAnywhere, Category = "Map") int32 NumStations = 6;
	UPROPERTY(EditAnywhere, Category = "Map") int32 NumNebulas = 4;
	UPROPERTY(EditAnywhere, Category = "Map") int32 NumAsteroidBelts = 3;
	/** Relative odds for the remaining hexes: Planet, Star, BlackHole, IonStar. */
	UPROPERTY(EditAnywhere, Category = "Map") TArray<float> OtherWeights = {0.62f, 0.22f, 0.07f, 0.09f};
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Map") int32 JumpRange = 1;

	UPROPERTY(EditAnywhere, Category = "Art") TObjectPtr<UMaterialInterface> SpriteMaterial;
	UPROPERTY(EditAnywhere, Category = "Art") TObjectPtr<UTexture2D> FrameTexture;
	UPROPERTY(EditAnywhere, Category = "Art") TObjectPtr<UTexture2D> UnknownTexture;
	UPROPERTY(EditAnywhere, Category = "Art") TObjectPtr<UTexture2D> ShipTexture;
	UPROPERTY(EditAnywhere, Category = "Art") TArray<TObjectPtr<UTexture2D>> StationTextures;
	UPROPERTY(EditAnywhere, Category = "Art") TArray<TObjectPtr<UTexture2D>> NebulaTextures;
	UPROPERTY(EditAnywhere, Category = "Art") TArray<TObjectPtr<UTexture2D>> AsteroidBeltTextures;
	UPROPERTY(EditAnywhere, Category = "Art") TArray<TObjectPtr<UTexture2D>> PlanetTextures;
	UPROPERTY(EditAnywhere, Category = "Art") TArray<TObjectPtr<UTexture2D>> StarTextures;
	UPROPERTY(EditAnywhere, Category = "Art") TArray<TObjectPtr<UTexture2D>> BlackHoleTextures;
	UPROPERTY(EditAnywhere, Category = "Art") TArray<TObjectPtr<UTexture2D>> IonStarTextures;

	UFUNCTION(BlueprintCallable, Category = "Map") void Generate(int32 InSeed);
	UFUNCTION(BlueprintCallable, Category = "Map") bool TravelTo(int32 Col, int32 Row);
	UFUNCTION(BlueprintCallable, Category = "Map") bool CanTravelTo(int32 Col, int32 Row) const;
	UFUNCTION(BlueprintCallable, Category = "Map") void RevealAll();
	UFUNCTION(BlueprintCallable, Category = "Map") void SetHovered(int32 Col, int32 Row);
	UFUNCTION(BlueprintPure, Category = "Map") FVector CellToWorld(int32 Col, int32 Row) const;
	UFUNCTION(BlueprintPure, Category = "Map") bool WorldToCell(const FVector& World, int32& OutCol, int32& OutRow) const;
	UFUNCTION(BlueprintPure, Category = "Map") int32 HexDistance(int32 ColA, int32 RowA, int32 ColB, int32 RowB) const;
	UFUNCTION(BlueprintPure, Category = "Map") EHexFeature GetFeature(int32 Col, int32 Row) const;
	UFUNCTION(BlueprintPure, Category = "Map") FIntPoint GetPlayerCell() const { return PlayerCell; }

protected:
	virtual void BeginPlay() override;

private:
	bool IsValidCell(int32 Col, int32 Row) const { return Col >= 0 && Col < Columns && Row >= 0 && Row < Rows; }
	int32 Index(int32 Col, int32 Row) const { return Row * Columns + Col; }
	void Reveal(int32 Col, int32 Row);
	void RevealAround(int32 Col, int32 Row);
	void RefreshHighlights();
	void ClearSprites();
	UStaticMeshComponent* AddSprite(UTexture2D* Texture, int32 Col, int32 Row, float Z, int32 SortPriority, float Scale = 1.f, FVector2D Offset = FVector2D::ZeroVector, UMaterialInstanceDynamic** OutMID = nullptr);

	UPROPERTY() TObjectPtr<UStaticMesh> PlaneMesh;
	UPROPERTY() TArray<FHexCell> Cells;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sprites;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ship;

	FIntPoint PlayerCell = FIntPoint(0, 0);
	FIntPoint HoveredCell = FIntPoint(-1, -1);
};
