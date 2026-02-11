#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Features/FeatureType.h"
#include "FeatureMetadataComponent.generated.h"

/**
 * Attachable component to get consistent metadata for generated features.
 *
 * Provides a consistent interface for interaction/UI systems indepentent of
 * the method of creation/rendering.
 */
UCLASS(ClassGroup = (GeoTwin), meta = (BlueprintSpawnableComponent))
class GEOTWIN_API UFeatureMetadataComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    // Original source identifier (OSM way ID).
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Feature")
    int64 SourceId = -1;

    // Raw OSM tags for the feature
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Feature")
    TMap<FString, FString> Tags;

    // Semantic feature type (building, road, etc.).
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Feature")
    EFeatureType FeatureType = EFeatureType::Building;

    // Store feature bounds for re-use
    UPROPERTY(VisibleAnywhere, Category = "GeoTwin")
    FVector2D BoundsMinMeters;

    UPROPERTY(VisibleAnywhere, Category = "GeoTwin")
    FVector2D BoundsMaxMeters;
};
