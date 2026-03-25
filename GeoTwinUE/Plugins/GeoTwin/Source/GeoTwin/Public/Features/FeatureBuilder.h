#pragma once

#include "CoreMinimal.h"

class GEOTWIN_API UFeatureBuilder
{

public:
    void BuildFeatures(TMap<int64, FOSMNode>& Nodes,
        TArray<FOSMWay>& Way,
        TArray<FBuildingFeature>& Buildings,
        TArray<FRoadFeature>& Roads);
};