#pragma once /*Header file only included once per compilation*/

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
// Needed for road splines
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
// Needed for highlight material effect
#include "Materials/MaterialInterface.h"

#include "Features/FeatureTypes.h"
#include "LiDAR/LiDARReader.h"

#include "WorldGenerator.generated.h"


/**
 * Entry point for world generation
 *
 * Will eventually command:
 *  - data ingestion
 *  - feature extraction
 *  - procedural generation
 *
 * For now, just a stable integration point.
 */
USTRUCT()
struct FChunkActorList
{
    GENERATED_BODY()

    UPROPERTY()
    TArray<AActor*> Actors;
};

// Workaround for nested containers in UPROPERTY
USTRUCT(BlueprintType)
struct FTagValueList
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere)
    TArray<FString> Values;
};

UCLASS()
class GEOTWIN_API AWorldGenerator : public AActor
{
    GENERATED_BODY()

public:
    AWorldGenerator();

    UPROPERTY(Transient)
    TArray<TObjectPtr<AActor>> SpawnedActors;

    // Mesh assets used for building generation.
    // CubeMesh is a constructor set fallback.
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> CubeMesh;

    // BuildingMesh can be overridden instance specific in the editor.
    UPROPERTY(EditAnywhere, Category = "World Generation")
    TObjectPtr<UStaticMesh> BuildingMesh;

    // Chunk properties
    UPROPERTY(EditAnywhere, Category = "Chunking")
    float ChunkSizeMeters = 100.f;

    UPROPERTY(EditAnywhere, Category = "Chunking")
    int32 LoadRadius = 1; // 1 = 3x3 chunks, 2 = 5x5, etc.

    // Chunk logging
    UPROPERTY(Transient)
    TMap<FIntPoint, FChunkActorList> ChunkToActors;

    UPROPERTY(Transient)
    TSet<FIntPoint> LoadedChunks;

    // Cached player chunk (used for comparisons i.e. to detect changes)
    UPROPERTY(Transient)
    FIntPoint CurrentPlayerChunk;

    // Self implemented Tick method - runs every frame
    virtual void Tick(float DeltaSeconds) override;

    // Chunk helper methods
    void AddActorToChunks(AActor* Actor, const FVector2D& MinMeters, const FVector2D& MaxMeters);
    void UpdateLoadedChunks(const FIntPoint& CenterChunk);

    bool once = false;

    // Rebuilds chunks during "Play" session
    virtual void BeginPlay() override;

    // Road properties (physical generation)
    UPROPERTY(EditAnywhere, Category = "World Generation")
    TObjectPtr<UStaticMesh> RoadMesh; // default can be Cube

    UPROPERTY(EditAnywhere, Category = "World Generation")
    float RoadThicknessMeters = 0.2f; // how �tall� the road is

    UPROPERTY(EditAnywhere, Category = "World Generation")
    float RoadZOffsetCm = 5.f; // lift slightly to avoid z-fighting

    // Flag for drawing debug lines (roads)
    UPROPERTY(EditAnywhere, Category = "Debug")
    bool bDrawRoadDebug = false;

    // Flag for amount of features to randomly generate; defaulted to 10
    UPROPERTY(EditAnywhere, Category = "World Generation")
    int32 ChosenAmounts = 10;

    // Flag for spawn range of features; defaulted to 500.f
    UPROPERTY(EditAnywhere, Category = "World Generation")
    float SpawnRangeMeters = 500.f;
    
    // Filtering

    // All discovered tags present in currently genned features.
    UPROPERTY(VisibleAnywhere, Category = "Filtering")
    TMap<FString, FTagValueList> AvailableFilters;

    // Active filter (empty key/value = no filter)
    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Filtering")
    FString ActiveFilterKey;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Filtering")
    FString ActiveFilterValue;

    UFUNCTION(CallInEditor, Category = "Filtering")
    void BuildAvailableFilters();

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Filtering")
    void ApplyFilter();

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Filtering")
    void ClearFilter();

    bool ActorMatchesActiveFilter(AActor* Actor) const;

    // Queueing

    UPROPERTY(EditAnywhere, Category = "Queue")
    FString QueueTagKey;

    UPROPERTY(EditAnywhere, Category = "Queue")
    FString QueueTagValue;

    UPROPERTY(Transient)
    TArray<TObjectPtr<AActor>> QueuedActors;

    UFUNCTION(CallInEditor, Category = "Queue")
    void ApplyQueueHighlight();

    UFUNCTION(CallInEditor, Category = "Queue")
    void ClearQueueHighlight();

    bool ActorMatchesQueue(AActor* Actor) const;

    void SetActorHighlighted(AActor* Actor, bool bHighlighted);

    UPROPERTY(EditAnywhere, Category = "Queue")
    TObjectPtr<UMaterialInterface> HighlightMaterial; // Changed approach to swap materials instead of post process highlight

    // Cache original materials to restore them later
    TMap<TObjectPtr<UMeshComponent>, TArray<TObjectPtr<UMaterialInterface>>> OriginalMaterials;

    UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Parse")
    FString FilePath;

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Parse")
    void ParseOSM();

    // Stores the true parse features (not test data anymore)
    TArray<FBuildingFeature> ParsedBuildings;
    TArray<FRoadFeature> ParsedRoads;

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "World Generation")
    void Generate();

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "World Generation")
    void ClearGenerated();

    void GenerateFromFeatures(const TArray<FBuildingFeature>& Buildings, const TArray<FRoadFeature>& Roads);

    // Stateful way to resample DTM and DSM files without 'bleeding' memory
    TUniquePtr<FLiDARReader> LiDAR;

    UPROPERTY(EditAnywhere, Category = "LiDAR")
    FString DSMPath;

    UPROPERTY(EditAnywhere, Category = "LiDAR")
    FString DTMPath;
};
