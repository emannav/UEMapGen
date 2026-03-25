#include "Geo/GeoProjection.h"

FVector2D UGeoProjection::WORLD_ORIGIN_OFFSET = FVector2D();

constexpr double EARTH_RADIUS = 6378137.0;

void UGeoProjection::Init(FVector2D Offset)
{
    UGeoProjection::WORLD_ORIGIN_OFFSET = Offset;
    UGeoProjection::SetWorldOrigin(Offset);
}

static FVector2D CalculateProjection(const LatLon& Coord)
{
    const double LatRad = Coord.Latitude * PI / 180.0;
    const double LonRad = Coord.Longitude * PI / 180.0;

    const double X = LonRad * EARTH_RADIUS;
    const double Y = LatRad * EARTH_RADIUS;

    return FVector2D(X, Y) - UGeoProjection::WORLD_ORIGIN_OFFSET;
}

TArray<FVector2D> UGeoProjection::Project(const TArray<int64>& NodeIds,
    const TMap<int64, FOSMNode>& Nodes)
{
    TArray<FVector2D> Coords;
    Coords.Reserve(NodeIds.Num());

    for (const int64 NodeId : NodeIds)
    {
        const FOSMNode* NodePtr = Nodes.Find(NodeId);
        if (!NodePtr)
        {
            continue;
        }

        const FVector2D Projection = CalculateProjection(LatLon{ NodePtr->Latitude, NodePtr->Longitude });
        Coords.Add(Projection);
    }

    return Coords;
}