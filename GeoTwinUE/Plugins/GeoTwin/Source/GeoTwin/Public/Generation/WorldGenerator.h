#pragma once /*Header file only included once per compilation*/

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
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
UCLASS()
class GEOTWIN_API AWorldGenerator : public AActor
{
    GENERATED_BODY()

public:
    AWorldGenerator();

    /** Temporary hook for testing generation flow. */
    UFUNCTION(CallInEditor, Category = "World Generation")
    void Generate();

    UFUNCTION(CallInEditor, Category = "World Generation")
    void ClearGenerated();

    UPROPERTY(Transient)
    TArray<TObjectPtr<AActor>> SpawnedActors;

    // Mesh assets used for building generation.
    // CubeMesh is a constructor set fallback.
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> CubeMesh;

    // BuildingMesh can be overridden instance specific in the editor.
    UPROPERTY(EditAnywhere, Category = "World Generation")
    TObjectPtr<UStaticMesh> BuildingMesh;
};
