#include "HexMapActor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogHexMap, Log, All);

namespace
{
	const FName SpriteParam(TEXT("SpriteTexture"));
	const FName TintParam(TEXT("Tint"));
	const FLinearColor TintNormal(1.f, 1.f, 1.f);
	const FLinearColor TintReachable(0.6f, 1.6f, 2.2f);
	const FLinearColor TintHovered(2.6f, 2.3f, 1.2f);
	const FLinearColor TintCurrent(2.6f, 1.3f, 0.35f);

	template <typename T>
	void Shuffle(TArray<T>& Array, FRandomStream& Stream)
	{
		for (int32 i = Array.Num() - 1; i > 0; --i)
		{
			Array.Swap(i, Stream.RandRange(0, i));
		}
	}
}

AHexMapActor::AHexMapActor()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	PlaneMesh = Plane.Object;
}

void AHexMapActor::BeginPlay()
{
	Super::BeginPlay();
	Generate(Seed);
}

FVector AHexMapActor::CellToWorld(int32 Col, int32 Row) const
{
	const float W = 1.5f * HexRadius;
	const float H = FMath::Sqrt(3.f) * HexRadius;
	const float SpanX = W * (Columns - 1);
	const float SpanY = H * (Rows + 0.5f);
	const float X = Col * W - SpanX / 2.f;
	const float Y = Row * H + ((Col & 1) ? H / 2.f : 0.f) - (SpanY - H) / 2.f;
	// Top-down camera: screen-right = +Y, screen-up = +X.
	return GetActorLocation() + FVector(-Y, X, 0.f);
}

bool AHexMapActor::WorldToCell(const FVector& World, int32& OutCol, int32& OutRow) const
{
	float Best = HexRadius * 0.95f;
	OutCol = OutRow = -1;
	for (int32 R = 0; R < Rows; ++R)
	{
		for (int32 C = 0; C < Columns; ++C)
		{
			const float D = FVector::Dist2D(World, CellToWorld(C, R));
			if (D < Best)
			{
				Best = D;
				OutCol = C;
				OutRow = R;
			}
		}
	}
	return OutCol >= 0;
}

int32 AHexMapActor::HexDistance(int32 ColA, int32 RowA, int32 ColB, int32 RowB) const
{
	// odd-q offset -> axial
	const int32 RA = RowA - (ColA - (ColA & 1)) / 2;
	const int32 RB = RowB - (ColB - (ColB & 1)) / 2;
	const int32 DQ = ColB - ColA;
	const int32 DR = RB - RA;
	return (FMath::Abs(DQ) + FMath::Abs(DR) + FMath::Abs(DQ + DR)) / 2;
}

EHexFeature AHexMapActor::GetFeature(int32 Col, int32 Row) const
{
	return IsValidCell(Col, Row) ? Cells[Index(Col, Row)].Feature : EHexFeature::Empty;
}

UStaticMeshComponent* AHexMapActor::AddSprite(UTexture2D* Texture, int32 Col, int32 Row, float Z, int32 SortPriority, float Scale, FVector2D Offset, UMaterialInstanceDynamic** OutMID)
{
	if (!Texture || !SpriteMaterial || !PlaneMesh)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetStaticMesh(PlaneMesh);
	Comp->SetupAttachment(RootComponent);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);
	Comp->SetTranslucentSortPriority(SortPriority);
	Comp->RegisterComponent();
	const FVector Center = CellToWorld(Col, Row) + FVector(-Offset.Y, Offset.X, Z);
	Comp->SetWorldLocationAndRotation(Center, FRotator(0.f, 90.f, 0.f));
	Comp->SetWorldScale3D(FVector(2.f * HexRadius / 100.f * Scale, 2.f * HexRadius / 100.f * Scale, 1.f));
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(SpriteMaterial, this);
	MID->SetTextureParameterValue(SpriteParam, Texture);
	Comp->SetMaterial(0, MID);
	if (OutMID)
	{
		*OutMID = MID;
	}
	Sprites.Add(Comp);
	return Comp;
}

void AHexMapActor::ClearSprites()
{
	for (UStaticMeshComponent* Comp : Sprites)
	{
		if (Comp)
		{
			Comp->DestroyComponent();
		}
	}
	Sprites.Reset();
	Ship = nullptr;
}

void AHexMapActor::Generate(int32 InSeed)
{
	ClearSprites();
	const int32 UsedSeed = InSeed != 0 ? InSeed : static_cast<int32>(FDateTime::Now().GetTicks() & 0x7fffffff);
	FRandomStream Stream(UsedSeed);

	const int32 Total = Columns * Rows;
	Cells.SetNum(Total);
	for (FHexCell& Cell : Cells)
	{
		Cell = FHexCell();
	}

	TArray<int32> Order;
	for (int32 i = 0; i < Total; ++i)
	{
		Order.Add(i);
	}
	Shuffle(Order, Stream);

	auto MakePool = [&Stream](const TArray<TObjectPtr<UTexture2D>>& Source)
	{
		TArray<UTexture2D*> Pool;
		for (UTexture2D* Tex : Source)
		{
			if (Tex)
			{
				Pool.Add(Tex);
			}
		}
		Shuffle(Pool, Stream);
		return Pool;
	};
	TMap<EHexFeature, TArray<UTexture2D*>> Pools;
	Pools.Add(EHexFeature::Station, MakePool(StationTextures));
	Pools.Add(EHexFeature::Nebula, MakePool(NebulaTextures));
	Pools.Add(EHexFeature::AsteroidBelt, MakePool(AsteroidBeltTextures));
	Pools.Add(EHexFeature::Planet, MakePool(PlanetTextures));
	Pools.Add(EHexFeature::Star, MakePool(StarTextures));
	Pools.Add(EHexFeature::BlackHole, MakePool(BlackHoleTextures));
	Pools.Add(EHexFeature::IonStar, MakePool(IonStarTextures));

	const EHexFeature Others[] = {EHexFeature::Planet, EHexFeature::Star, EHexFeature::BlackHole, EHexFeature::IonStar};
	auto PickOther = [&]() -> EHexFeature
	{
		float Sum = 0.f;
		for (int32 k = 0; k < UE_ARRAY_COUNT(Others); ++k)
		{
			if (Pools[Others[k]].Num() > 0)
			{
				Sum += OtherWeights.IsValidIndex(k) ? OtherWeights[k] : 1.f;
			}
		}
		float Roll = Stream.FRand() * Sum;
		for (int32 k = 0; k < UE_ARRAY_COUNT(Others); ++k)
		{
			if (Pools[Others[k]].Num() == 0)
			{
				continue;
			}
			Roll -= OtherWeights.IsValidIndex(k) ? OtherWeights[k] : 1.f;
			if (Roll <= 0.f)
			{
				return Others[k];
			}
		}
		return EHexFeature::Empty;
	};

	int32 Next = 0;
	auto Assign = [&](EHexFeature Feature, int32 Count)
	{
		for (int32 n = 0; n < Count && Next < Total; ++n, ++Next)
		{
			Cells[Order[Next]].Feature = Feature;
		}
	};
	Assign(EHexFeature::Station, NumStations);
	Assign(EHexFeature::Nebula, NumNebulas);
	Assign(EHexFeature::AsteroidBelt, NumAsteroidBelts);
	for (; Next < Total; ++Next)
	{
		Cells[Order[Next]].Feature = PickOther();
	}

	TMap<EHexFeature, int32> Counts;
	for (FHexCell& Cell : Cells)
	{
		if (TArray<UTexture2D*>* Pool = Pools.Find(Cell.Feature))
		{
			if (Pool->Num() > 0)
			{
				Cell.ContentTexture = Pool->Pop();
			}
			else
			{
				UE_LOG(LogHexMap, Warning, TEXT("Out of unique textures for %s"), *UEnum::GetValueAsString(Cell.Feature));
			}
		}
		Counts.FindOrAdd(Cell.Feature)++;
	}

	for (int32 R = 0; R < Rows; ++R)
	{
		for (int32 C = 0; C < Columns; ++C)
		{
			FHexCell& Cell = Cells[Index(C, R)];
			const bool bNebula = Cell.Feature == EHexFeature::Nebula;
			Cell.Content = AddSprite(Cell.ContentTexture, C, R, bNebula ? 5.f : 15.f, bNebula ? 1 : 3);
			Cell.Fog = AddSprite(UnknownTexture, C, R, 20.f, 4);
			UMaterialInstanceDynamic* FrameMID = nullptr;
			AddSprite(FrameTexture, C, R, 25.f, 5, 1.f, FVector2D::ZeroVector, &FrameMID);
			Cell.FrameMaterial = FrameMID;
			if (Cell.Content)
			{
				Cell.Content->SetVisibility(false);
			}
		}
	}

	PlayerCell = FIntPoint(Stream.RandRange(0, Columns - 1), Stream.RandRange(0, Rows - 1));
	Ship = AddSprite(ShipTexture, PlayerCell.X, PlayerCell.Y, 30.f, 6, 0.42f, FVector2D(0.f, HexRadius * 0.5f));
	RevealAround(PlayerCell.X, PlayerCell.Y);
	RefreshHighlights();

	FString Summary;
	for (const TPair<EHexFeature, int32>& Pair : Counts)
	{
		Summary += FString::Printf(TEXT("%s=%d "), *UEnum::GetValueAsString(Pair.Key), Pair.Value);
	}
	UE_LOG(LogHexMap, Log, TEXT("VF_MAP seed=%d start=(%d,%d) %s"), UsedSeed, PlayerCell.X, PlayerCell.Y, *Summary);
}

void AHexMapActor::Reveal(int32 Col, int32 Row)
{
	if (!IsValidCell(Col, Row))
	{
		return;
	}
	FHexCell& Cell = Cells[Index(Col, Row)];
	Cell.bRevealed = true;
	if (Cell.Content)
	{
		Cell.Content->SetVisibility(true);
	}
	if (Cell.Fog)
	{
		Cell.Fog->SetVisibility(false);
	}
}

void AHexMapActor::RevealAround(int32 Col, int32 Row)
{
	for (int32 R = 0; R < Rows; ++R)
	{
		for (int32 C = 0; C < Columns; ++C)
		{
			if (HexDistance(Col, Row, C, R) <= 1)
			{
				Reveal(C, R);
			}
		}
	}
}

void AHexMapActor::RevealAll()
{
	for (int32 R = 0; R < Rows; ++R)
	{
		for (int32 C = 0; C < Columns; ++C)
		{
			Reveal(C, R);
		}
	}
}

bool AHexMapActor::CanTravelTo(int32 Col, int32 Row) const
{
	if (!IsValidCell(Col, Row))
	{
		return false;
	}
	const int32 Dist = HexDistance(PlayerCell.X, PlayerCell.Y, Col, Row);
	return Dist >= 1 && Dist <= JumpRange;
}

bool AHexMapActor::TravelTo(int32 Col, int32 Row)
{
	if (!CanTravelTo(Col, Row))
	{
		return false;
	}
	PlayerCell = FIntPoint(Col, Row);
	if (Ship)
	{
		Ship->SetWorldLocation(CellToWorld(Col, Row) + FVector(-HexRadius * 0.5f, 0.f, 30.f));
	}
	RevealAround(Col, Row);
	RefreshHighlights();
	UE_LOG(LogHexMap, Log, TEXT("VF_TRAVEL (%d,%d) %s"), Col, Row, *UEnum::GetValueAsString(GetFeature(Col, Row)));
	return true;
}

void AHexMapActor::SetHovered(int32 Col, int32 Row)
{
	const FIntPoint NewHover = IsValidCell(Col, Row) ? FIntPoint(Col, Row) : FIntPoint(-1, -1);
	if (NewHover != HoveredCell)
	{
		HoveredCell = NewHover;
		RefreshHighlights();
	}
}

void AHexMapActor::RefreshHighlights()
{
	for (int32 R = 0; R < Rows; ++R)
	{
		for (int32 C = 0; C < Columns; ++C)
		{
			UMaterialInstanceDynamic* MID = Cells[Index(C, R)].FrameMaterial;
			if (!MID)
			{
				continue;
			}
			FLinearColor Tint = TintNormal;
			if (FIntPoint(C, R) == PlayerCell)
			{
				Tint = TintCurrent;
			}
			else if (CanTravelTo(C, R))
			{
				Tint = FIntPoint(C, R) == HoveredCell ? TintHovered : TintReachable;
			}
			MID->SetVectorParameterValue(TintParam, Tint);
		}
	}
}
