#pragma once /*Header file only included once per compilation*/

#include "CoreMinimal.h" /*Given by unreal; defines core types and unreal containers*/

/**
 * A parsed building feature set for generation.
 */
struct FBuildingFeature
{
    int64 SourceId;
    TArray<FVector2D> Footprint; // shifted Unreal footprint
    float HeightMeters;
    TMap<FString, FString> Tags;
    TArray<FVector2D> GeoFootprint; // Raw LiDAR footprint
};

/**
 * A parsed road feature ready for generation.
 */
struct FRoadFeature
{
    int64 SourceId;
    TArray<FVector2D> Centerline;
    float WidthMeters;
    TMap<FString, FString> Tags;
};
