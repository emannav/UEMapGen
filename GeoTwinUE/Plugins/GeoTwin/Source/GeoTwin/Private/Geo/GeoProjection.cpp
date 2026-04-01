#include "Geo/GeoProjection.h"
#include "GDALHelpers.h"

FVector2D UGeoProjection::WORLD_ORIGIN_OFFSET = FVector2D::ZeroVector;

void UGeoProjection::Init(FVector2D Offset)
{
    UGeoProjection::WORLD_ORIGIN_OFFSET = Offset;
    UGeoProjection::SetWorldOrigin(Offset);
}

// Raw UTM projection (unshifted) for LiDAR / geospatial use
static bool CalculateProjectionUnshifted(const LatLon& Coord, FVector2D& OutProjection)
{
    // OSM is lat/lon in WGS84, but GDAL expects input as (lon, lat)
    const FVector InputLonLat(Coord.Longitude, Coord.Latitude, 0.0);

    // Needs to be as WKT to work with GDAL
    const FString SourceWKT = GDALHelpers::WktFromEPSG(4326);
    const FString TargetWKT = GDALHelpers::WktFromEPSG(32630);

    if (SourceWKT.IsEmpty() || TargetWKT.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to get WKT from EPSG codes"));
        return false;
    }

    auto Transform = GDALHelpers::CreateCoordinateTransform(SourceWKT, TargetWKT);
    if (!Transform)
    {
        UE_LOG(LogTemp, Error, TEXT("GDAL transform error"));
        return false;
    }

    FVector OutputUTM;
    if (!GDALHelpers::TransformCoordinate(Transform, InputLonLat, OutputUTM))
    {
        UE_LOG(LogTemp, Error, TEXT("GDAL coord transform error"));
        return false;
    }

    OutProjection = FVector2D(OutputUTM.X, OutputUTM.Y);
    return true;
}

// Shifted UTM projection for Unreal spawning
static bool CalculateProjectionShifted(const LatLon& Coord, FVector2D& OutProjection)
{
    FVector2D RawProjection;
    if (!CalculateProjectionUnshifted(Coord, RawProjection))
    {
        return false;
    }

    OutProjection = RawProjection - UGeoProjection::WORLD_ORIGIN_OFFSET;
    return true;
}

// Shifted version used throughout the project for Unreal placement
TArray<FVector2D> UGeoProjection::Project(
    const TArray<int64>& NodeIds,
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

        FVector2D Projection;
        if (CalculateProjectionShifted(
            LatLon{ NodePtr->Latitude, NodePtr->Longitude },
            Projection))
        {
            Coords.Add(Projection);
        }
    }

    return Coords;
}

// Unshifted version for LiDAR / geospatial sampling
TArray<FVector2D> UGeoProjection::ProjectUnshifted(
    const TArray<int64>& NodeIds,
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

        FVector2D Projection;
        if (CalculateProjectionUnshifted(
            LatLon{ NodePtr->Latitude, NodePtr->Longitude },
            Projection))
        {
            Coords.Add(Projection);
        }
    }

    return Coords;
}

// Simple method to calculate correct UTM world origin
bool UGeoProjection::ProjectLatLonUnshifted(double Latitude, double Longitude, FVector2D& OutProjection)
{
    return CalculateProjectionUnshifted(LatLon{ Latitude, Longitude }, OutProjection);
}