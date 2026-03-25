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
	static void Init(FVector2D offset = FVector2D(0.0f, 0.0f));
	static TArray<FVector2D> Project(TArray<int64> NodeIds, TMap<int64, FOSMNode>& Nodes);
	inline static void SetWorldOrigin(FVector2D origin) 
	{ 
		UGeoProjection::WORLD_ORIGIN_OFFSET = origin; 
	}

public:
	static FVector2D WORLD_ORIGIN_OFFSET;
};
