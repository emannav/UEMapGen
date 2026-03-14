#include "Geo/GeoProjection.h"

#define M_PI 3.1415926535897932f // unsire of unreals impl, should replace

constexpr double EARTH_RADIUS = 6378137.0;

FVector2D UGeoProjection::Project(LatLon pos)
{
	double lat_rad = pos.lat * M_PI / 180.0;
	double lon_rad = pos.lon * M_PI / 180.0;

	double x = (lon_rad)*EARTH_RADIUS;
	double y = (lat_rad)*EARTH_RADIUS;

	FVector2D XYMeters = FVector2D(x, y) - WORLD_ORIGIN_OFFSET;
}