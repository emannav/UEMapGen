#include "Generation/WorldGenerator.h"

// Built-in Unreal generation headers
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"

// BeginPlay header
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h" // for TActorIterator

// Self made headers
#include "Features/MockFeatures.h"
#include "Interaction/FeatureMetadataComponent.h"
#include "Features/FeatureType.h"
#include "OSM/OSMParser.h"

#include "Features/FeatureBuilder.h"
#include "Geo/GeoProjection.h"

// The constructor for the class
AWorldGenerator::AWorldGenerator()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(
		TEXT("/Engine/BasicShapes/Cube.Cube"));

	CubeMesh = CubeFinder.Object;

	CurrentPlayerChunk = FIntPoint(INT32_MAX, INT32_MAX);

	RoadMesh = CubeMesh; // simple default for roads

}

static FVector2D GetAnchorCentre2D(const TArray<FVector2D>& Points)
{
	// Needs a closed polygon and ignores last duplicate point.
	const int32 Count = Points.Num();

	if (Count < 3) {
		return FVector2D::ZeroVector;
	}

	// Ensures all points are processed unless the last is a duplicate.
	const int32 End = (Points[0] == Points[Count - 1]) ? (Count - 1) : Count;

	FVector2D Sum(0, 0); // Initialises vector Sum
	// Produce the mean vector i.e. the centre point
	for (int32 i = 0; i < End; ++i) {
		Sum += Points[i];
	}
	return Sum / float(End);
}

// Get bounds axis alligne from flat footprint
static void GetFootprintScale2D(const TArray<FVector2D>& Points, FVector2D& OutMin, FVector2D& OutMax)
{
	OutMin = FVector2D(FLT_MAX, FLT_MAX); // Starting large ensures first real point becomes initial bounds.    
	OutMax = FVector2D(-FLT_MAX, -FLT_MAX); // Starting small ensures first real point becomes initial bounds. 

	// Ensures all points are processed unless the last is a duplicate.
	const int32 Count = Points.Num();
	const int32 End = (Count > 1 && Points[0] == Points[Count - 1]) ? (Count - 1) : Count;

	// Iterate through each point and increase bounds to include it.
	for (int32 i = 0; i < End; ++i)
	{
		OutMin.X = FMath::Min(OutMin.X, Points[i].X);
		OutMin.Y = FMath::Min(OutMin.Y, Points[i].Y);
		OutMax.X = FMath::Max(OutMax.X, Points[i].X);
		OutMax.Y = FMath::Max(OutMax.Y, Points[i].Y);
	}
}

// Get associated name for feature and use it for feature display
static FString GetFeatureDisplayName(
	const TMap<FString, FString>& Tags,
	const FString& FallbackPrefix,
	int64 SourceId)
{
	if (const FString* NameTag = Tags.Find(TEXT("name")))
	{
		return *NameTag;
	}

	return FString::Printf(TEXT("%s_%lld"), *FallbackPrefix, SourceId);
}


// Simple method to clear all generated actors.
void AWorldGenerator::ClearGeneratedTest()
{
	// Ensures original materials are cleared after highlight material swap
	OriginalMaterials.Empty();

	for (AActor* A : SpawnedActors)
	{
		if (IsValid(A))
		{
			A->Destroy();
		}
	}
	SpawnedActors.Empty();

	// Removes DebugLines; a way to remove our "roads" after deletion
	FlushPersistentDebugLines(GetWorld());

	UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: Cleared all generated actors"));
}

void AWorldGenerator::GenerateTest()
{
	UE_LOG(LogTemp, Warning, TEXT("WorldGenerator::Generate called"));

	ClearGeneratedTest(); // Remove previously generated to prevent memory exhaustion.

	// Clear chunk state
	ChunkToActors.Empty();
	LoadedChunks.Empty();
	CurrentPlayerChunk = FIntPoint(INT32_MAX, INT32_MAX);

	// Temporary: pulls mock data to validate integration
	TArray<FBuildingFeature> Buildings;
	TArray<FRoadFeature> Roads;
	FMockFeatures::BuildMockFeatureSet(Buildings, Roads, ChosenAmounts, SpawnRangeMeters);

	if (!CubeMesh)
	{
		UE_LOG(LogTemp, Error, TEXT("WorldGenerator: Cube mesh not loaded"));
		return;
	}


	// Building generation; simple cube approximations
	for (const FBuildingFeature& B : Buildings)
	{

		// A valid building footprint must be a closed polygon (min 4 points); sanity check
		if (B.Footprint.Num() < 4)
			continue;

		const FVector2D Centre = GetAnchorCentre2D(B.Footprint);

		FVector2D Min, Max;
		GetFootprintScale2D(B.Footprint, Min, Max);

		const float WidthM = FMath::Max(0.5f, Max.X - Min.X);
		const float DepthM = FMath::Max(0.5f, Max.Y - Min.Y);
		const float HeightM = FMath::Max(0.5f, B.HeightMeters);

		// Unreal units = cm. Our features = m. Convert here (*100.f).
		const FVector SpawnLocationCm(Centre.X * 100.f, Centre.Y * 100.f, (HeightM * 100.f) * 0.5f);

		const FString* NameTag = B.Tags.Find(TEXT("name"));
		FString Name = NameTag ? *NameTag : TEXT("Unknown");

		UE_LOG(LogTemp, Warning,
			TEXT("Generated %s at meters(%.2f, %.2f) -> UE(%s)"),
			*Name,
			Centre.X,
			Centre.Y,
			*SpawnLocationCm.ToString()
		);


		AActor* BuildingActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
		// Spawn succeeds
		if (!BuildingActor) continue;

		// Set the mesh component for the building
		UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(BuildingActor);
		if (!MeshComp)
		{
			continue;
		}

		// Set the actual mesh regarding the component
		UStaticMesh* MeshToUse = BuildingMesh ? BuildingMesh : CubeMesh;
		if (!MeshToUse)
		{
			continue;
		}

		// Set the mesh components
		MeshComp->SetStaticMesh(MeshToUse);

		BuildingActor->SetRootComponent(MeshComp);
		MeshComp->RegisterComponent();
		BuildingActor->AddInstanceComponent(MeshComp);

		BuildingActor->SetActorLocation(SpawnLocationCm);

		// Cube is 100cm in engine basic shapes by default, so scale relative to that.
		const FVector Scale((WidthM * 100.f) / 100.f, (DepthM * 100.f) / 100.f, (HeightM * 100.f) / 100.f);
		MeshComp->SetWorldScale3D(Scale);

		// Metadata
		UFeatureMetadataComponent* Meta = NewObject<UFeatureMetadataComponent>(BuildingActor);
		Meta->SourceId = B.SourceId;
		Meta->Tags = B.Tags;
		Meta->FeatureType = EFeatureType::Building;
		Meta->RegisterComponent();
		Meta->BoundsMinMeters = Min;
		Meta->BoundsMaxMeters = Max;
		BuildingActor->AddInstanceComponent(Meta);

		// Appropriately name the actor
		const FString BuildingLabel = GetFeatureDisplayName(
			B.Tags,
			TEXT("Building"),
			B.SourceId
		);

		BuildingActor->SetActorLabel(BuildingLabel);


		SpawnedActors.Add(BuildingActor);

		// Chunk section
		AddActorToChunks(BuildingActor, Min, Max);
		// Starts hidden; Tick reveals relevant chunks
		BuildingActor->SetActorHiddenInGame(true);
		BuildingActor->SetActorEnableCollision(false);

	}

	// Road generation; spline-based
	for (const FRoadFeature& R : Roads)
	{
		if (R.Centerline.Num() < 2)
			continue;

		// Get road bounds in meters based on centreline
		FVector2D Min(FLT_MAX, FLT_MAX);
		FVector2D Max(-FLT_MAX, -FLT_MAX);

		for (const FVector2D& P : R.Centerline)
		{
			Min.X = FMath::Min(Min.X, P.X);
			Min.Y = FMath::Min(Min.Y, P.Y);
			Max.X = FMath::Max(Max.X, P.X);
			Max.Y = FMath::Max(Max.Y, P.Y);
		}

		// Optional debug line
		if (bDrawRoadDebug)
		{
			for (int32 i = 0; i < R.Centerline.Num() - 1; ++i)
			{
				const FVector A(R.Centerline[i].X * 100.f, R.Centerline[i].Y * 100.f, 10.f);
				const FVector B(R.Centerline[i + 1].X * 100.f, R.Centerline[i + 1].Y * 100.f, 10.f);

				DrawDebugLine(GetWorld(), A, B, FColor::Green, true, 0.f, 0, 8.f);
			}
		}

		// Spawn road actor at origin; root and spline define the transforms
		AActor* RoadActor = GetWorld()->SpawnActor<AActor>(
			AActor::StaticClass(),
			FVector::ZeroVector,
			FRotator::ZeroRotator
		);
		if (!RoadActor) continue;

		// Minimal root component so the actor has a stable transform
		USceneComponent* Root = NewObject<USceneComponent>(RoadActor);
		RoadActor->SetRootComponent(Root);
		Root->RegisterComponent();
		RoadActor->AddInstanceComponent(Root);

		// Place the actor at world origin for simplicity; spline points will be local to actor
		RoadActor->SetActorLocation(FVector::ZeroVector);

		// Create spline component
		USplineComponent* SplineComp = NewObject<USplineComponent>(RoadActor);
		if (!SplineComp) continue;

		SplineComp->SetupAttachment(Root);
		SplineComp->RegisterComponent();
		RoadActor->AddInstanceComponent(SplineComp);

		// Add spline points from centerline (stored in meters, converted to cm)
		for (const FVector2D& P : R.Centerline)
		{
			const FVector LocalPoint(P.X * 100.f, P.Y * 100.f, RoadZOffsetCm);
			SplineComp->AddSplinePoint(LocalPoint, ESplineCoordinateSpace::Local, false);
		}
		SplineComp->UpdateSpline();

		// Create spline mesh segments between spline points
		UStaticMesh* MeshToUse = RoadMesh ? RoadMesh : CubeMesh;
		if (MeshToUse)
		{
			const float WidthCm = FMath::Max(10.f, R.WidthMeters * 100.f);
			const float ThicknessCm = FMath::Max(1.f, RoadThicknessMeters * 100.f);

			// -1 as splines work in pairs
			for (int32 i = 0; i < SplineComp->GetNumberOfSplinePoints() - 1; ++i)
			{
				USplineMeshComponent* SplineMesh = NewObject<USplineMeshComponent>(RoadActor);
				if (!SplineMesh) continue;

				SplineMesh->SetStaticMesh(MeshToUse);
				SplineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				SplineMesh->SetupAttachment(SplineComp);

				FVector StartPos, StartTangent, EndPos, EndTangent;
				SplineComp->GetLocationAndTangentAtSplinePoint(i, StartPos, StartTangent, ESplineCoordinateSpace::Local);
				SplineComp->GetLocationAndTangentAtSplinePoint(i + 1, EndPos, EndTangent, ESplineCoordinateSpace::Local);

				SplineMesh->SetStartAndEnd(StartPos, StartTangent, EndPos, EndTangent);

				// Cube mesh defaults to 100cm in X/Y/Z, so:
				// X follows the spline, Y is width, Z is thickness
				SplineMesh->SetStartScale(FVector2D(WidthCm / 100.f, ThicknessCm / 100.f));
				SplineMesh->SetEndScale(FVector2D(WidthCm / 100.f, ThicknessCm / 100.f));

				SplineMesh->RegisterComponent();
				RoadActor->AddInstanceComponent(SplineMesh);
			}
		}

		// Metadata
		UFeatureMetadataComponent* Meta = NewObject<UFeatureMetadataComponent>(RoadActor);
		Meta->SourceId = R.SourceId;
		Meta->Tags = R.Tags;
		Meta->FeatureType = EFeatureType::Road;
		Meta->RegisterComponent();
		Meta->BoundsMinMeters = Min;
		Meta->BoundsMaxMeters = Max;
		RoadActor->AddInstanceComponent(Meta);

		// Appropriately name the actor
		const FString RoadLabel = GetFeatureDisplayName(
			R.Tags,
			TEXT("Road"),
			R.SourceId
		);

		RoadActor->SetActorLabel(RoadLabel);

		SpawnedActors.Add(RoadActor);

		// Chunk section
		AddActorToChunks(RoadActor, Min, Max);

		// Starts hidden; Tick reveals relevant chunks
		RoadActor->SetActorHiddenInGame(true);
		RoadActor->SetActorEnableCollision(false);
	}
	BuildAvailableFilters();
}

// Converts cm location data to a chunk vector
static FIntPoint WorldToChunk(const FVector& WorldLocationCm, float ChunkSizeMeters)
{
	const float ChunkSizeCm = ChunkSizeMeters * 100.f;

	const int32 X = FMath::FloorToInt(WorldLocationCm.X / ChunkSizeCm);
	const int32 Y = FMath::FloorToInt(WorldLocationCm.Y / ChunkSizeCm);

	return FIntPoint(X, Y);
}

/*
* Add actors to chunk(s) based on their bounds
* Actors can be added to multiple chunks to avoid 'goofy' pop in
* An actor should not de-load if you are 1cm passed the boundary with
* the actor potentially still in view.
*/
void AWorldGenerator::AddActorToChunks(AActor* Actor, const FVector2D& MinMeters, const FVector2D& MaxMeters)
{
	const int32 MinX = FMath::FloorToInt(MinMeters.X / ChunkSizeMeters);
	const int32 MinY = FMath::FloorToInt(MinMeters.Y / ChunkSizeMeters);
	const int32 MaxX = FMath::FloorToInt(MaxMeters.X / ChunkSizeMeters);
	const int32 MaxY = FMath::FloorToInt(MaxMeters.Y / ChunkSizeMeters);

	for (int32 X = MinX; X <= MaxX; ++X)
	{
		for (int32 Y = MinY; Y <= MaxY; ++Y)
		{
			ChunkToActors.FindOrAdd(FIntPoint(X, Y)).Actors.Add(Actor);
		}
	}
}

// Defines the 'Tick' i.e. what happens every frame
void AWorldGenerator::Tick(float DeltaSeconds)
{
	if (!once)
	{
		UE_LOG(LogTemp, Warning, TEXT("Tick Running"));
	}
	once = true;
	// Ensures 'Tick' runs on all dependant classes
	Super::Tick(DeltaSeconds);

	// Get world/level related data
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("No world"));
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("No PC"));
		return;
	}

	APawn* Pawn = PC->GetPawn();
	if (!Pawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("No pawn"));
		return;
	}

	const FVector PlayerLocation = Pawn->GetActorLocation();
	const FIntPoint PlayerChunk = WorldToChunk(PlayerLocation, ChunkSizeMeters);

	if (PlayerChunk == CurrentPlayerChunk)
		return; // still in same chunk

	CurrentPlayerChunk = PlayerChunk;

	UE_LOG(LogTemp, Warning, TEXT("ChunkToActors.Num=%d LoadedChunks.Num=%d"), ChunkToActors.Num(), LoadedChunks.Num());
	UpdateLoadedChunks(PlayerChunk);
}

// Actually load/unload chunks by hiding or showing their actors
void AWorldGenerator::UpdateLoadedChunks(const FIntPoint& CenterChunk)
{
	TSet<FIntPoint> DesiredChunks;

	// Determine which chunks load based on LoadRadius around center chunk
	for (int32 dx = -LoadRadius; dx <= LoadRadius; ++dx)
	{
		for (int32 dy = -LoadRadius; dy <= LoadRadius; ++dy)
		{
			DesiredChunks.Add(FIntPoint(CenterChunk.X + dx, CenterChunk.Y + dy));
		}
	}

	// Initially; hide actors in chunks no longer needed
	for (const FIntPoint& Chunk : LoadedChunks)
	{
		if (DesiredChunks.Contains(Chunk))
			continue;

		if (const FChunkActorList* ActorList = ChunkToActors.Find(Chunk))
		{
			for (AActor* A : ActorList->Actors)
			{
				if (IsValid(A))
				{
					A->SetActorHiddenInGame(true);
					A->SetActorEnableCollision(false);
				}
			}
		}
	}

	// Then; for all desired chunks, do filter visibility
	for (const FIntPoint& Chunk : DesiredChunks)
	{
		if (const FChunkActorList* ActorList = ChunkToActors.Find(Chunk))
		{
			for (AActor* A : ActorList->Actors)
			{
				if (IsValid(A))
				{
					const bool bMatchesFilter = ActorMatchesActiveFilter(A);
					A->SetActorHiddenInGame(!bMatchesFilter);
					A->SetActorEnableCollision(bMatchesFilter);
				}
			}
		}
	}

	LoadedChunks = MoveTemp(DesiredChunks);
}



// Actually builds the chunks during the "Play" session
void AWorldGenerator::BeginPlay()
{
	Super::BeginPlay();

	ChunkToActors.Empty();
	LoadedChunks.Empty();
	CurrentPlayerChunk = FIntPoint(INT32_MAX, INT32_MAX);

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		if (!IsValid(A)) continue;

		UFeatureMetadataComponent* Meta = A->FindComponentByClass<UFeatureMetadataComponent>();
		if (!Meta) continue; // only our generated actors

		AddActorToChunks(A, Meta->BoundsMinMeters, Meta->BoundsMaxMeters);

		A->SetActorHiddenInGame(true);
		A->SetActorEnableCollision(false);
	}
}

// Gets filters from genned features
void AWorldGenerator::BuildAvailableFilters()
{
	AvailableFilters.Empty();

	for (AActor* A : SpawnedActors)
	{
		if (!IsValid(A)) continue;

		UFeatureMetadataComponent* Meta = A->FindComponentByClass<UFeatureMetadataComponent>();
		if (!Meta) continue;

		for (const TPair<FString, FString>& Pair : Meta->Tags)
		{
			FTagValueList& Entry = AvailableFilters.FindOrAdd(Pair.Key);

			if (!Entry.Values.Contains(Pair.Value))
			{
				Entry.Values.Add(Pair.Value);
			}

		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Built %d available filter keys"), AvailableFilters.Num());
}

// Helper method to test if actor matches filter
bool AWorldGenerator::ActorMatchesActiveFilter(AActor* Actor) const
{
	if (!IsValid(Actor))
		return false;

	if (ActiveFilterKey.IsEmpty())
		return true;

	const UFeatureMetadataComponent* Meta = Actor->FindComponentByClass<UFeatureMetadataComponent>();
	if (!Meta)
		return false;

	const FString* FoundValue = Meta->Tags.Find(ActiveFilterKey);
	if (!FoundValue)
		return false;

	if (ActiveFilterValue.IsEmpty())
		return true; // key exists, value not specified

	return (*FoundValue == ActiveFilterValue);
}


// The filter button
void AWorldGenerator::ApplyFilter()
{
	for (AActor* A : SpawnedActors)
	{
		if (!IsValid(A)) continue;

		const bool bMatches = ActorMatchesActiveFilter(A);

		// Filter only controls visibility
		// DOES NOT FORCE VISIBILITY OVER CHUNK LOADING
		if (!bMatches)
		{
			A->SetActorHiddenInGame(true);
			A->SetActorEnableCollision(false);
		}
	}

	// Run the chunk visibility logic again so matching actors in loaded chunks reappear
	UpdateLoadedChunks(CurrentPlayerChunk);

	UE_LOG(LogTemp, Warning, TEXT("Applied filter: %s = %s"),
		*ActiveFilterKey,
		*ActiveFilterValue);
}

// Clear the filter
void AWorldGenerator::ClearFilter()
{
	ActiveFilterKey.Empty();
	ActiveFilterValue.Empty();

	// Let chunk system decide visibility again
	UpdateLoadedChunks(CurrentPlayerChunk);

	UE_LOG(LogTemp, Warning, TEXT("Cleared active filter"));
}

// Helper to test queue matches
bool AWorldGenerator::ActorMatchesQueue(AActor* Actor) const
{
	if (!IsValid(Actor))
		return false;

	if (QueueTagKey.IsEmpty())
		return false;

	const UFeatureMetadataComponent* Meta = Actor->FindComponentByClass<UFeatureMetadataComponent>();
	if (!Meta)
		return false;

	const FString* FoundValue = Meta->Tags.Find(QueueTagKey);
	if (!FoundValue)
		return false;

	if (QueueTagValue.IsEmpty())
		return true; // key exists but no value given

	return (*FoundValue == QueueTagValue);
}

// Replaces materials with a colourful version to give highlight effect
void AWorldGenerator::SetActorHighlighted(AActor* Actor, bool bHighlighted)
{
	if (!IsValid(Actor))
		return;

	TArray<UMeshComponent*> MeshComponents;
	Actor->GetComponents<UMeshComponent>(MeshComponents);

	for (UMeshComponent* MeshComp : MeshComponents)
	{
		if (!MeshComp)
			continue;

		if (bHighlighted)
		{
			// Cache original materials once
			if (!OriginalMaterials.Contains(MeshComp))
			{
				TArray<TObjectPtr<UMaterialInterface>> Cached;
				const int32 NumMats = MeshComp->GetNumMaterials();

				for (int32 i = 0; i < NumMats; ++i)
				{
					Cached.Add(MeshComp->GetMaterial(i));
				}

				OriginalMaterials.Add(MeshComp, Cached);
			}

			// Apply highlight material to all slots
			if (HighlightMaterial)
			{
				const int32 NumMats = MeshComp->GetNumMaterials();
				for (int32 i = 0; i < NumMats; ++i)
				{
					MeshComp->SetMaterial(i, HighlightMaterial);
				}
			}
		}
		else
		{
			// Restore original materials
			if (TArray<TObjectPtr<UMaterialInterface>>* Cached = OriginalMaterials.Find(MeshComp))
			{
				for (int32 i = 0; i < Cached->Num(); ++i)
				{
					MeshComp->SetMaterial(i, (*Cached)[i]);
				}
			}
		}
	}
}



// Applying the highlight itself
void AWorldGenerator::ApplyQueueHighlight()
{
	ClearQueueHighlight();

	for (AActor* A : SpawnedActors)
	{
		if (!IsValid(A))
			continue;

		if (!ActorMatchesQueue(A))
			continue;

		QueuedActors.Add(A);
		SetActorHighlighted(A, true);
	}

	UE_LOG(LogTemp, Warning, TEXT("Applied queue highlight: %s = %s (%d actors)"),
		*QueueTagKey,
		*QueueTagValue,
		QueuedActors.Num());
}

// Clears the highlight effect
void AWorldGenerator::ClearQueueHighlight()
{
	for (AActor* A : QueuedActors)
	{
		if (IsValid(A))
		{
			SetActorHighlighted(A, false);
		}
	}

	QueuedActors.Empty();

	UE_LOG(LogTemp, Warning, TEXT("Cleared queue highlight"));
}

// Helps convert actual world coords into unreal space. Makes it so parsed objects dont spawn millions of cm away
static FVector2D LatLonToProjectedMeters(double Latitude, double Longitude)
{
	constexpr double EarthRadius = 6378137.0;

	const double LatRad = Latitude * PI / 180.0;
	const double LonRad = Longitude * PI / 180.0;

	const double X = LonRad * EarthRadius;
	const double Y = LatRad * EarthRadius;

	return FVector2D(X, Y);
}

// Parses, and builds features for given OSM data file
void AWorldGenerator::ParseOSM()
{
	TMap<int64, FOSMNode> Nodes;
	TArray<FOSMWay> Ways;
	FString Error;

	const bool bSucc = UOSMParser::ParseOSMFile(FilePath, Nodes, Ways, Error);

	if (!bSucc)
	{
		UE_LOG(LogTemp, Error, TEXT("Unable to parse file: %s"), *Error);
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Parsed successfully: %d Nodes, %d Ways"), Nodes.Num(), Ways.Num());

	if (Nodes.Num() > 0)
	{
		double MinLat = TNumericLimits<double>::Max();
		double MaxLat = TNumericLimits<double>::Lowest();
		double MinLon = TNumericLimits<double>::Max();
		double MaxLon = TNumericLimits<double>::Lowest();

		for (const TPair<int64, FOSMNode>& Pair : Nodes)
		{
			const FOSMNode& Node = Pair.Value;
			MinLat = FMath::Min(MinLat, Node.Latitude);
			MaxLat = FMath::Max(MaxLat, Node.Latitude);
			MinLon = FMath::Min(MinLon, Node.Longitude);
			MaxLon = FMath::Max(MaxLon, Node.Longitude);
		}

		const double CenterLat = (MinLat + MaxLat) * 0.5;
		const double CenterLon = (MinLon + MaxLon) * 0.5;

		const FVector2D OriginOffset = LatLonToProjectedMeters(CenterLat, CenterLon);
		UGeoProjection::Init(OriginOffset);

		UE_LOG(LogTemp, Warning, TEXT("Set map origin offset to %s"), *OriginOffset.ToString());
	}

	ParsedBuildings.Empty();
	ParsedRoads.Empty();

	UFeatureBuilder::BuildFeatures(Nodes, Ways, ParsedBuildings, ParsedRoads);

	UE_LOG(LogTemp, Warning, TEXT("Built features: %d Buildings, %d Roads"),
		ParsedBuildings.Num(),
		ParsedRoads.Num());
}

// Variants of the mock generation stuff for the real data
void AWorldGenerator::ClearGenerated()
{
	OriginalMaterials.Empty();

	for (AActor* A : SpawnedActors)
	{
		if (IsValid(A))
		{
			A->Destroy();
		}
	}
	SpawnedActors.Empty();

	ChunkToActors.Empty();
	LoadedChunks.Empty();
	CurrentPlayerChunk = FIntPoint(INT32_MAX, INT32_MAX);

	FlushPersistentDebugLines(GetWorld());

	UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: Cleared parsed generated actors"));
}

void AWorldGenerator::Generate()
{
	UE_LOG(LogTemp, Warning, TEXT("WorldGenerator::Generate called"));

	if (ParsedBuildings.Num() == 0 && ParsedRoads.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: No parsed features available. Run ParseOSM first."));
		return;
	}

	ClearGenerated();

	if (!CubeMesh)
	{
		UE_LOG(LogTemp, Error, TEXT("WorldGenerator: Cube mesh not loaded"));
		return;
	}

	// Building generation from parsed data
	for (const FBuildingFeature& B : ParsedBuildings)
	{
		if (B.Footprint.Num() < 4)
		{
			UE_LOG(LogTemp, Warning, TEXT("Skipping building %lld: invalid footprint"), B.SourceId);
			continue;
		}

		const FVector2D Centre = GetAnchorCentre2D(B.Footprint);

		FVector2D Min, Max;
		GetFootprintScale2D(B.Footprint, Min, Max);

		const float WidthM = FMath::Max(0.5f, Max.X - Min.X);
		const float DepthM = FMath::Max(0.5f, Max.Y - Min.Y);
		const float HeightM = FMath::Max(0.5f, B.HeightMeters);

		const FVector SpawnLocationCm(Centre.X * 100.f, Centre.Y * 100.f, (HeightM * 100.f) * 0.5f);

		AActor* BuildingActor = GetWorld()->SpawnActor<AActor>(
			AActor::StaticClass(),
			FVector::ZeroVector,
			FRotator::ZeroRotator
		);
		if (!BuildingActor) continue;

		UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(BuildingActor);
		if (!MeshComp) continue;

		UStaticMesh* MeshToUse = BuildingMesh ? BuildingMesh : CubeMesh;
		if (!MeshToUse) continue;

		MeshComp->SetStaticMesh(MeshToUse);
		BuildingActor->SetRootComponent(MeshComp);
		MeshComp->RegisterComponent();
		BuildingActor->AddInstanceComponent(MeshComp);

		BuildingActor->SetActorLocation(SpawnLocationCm);

		const FVector Scale(
			(WidthM * 100.f) / 100.f,
			(DepthM * 100.f) / 100.f,
			(HeightM * 100.f) / 100.f
		);
		MeshComp->SetWorldScale3D(Scale);

		UFeatureMetadataComponent* Meta = NewObject<UFeatureMetadataComponent>(BuildingActor);
		Meta->SourceId = B.SourceId;
		Meta->Tags = B.Tags;
		Meta->FeatureType = EFeatureType::Building;
		Meta->BoundsMinMeters = Min;
		Meta->BoundsMaxMeters = Max;
		Meta->RegisterComponent();
		BuildingActor->AddInstanceComponent(Meta);

		const FString BuildingLabel = GetFeatureDisplayName(
			B.Tags,
			TEXT("Building"),
			B.SourceId
		);
		BuildingActor->SetActorLabel(BuildingLabel);

		SpawnedActors.Add(BuildingActor);
		AddActorToChunks(BuildingActor, Min, Max);
		BuildingActor->SetActorHiddenInGame(true);
		BuildingActor->SetActorEnableCollision(false);
	}

	// Road generation from parsed data
	for (const FRoadFeature& R : ParsedRoads)
	{
		if (R.Centerline.Num() < 2)
			continue;

		FVector2D Min(FLT_MAX, FLT_MAX);
		FVector2D Max(-FLT_MAX, -FLT_MAX);

		for (const FVector2D& P : R.Centerline)
		{
			Min.X = FMath::Min(Min.X, P.X);
			Min.Y = FMath::Min(Min.Y, P.Y);
			Max.X = FMath::Max(Max.X, P.X);
			Max.Y = FMath::Max(Max.Y, P.Y);
		}

		if (bDrawRoadDebug)
		{
			for (int32 i = 0; i < R.Centerline.Num() - 1; ++i)
			{
				const FVector A(R.Centerline[i].X * 100.f, R.Centerline[i].Y * 100.f, 10.f);
				const FVector B(R.Centerline[i + 1].X * 100.f, R.Centerline[i + 1].Y * 100.f, 10.f);

				DrawDebugLine(GetWorld(), A, B, FColor::Green, true, 0.f, 0, 8.f);
			}
		}

		AActor* RoadActor = GetWorld()->SpawnActor<AActor>(
			AActor::StaticClass(),
			FVector::ZeroVector,
			FRotator::ZeroRotator
		);
		if (!RoadActor) continue;

		USceneComponent* Root = NewObject<USceneComponent>(RoadActor);
		RoadActor->SetRootComponent(Root);
		Root->RegisterComponent();
		RoadActor->AddInstanceComponent(Root);

		RoadActor->SetActorLocation(FVector::ZeroVector);

		USplineComponent* SplineComp = NewObject<USplineComponent>(RoadActor);
		if (!SplineComp) continue;

		SplineComp->SetupAttachment(Root);
		SplineComp->RegisterComponent();
		RoadActor->AddInstanceComponent(SplineComp);

		for (const FVector2D& P : R.Centerline)
		{
			const FVector LocalPoint(P.X * 100.f, P.Y * 100.f, RoadZOffsetCm);
			SplineComp->AddSplinePoint(LocalPoint, ESplineCoordinateSpace::Local, false);
		}
		SplineComp->UpdateSpline();

		UStaticMesh* MeshToUse = RoadMesh ? RoadMesh : CubeMesh;
		if (MeshToUse)
		{
			const float WidthCm = FMath::Max(10.f, R.WidthMeters * 100.f);
			const float ThicknessCm = FMath::Max(1.f, RoadThicknessMeters * 100.f);

			for (int32 i = 0; i < SplineComp->GetNumberOfSplinePoints() - 1; ++i)
			{
				USplineMeshComponent* SplineMesh = NewObject<USplineMeshComponent>(RoadActor);
				if (!SplineMesh) continue;

				SplineMesh->SetStaticMesh(MeshToUse);
				SplineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				SplineMesh->SetupAttachment(SplineComp);

				FVector StartPos, StartTangent, EndPos, EndTangent;
				SplineComp->GetLocationAndTangentAtSplinePoint(i, StartPos, StartTangent, ESplineCoordinateSpace::Local);
				SplineComp->GetLocationAndTangentAtSplinePoint(i + 1, EndPos, EndTangent, ESplineCoordinateSpace::Local);

				SplineMesh->SetStartAndEnd(StartPos, StartTangent, EndPos, EndTangent);
				SplineMesh->SetStartScale(FVector2D(WidthCm / 100.f, ThicknessCm / 100.f));
				SplineMesh->SetEndScale(FVector2D(WidthCm / 100.f, ThicknessCm / 100.f));

				SplineMesh->RegisterComponent();
				RoadActor->AddInstanceComponent(SplineMesh);
			}
		}

		UFeatureMetadataComponent* Meta = NewObject<UFeatureMetadataComponent>(RoadActor);
		Meta->SourceId = R.SourceId;
		Meta->Tags = R.Tags;
		Meta->FeatureType = EFeatureType::Road;
		Meta->BoundsMinMeters = Min;
		Meta->BoundsMaxMeters = Max;
		Meta->RegisterComponent();
		RoadActor->AddInstanceComponent(Meta);

		const FString RoadLabel = GetFeatureDisplayName(
			R.Tags,
			TEXT("Road"),
			R.SourceId
		);
		RoadActor->SetActorLabel(RoadLabel);

		SpawnedActors.Add(RoadActor);
		AddActorToChunks(RoadActor, Min, Max);
		RoadActor->SetActorHiddenInGame(true);
		RoadActor->SetActorEnableCollision(false);
	}

	BuildAvailableFilters();
}














