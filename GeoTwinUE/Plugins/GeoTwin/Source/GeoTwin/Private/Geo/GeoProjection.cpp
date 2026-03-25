#include "Geo/GeoProjection.h"

FVector2D UGeoProjection::WORLD_ORIGIN_OFFSET = FVector2D();

using namespace std;
constexpr double EARTH_RADIUS = 6378137.0;

void UGeoProjection::Init(FVector2D offset)
{
	UGeoProjection::WORLD_ORIGIN_OFFSET = offset;
	UGeoProjection::SetWorldOrigin(offset);
}

static FVector2D calculateProjection(LatLon coord)
{
	double lat_rad = coord.Latitude * PI / 180.0;
	double lon_rad = coord.Longitude * PI / 180.0;

	double x = (lon_rad)*EARTH_RADIUS;
	double y = (lat_rad)*EARTH_RADIUS;

	return (FVector2D(x, y) - UGeoProjection::WORLD_ORIGIN_OFFSET);
}

TArray<FVector2D> UGeoProjection::Project(TArray<int64> NodeIds,
	TMap<int64, FOSMNode>& Nodes)

{
	TArray<FVector2D> coords;
	coords.SetNum(sizeof(NodeIds));
	int i = 0;

	for (auto nodeId : NodeIds)
	{
		FOSMNode* nodePtr = Nodes.Find(nodeId);
		FOSMNode node = *nodePtr;
		FVector2D projection = calculateProjection(LatLon(node.Latitude, node.Longitude));

		
		coords.Insert(projection, i);
		i++;
	}

	return coords;
}