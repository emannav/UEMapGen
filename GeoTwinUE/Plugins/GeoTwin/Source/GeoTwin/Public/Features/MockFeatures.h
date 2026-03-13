#pragma once

#include "CoreMinimal.h"
#include "Features/FeatureTypes.h"

/**
 * All XY coords are defined in meters. Are in a local space around (0,0)
 *
 * Side Note:
 *      - Building footprints are CLOSED polygons (last point == first point).
 *      - Roads are polylines (not closed).
 */
struct FMockFeatures
{
    /** Fills OutBuildings/OutRoads with mock features*/
    static void BuildMockFeatureSet(TArray<FBuildingFeature>& OutBuildings, TArray<FRoadFeature>& OutRoads, int32 ChosenAmounts, float SpawnRangeMeters);

    /** Returns only buildings. For convinience. */
    static TArray<FBuildingFeature> BuildMockBuildings(int32 ChosenAmounts, float SpawnRangeMeters);

    /** Returns only roads. For convinience. */
    static TArray<FRoadFeature> BuildMockRoads();
};