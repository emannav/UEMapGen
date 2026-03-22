#pragma once

#include "CoreMinimal.h"

struct LatLon 
{
	double Latitude;
	double Longitude;
};

struct Position
{
	LatLon polarCoords;
	FVector2D projectedPos;
};

class GEOTWIN_API UGeoProjection
{

public:
	static void Init(FVector2D offset = FVector2D(0.0f, 0.0f));
	static void Project(TArray<Position*>& pos);
	static FVector2D Project(Position* pos);
	inline static void SetWorldOrigin(FVector2D origin) 
	{ 
		UGeoProjection::WORLD_ORIGIN_OFFSET = origin; 
	}

public:
	static FVector2D WORLD_ORIGIN_OFFSET;
};
