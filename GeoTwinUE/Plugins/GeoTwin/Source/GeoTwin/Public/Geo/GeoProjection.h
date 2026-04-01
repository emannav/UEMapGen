#pragma once

#include "CoreMinimal.h"
#include "OSM/OSMTypes.h"

struct LatLon
{
    double Latitude;
    double Longitude;
};

class GEOTWIN_API UGeoProjection
{
public:
    static void Init(FVector2D Offset = FVector2D(0.0f, 0.0f));

    // Local / Unreal friendly shifted coordinates for Unreal spawning
    static TArray<FVector2D> Project(const TArray<int64>& NodeIds, const TMap<int64, FOSMNode>& Nodes);

    // Unshifted coordinates specifically for LiDAR
    static TArray<FVector2D> ProjectUnshifted(const TArray<int64>& NodeIds, const TMap<int64, FOSMNode>& Nodes);

    inline static void SetWorldOrigin(FVector2D Origin)
    {
        UGeoProjection::WORLD_ORIGIN_OFFSET = Origin;
    }

    // Method to calculate UTM world origins
    static bool ProjectLatLonUnshifted(double Latitude, double Longitude, FVector2D& OutProjection);

public:
    static FVector2D WORLD_ORIGIN_OFFSET;
};