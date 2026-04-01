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
#include "ProceduralMeshComponent.h"
#include "LiDAR/LiDARReader.h"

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

// Converts cm location data to a chunk vector
static FIntPoint WorldToChunk(const FVector& WorldLocationCm, float ChunkSizeMeters)
{
	const float ChunkSizeCm = ChunkSizeMeters * 100.f;

	const int32 X = FMath::FloorToInt(WorldLocationCm.X / ChunkSizeCm);
	const int32 Y = FMath::FloorToInt(WorldLocationCm.Y / ChunkSizeCm);

	return FIntPoint(X, Y);
}

// Helper to get individual building centroids (gets location data)
static FVector2D GetFeatureCentroid2D(const TArray<FVector2D>& Points)
{
	if (Points.Num() == 0)
	{
		return FVector2D::ZeroVector;
	}

	const int32 Count = Points.Num();
	const int32 End = (Count > 1 && Points[0] == Points[Count - 1]) ? (Count - 1) : Count;

	if (End <= 0)
	{
		return FVector2D::ZeroVector;
	}

	FVector2D Sum(0.0f, 0.0f);
	for (int32 i = 0; i < End; ++i)
	{
		Sum += Points[i];
	}

	return Sum / float(End);
}

// Applies a shift to the points of features; merely for presentation
static void ShiftPoints(TArray<FVector2D>& Points, const FVector2D& Delta)
{
	for (FVector2D& P : Points)
	{
		P += Delta;
	}
}

// The full method to recenter features to a more appropriate position in the Unreal world
// Recenters based around the player's x and y coords
static void RecenterLocalFeaturesForSpawn(
	TArray<FBuildingFeature>& Buildings,
	TArray<FRoadFeature>& Roads,
	float MaxNearestDistanceMeters,
	const FVector2D& TargetCenterMeters)
{
	if (Buildings.Num() == 0)
	{
		return;
	}

	int32 NearestBuildingIndex = INDEX_NONE;
	float NearestDistance = TNumericLimits<float>::Max();
	FVector2D NearestCentroid = FVector2D::ZeroVector;

	for (int32 i = 0; i < Buildings.Num(); ++i)
	{
		if (Buildings[i].Footprint.Num() < 3)
		{
			continue;
		}

		const FVector2D Centroid = GetFeatureCentroid2D(Buildings[i].Footprint);
		const float Dist = Centroid.Size();

		if (Dist < NearestDistance)
		{
			NearestDistance = Dist;
			NearestBuildingIndex = i;
			NearestCentroid = Centroid;
		}
	}

	if (NearestBuildingIndex == INDEX_NONE)
	{
		return;
	}

	// Already close enough
	if (NearestDistance <= MaxNearestDistanceMeters)
	{
		return;
	}

	FVector2D DesiredPosition = TargetCenterMeters;

	// Keep direction and reduce the radius to MaxNearestDistanceMeters
	const FVector2D Dir = (NearestCentroid - TargetCenterMeters).GetSafeNormal();
	if (!Dir.IsNearlyZero())
	{
		DesiredPosition = TargetCenterMeters + (Dir * MaxNearestDistanceMeters);
	}

	const FVector2D Delta = DesiredPosition - NearestCentroid;

	for (FBuildingFeature& B : Buildings)
	{
		ShiftPoints(B.Footprint, Delta);
	}

	for (FRoadFeature& R : Roads)
	{
		ShiftPoints(R.Centerline, Delta);
	}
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

// Parses, and builds features for given OSM data file
void AWorldGenerator::ParseOSM()
{
	UE_LOG(LogTemp, Warning, TEXT("Parsing"));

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

		// Calculates origin offset based on UTM
		FVector2D OriginOffset;
		if (UGeoProjection::ProjectLatLonUnshifted(CenterLat, CenterLon, OriginOffset))
		{
			UGeoProjection::Init(OriginOffset);
			UE_LOG(LogTemp, Warning, TEXT("Set map origin offset to %s"), *OriginOffset.ToString());
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to compute projected map origin"));
		}

		UE_LOG(LogTemp, Warning, TEXT("Set map origin offset to %s"), *OriginOffset.ToString());
	}

	ParsedBuildings.Empty();
	ParsedRoads.Empty();

	UFeatureBuilder::BuildFeatures(Nodes, Ways, ParsedBuildings, ParsedRoads);
	// Recenter features - sets nearest building to a max distance of 50.0f
	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* PC = World->GetFirstPlayerController();
		if (PC)
		{
			APawn* Pawn = PC->GetPawn();
			if (Pawn)
			{
				const FVector PlayerLoc = Pawn->GetActorLocation();
				const FVector2D PlayerMeters(PlayerLoc.X / 100.f, PlayerLoc.Y / 100.f);

				RecenterLocalFeaturesForSpawn(
					ParsedBuildings,
					ParsedRoads,
					50.0f,
					PlayerMeters
				);
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Built features: %d Buildings, %d Roads"),
		ParsedBuildings.Num(),
		ParsedRoads.Num());

	UE_LOG(LogTemp, Error, TEXT("DEBUG: after BuildFeatures"));
	UE_LOG(LogTemp, Error, TEXT("DEBUG: ParsedBuildings = %d"), ParsedBuildings.Num());

	if (ParsedBuildings.Num() > 0)
	{
		const FBuildingFeature& FirstBuilding = ParsedBuildings[0];

		UE_LOG(LogTemp, Error, TEXT("DEBUG: Footprint count = %d"), FirstBuilding.Footprint.Num());
		UE_LOG(LogTemp, Error, TEXT("DEBUG: GeoFootprint count = %d"), FirstBuilding.GeoFootprint.Num());

		if (FirstBuilding.Footprint.Num() > 0)
		{
			UE_LOG(LogTemp, Error, TEXT("DEBUG Local: %s"), *FirstBuilding.Footprint[0].ToString());
		}

		if (FirstBuilding.GeoFootprint.Num() > 0)
		{
			UE_LOG(LogTemp, Error, TEXT("DEBUG Geo: %s"), *FirstBuilding.GeoFootprint[0].ToString());
		}
	}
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

// Splits generation based on parsed file
void AWorldGenerator::Generate()
{
	UE_LOG(LogTemp, Warning, TEXT("WorldGenerator::Generate called"));

	ClearGenerated();

	if (!LiDAR && !DSMPath.IsEmpty() && !DTMPath.IsEmpty())
	{
		LiDAR = MakeUnique<FLiDARReader>();

		if (!LiDAR->Load(DSMPath, DTMPath))
		{
			UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: Failed to load LiDAR data; resorting to feature heights"));
			LiDAR.Reset();
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: LiDAR loaded successfully"));
		}
	}

	const bool bHasParsedFeatures = (ParsedBuildings.Num() > 0 || ParsedRoads.Num() > 0);

	if (bHasParsedFeatures)
	{
		UE_LOG(LogTemp, Warning, TEXT("Generating from parsed OSM features"));
		GenerateFromFeatures(ParsedBuildings, ParsedRoads);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("No parsed features found; generating mock features"));

		TArray<FBuildingFeature> MockBuildings;
		TArray<FRoadFeature> MockRoads;
		FMockFeatures::BuildMockFeatureSet(MockBuildings, MockRoads, ChosenAmounts, SpawnRangeMeters);

		GenerateFromFeatures(MockBuildings, MockRoads);
	}
}

/* 
* Uses the shoelace formula to get the signed area of a 2D polygon
* Sign indicates winding direction:
*	- positive = Counter clockwise
*	- negative = Clockwise
* Needed to determine correct triangle ordering for mesh generation
*/
static float GetSignedArea2D(const TArray<FVector2D>& Footprint, int32 End)
{
	float Area = 0.f;

	// Iterates through each edge of the polygon
	for (int32 i = 0; i < End; ++i)
	{
		// Wraps to the first point at the end to close the polygon
		const int32 Next = (i + 1) % End;

		// Shoelace formula
		Area += (Footprint[i].X * Footprint[Next].Y) - (Footprint[Next].X * Footprint[i].Y);
	}

	// Final area is half of sum
	return Area * 0.5f;
}

static bool BuildExtrudedFootprintMesh(
	UProceduralMeshComponent* ProcMesh,
	const TArray<FVector2D>& Footprint,
	float HeightM)
{
	// Needs a valid target component
	if (!ProcMesh)
	{
		return false;
	}

	// Footprint MUST have enough points to form a closed polygon
	const int32 Count = Footprint.Num();
	if (Count < 4)
	{
		return false;
	}

	// Ignore final point if footprint closed by a duplicate first point
	const int32 End = (Footprint[0] == Footprint[Count - 1]) ? (Count - 1) : Count;
	if (End < 3)
	{
		return false;
	}

	const float HeightCm = HeightM * 100.f;

	// Top vertices are stored after all bottom vertices
	const int32 TopOffset = End;

	// boolean is counter clock wise - determines winding direction
	const bool bIsCCW = GetSignedArea2D(Footprint, End) > 0.f;

	// Mesh components required for ProceduralMeshComponent
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FProcMeshTangent> Tangents;
	TArray<FColor> Colors;

	// Reserves space for bottom & top polygon vertices
	Vertices.Reserve(End * 2);

	// Bottom vertices
	for (int32 i = 0; i < End; ++i)
	{
		// Creates footprint at ground level z = 0
		Vertices.Add(FVector(Footprint[i].X * 100.f, Footprint[i].Y * 100.f, 0.f));
	}

	// Top vertices
	for (int32 i = 0; i < End; ++i)
	{
		// Duplicates footprint verticality at building height
		Vertices.Add(FVector(Footprint[i].X * 100.f, Footprint[i].Y * 100.f, HeightCm));
	}

	// Bottom face
	// Builds floor via triangles at vertex 0
	for (int32 i = 1; i < End - 1; ++i)
	{
		if (bIsCCW)
		{
			// Reverses order so foor flaces the correct direction
			Triangles.Add(0);
			Triangles.Add(i + 1);
			Triangles.Add(i);
		}
		else
		{
			Triangles.Add(0);
			Triangles.Add(i);
			Triangles.Add(i + 1);
		}
	}

	// Top face
	// Builds roof via a second triangle
	for (int32 i = 1; i < End - 1; ++i)
	{
		if (bIsCCW)
		{
			Triangles.Add(TopOffset);
			Triangles.Add(TopOffset + i + 1);
			Triangles.Add(TopOffset + i);
		}
		else
		{
			Triangles.Add(TopOffset);
			Triangles.Add(TopOffset + i);
			Triangles.Add(TopOffset + i + 1);
		}
	}

	// Walls
	// For each footprint edge, create a quad bottom/top vertices
	// Each quad is split into two triangles
	for (int32 i = 0; i < End; ++i)
	{
		const int32 Next = (i + 1) % End;

		const int32 BottomA = i;
		const int32 BottomB = Next;
		const int32 TopA = TopOffset + i;
		const int32 TopB = TopOffset + Next;

		if (bIsCCW)
		{
			Triangles.Add(BottomA);
			Triangles.Add(TopA);
			Triangles.Add(TopB);

			Triangles.Add(BottomA);
			Triangles.Add(TopB);
			Triangles.Add(BottomB);
		}
		else
		{
			Triangles.Add(BottomA);
			Triangles.Add(TopB);
			Triangles.Add(TopA);

			Triangles.Add(BottomA);
			Triangles.Add(BottomB);
			Triangles.Add(TopB);
		}
	}

	// Remaining mesh buffers filled with default values
	Normals.Init(FVector::ZeroVector, Vertices.Num());
	UVs.Init(FVector2D::ZeroVector, Vertices.Num());
	Colors.Init(FColor::White, Vertices.Num());
	Tangents.Init(FProcMeshTangent(1.f, 0.f, 0.f), Vertices.Num());

	// Pushes mesh data to Unreal and enables collision
	ProcMesh->CreateMeshSection(
		0,
		Vertices,
		Triangles,
		Normals,
		UVs,
		Colors,
		Tangents,
		true
	);

	return true;
}

// Streamlined generation for test/real features
void AWorldGenerator::GenerateFromFeatures(
	const TArray<FBuildingFeature>& Buildings,
	const TArray<FRoadFeature>& Roads)
{
	// Clear chunk state before rebuilding
	ChunkToActors.Empty();
	LoadedChunks.Empty();
	CurrentPlayerChunk = FIntPoint(INT32_MAX, INT32_MAX);

	// Fallback mesh (currently for roads if no mesh assigned)
	if (!CubeMesh)
	{
		UE_LOG(LogTemp, Error, TEXT("WorldGenerator: Cube mesh not loaded"));
		return;
	}

	// Building generation
	for (const FBuildingFeature& B : Buildings)
	{
		// Validate footprint (needs to be at least a triangle + a closing point)
		if (B.Footprint.Num() < 4)
		{
			UE_LOG(LogTemp, Warning, TEXT("Skipping building %lld: invalid footprint"), B.SourceId);
			continue;
		}

		// Get axis aligned bounds (needed for the chunk system)
		FVector2D Min, Max;
		GetFootprintScale2D(B.Footprint, Min, Max);

		// Check for possible LiDAR heights
		float HeightM = B.HeightMeters;

		if (LiDAR && B.GeoFootprint.Num() > 0)
		{
			const FVector2D& SamplePoint = B.GeoFootprint[0];

			float LiDARHeight = 0.0f;
			if (LiDAR->GetHeightAtProjectedCoordinate(SamplePoint.X, SamplePoint.Y, LiDARHeight))
			{
				HeightM = LiDARHeight;
			}
		}

		// Spawns a new actor at origin (transform applied through mesh data)
		AActor* BuildingActor = GetWorld()->SpawnActor<AActor>(
			AActor::StaticClass(),
			FVector::ZeroVector,
			FRotator::ZeroRotator
		);

		if (!BuildingActor)
		{
			continue;
		}

		// Assigns a procedural mesh component - needed for custom geometry
		UProceduralMeshComponent* ProcMesh = NewObject<UProceduralMeshComponent>(BuildingActor);
		if (!ProcMesh)
		{
			BuildingActor->Destroy();
			continue;
		}

		// Set as root so transform comes from mesh
		BuildingActor->SetRootComponent(ProcMesh);
		ProcMesh->RegisterComponent();
		BuildingActor->AddInstanceComponent(ProcMesh);

		// Builds the extruded mesh from footprint
		if (!BuildExtrudedFootprintMesh(ProcMesh, B.Footprint, HeightM))
		{
			BuildingActor->Destroy();
			continue;
		}

		// Attach metadata
		UFeatureMetadataComponent* Meta = NewObject<UFeatureMetadataComponent>(BuildingActor);
		if (Meta)
		{
			Meta->SourceId = B.SourceId;
			Meta->Tags = B.Tags;
			Meta->FeatureType = EFeatureType::Building;
			Meta->BoundsMinMeters = Min;
			Meta->BoundsMaxMeters = Max;
			Meta->RegisterComponent();
			BuildingActor->AddInstanceComponent(Meta);
		}

		// Assigns readable label - uses OSM tag if applicable
		const FString BuildingLabel = GetFeatureDisplayName(
			B.Tags,
			TEXT("Building"),
			B.SourceId
		);
		BuildingActor->SetActorLabel(BuildingLabel);

		SpawnedActors.Add(BuildingActor); // Tracks actor in an array
		AddActorToChunks(BuildingActor, Min, Max); // Adds actor to chunk system

		// Starts hidden - chunk system controls visibility thereafter
		BuildingActor->SetActorHiddenInGame(true);
		BuildingActor->SetActorEnableCollision(false);
	}

	// Road generation
	for (const FRoadFeature& R : Roads)
	{
		// NEEDS at least 2 points to be considered a valid road
		if (R.Centerline.Num() < 2)
		{
			continue;
		}

		// Get bounds for chunk assignment
		FVector2D Min(FLT_MAX, FLT_MAX);
		FVector2D Max(-FLT_MAX, -FLT_MAX);

		for (const FVector2D& P : R.Centerline)
		{
			Min.X = FMath::Min(Min.X, P.X);
			Min.Y = FMath::Min(Min.Y, P.Y);
			Max.X = FMath::Max(Max.X, P.X);
			Max.Y = FMath::Max(Max.Y, P.Y);
		}

		// Debug visualisation
		if (bDrawRoadDebug)
		{
			for (int32 i = 0; i < R.Centerline.Num() - 1; ++i)
			{
				const FVector A(R.Centerline[i].X * 100.f, R.Centerline[i].Y * 100.f, 10.f);
				const FVector B(R.Centerline[i + 1].X * 100.f, R.Centerline[i + 1].Y * 100.f, 10.f);

				DrawDebugLine(GetWorld(), A, B, FColor::Green, true, 0.f, 0, 8.f);
			}
		}

		// Spawns road actor
		AActor* RoadActor = GetWorld()->SpawnActor<AActor>(
			AActor::StaticClass(),
			FVector::ZeroVector,
			FRotator::ZeroRotator
		);
		if (!RoadActor)
		{
			continue;
		}

		// Root component needed for splines
		USceneComponent* Root = NewObject<USceneComponent>(RoadActor);
		if (!Root)
		{
			RoadActor->Destroy();
			continue;
		}

		RoadActor->SetRootComponent(Root);
		Root->RegisterComponent();
		RoadActor->AddInstanceComponent(Root);
		RoadActor->SetActorLocation(FVector::ZeroVector);

		// Spline component creation - represents road curves
		USplineComponent* SplineComp = NewObject<USplineComponent>(RoadActor);
		if (!SplineComp)
		{
			RoadActor->Destroy();
			continue;
		}

		SplineComp->SetupAttachment(Root);
		SplineComp->RegisterComponent();
		RoadActor->AddInstanceComponent(SplineComp);

		// Adds spline points from centerline data (converts meters to cm)
		for (const FVector2D& P : R.Centerline)
		{
			const FVector LocalPoint(P.X * 100.f, P.Y * 100.f, RoadZOffsetCm);
			SplineComp->AddSplinePoint(LocalPoint, ESplineCoordinateSpace::Local, false);
		}
		SplineComp->UpdateSpline();

		// Selects the mesh for spline rendering (failsafe is a cube mesh)
		UStaticMesh* MeshToUse = RoadMesh ? RoadMesh : CubeMesh;
		if (MeshToUse)
		{
			const float WidthCm = FMath::Max(10.f, R.WidthMeters * 100.f);
			const float ThicknessCm = FMath::Max(1.f, RoadThicknessMeters * 100.f);

			// Creates spline mesh segments between points
			for (int32 i = 0; i < SplineComp->GetNumberOfSplinePoints() - 1; ++i)
			{
				USplineMeshComponent* SplineMesh = NewObject<USplineMeshComponent>(RoadActor);
				if (!SplineMesh)
				{
					continue;
				}

				SplineMesh->SetStaticMesh(MeshToUse);
				SplineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				SplineMesh->SetupAttachment(SplineComp);

				FVector StartPos, StartTangent, EndPos, EndTangent;
				SplineComp->GetLocationAndTangentAtSplinePoint(i, StartPos, StartTangent, ESplineCoordinateSpace::Local);
				SplineComp->GetLocationAndTangentAtSplinePoint(i + 1, EndPos, EndTangent, ESplineCoordinateSpace::Local);

				SplineMesh->SetStartAndEnd(StartPos, StartTangent, EndPos, EndTangent);

				// Scales the mesh to match road width/thickness
				SplineMesh->SetStartScale(FVector2D(WidthCm / 100.f, ThicknessCm / 100.f));
				SplineMesh->SetEndScale(FVector2D(WidthCm / 100.f, ThicknessCm / 100.f));

				SplineMesh->RegisterComponent();
				RoadActor->AddInstanceComponent(SplineMesh);
			}
		}

		// Attach metadata
		UFeatureMetadataComponent* Meta = NewObject<UFeatureMetadataComponent>(RoadActor);
		if (Meta)
		{
			Meta->SourceId = R.SourceId;
			Meta->Tags = R.Tags;
			Meta->FeatureType = EFeatureType::Road;
			Meta->BoundsMinMeters = Min;
			Meta->BoundsMaxMeters = Max;
			Meta->RegisterComponent();
			RoadActor->AddInstanceComponent(Meta);
		}

		// Assign readable label
		const FString RoadLabel = GetFeatureDisplayName(
			R.Tags,
			TEXT("Road"),
			R.SourceId
		);
		RoadActor->SetActorLabel(RoadLabel);

		SpawnedActors.Add(RoadActor);
		AddActorToChunks(RoadActor, Min, Max);

		// Starts hidden; Tick reveals relevant chunks
		RoadActor->SetActorHiddenInGame(true);
		RoadActor->SetActorEnableCollision(false);
	}

	// Builds filter options for generated metadata tags
	BuildAvailableFilters();
	UpdateLoadedChunks(CurrentPlayerChunk);
}















