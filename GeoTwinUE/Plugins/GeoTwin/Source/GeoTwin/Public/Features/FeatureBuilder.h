#pragma once

#include "CoreMinimal.h"
#include "Features/FeatureTypes.h"
#include "OSM/OSMTypes.h"

class GEOTWIN_API UFeatureBuilder
{
public:
    static void BuildFeatures(
        const TMap<int64, FOSMNode>& Nodes,
        const TArray<FOSMWay>& Ways,
        TArray<FBuildingFeature>& Buildings,
        TArray<FRoadFeature>& Roads);
};