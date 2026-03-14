#include "CoreMinimal.h";

struct LatLon 
{
	double lat;
	double lon;
};


class GEOTWIN_API UGeoProjection : public AActor
{
public:
	FVector2D Project(LatLon pos);
	void SetWorldOrigin(FVector2D origin) { WORLD_ORIGIN_OFFSET = origin; }
private:
	FVector2D WORLD_ORIGIN_OFFSET;
};
