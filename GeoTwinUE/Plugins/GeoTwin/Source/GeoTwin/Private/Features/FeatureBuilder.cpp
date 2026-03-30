#include "Features/FeatureBuilder.h"
#include "Coreminimal.h" /*Given by unreal; defines core types and unreal containers*/
#include "UObject/NoExportTypes.h"
#include "Features/FeatureTypes.h"
#include "OSM/OSMTypes.h"
#include "Geo/GeoProjection.h"

// Forward declarations for file-local helpers
static void AddBuilding(
    TArray<FBuildingFeature>& Buildings,
    const TMap<int64, FOSMNode>& Nodes,
    const FOSMWay& BuildingWay);

static void AddRoad(
    TArray<FRoadFeature>& Roads,
    const TMap<int64, FOSMNode>& Nodes,
    const FOSMWay& RoadWay);

void UFeatureBuilder::BuildFeatures(
    const TMap<int64, FOSMNode>& Nodes,
    const TArray<FOSMWay>& Ways,
    TArray<FBuildingFeature>& Buildings,
    TArray<FRoadFeature>& Roads)
{
    for (const FOSMWay& Way : Ways)
    {
        for (const TPair<FString, FString>& Tag : Way.Tags)
        {
            if (Tag.Key == TEXT("highway"))
            {
                AddRoad(Roads, Nodes, Way);
                break;
            }
            else if (Tag.Key == TEXT("building"))
            {
                AddBuilding(Buildings, Nodes, Way);
                break;
            }
        }
    }
}

// Helper method to extract building heights as a tangible result
static bool TryParseMeters(const FString& Text, float& OutMeters)
{
    FString Clean = Text;
    Clean.TrimStartAndEndInline();
    Clean = Clean.Replace(TEXT("m"), TEXT(""), ESearchCase::IgnoreCase);
    Clean = Clean.Replace(TEXT("meters"), TEXT(""), ESearchCase::IgnoreCase);
    Clean = Clean.Replace(TEXT("meter"), TEXT(""), ESearchCase::IgnoreCase);
    Clean.TrimStartAndEndInline();

    if (Clean.IsEmpty())
    {
        return false;
    }

    OutMeters = FCString::Atof(*Clean);
    return OutMeters > 0.f;
}

// Actually make the building height usable data in generation
static float ResolveBuildingHeightMeters(const TMap<FString, FString>& Tags)
{
    float HeightMeters = 0.f;

    if (const FString* HeightTag = Tags.Find(TEXT("height")))
    {
        if (TryParseMeters(*HeightTag, HeightMeters))
        {
            return HeightMeters;
        }
    }

    if (const FString* LevelsTag = Tags.Find(TEXT("building:levels")))
    {
        float Levels = 0.f;
        if (TryParseMeters(*LevelsTag, Levels) && Levels > 0.f)
        {
            return Levels * 3.0f;
        }
    }

    return 8.0f;
}

static void AddBuilding(
    TArray<FBuildingFeature>& Buildings,
    const TMap<int64, FOSMNode>& Nodes,
    const FOSMWay& BuildingWay)
{
    FBuildingFeature NewBuilding;
    NewBuilding.SourceId = BuildingWay.Id;
    NewBuilding.Tags = BuildingWay.Tags;
    NewBuilding.Footprint = UGeoProjection::Project(BuildingWay.NodeIds, Nodes); // Unreal
    NewBuilding.GeoFootprint = UGeoProjection::ProjectUnshifted(BuildingWay.NodeIds, Nodes); // LiDAR
    NewBuilding.HeightMeters = ResolveBuildingHeightMeters(NewBuilding.Tags);

    // Unreal generation
    if (NewBuilding.Footprint.Num() > 0 &&
        NewBuilding.Footprint[0] != NewBuilding.Footprint.Last())
    {
        NewBuilding.Footprint.Add(NewBuilding.Footprint[0]);
    }

    // LiDAR sampling
    if (NewBuilding.GeoFootprint.Num() > 0 &&
        NewBuilding.GeoFootprint[0] != NewBuilding.GeoFootprint.Last())
    {
        NewBuilding.GeoFootprint.Add(NewBuilding.GeoFootprint[0]);
    }

    Buildings.Add(NewBuilding);
}

static void AddRoad(
    TArray<FRoadFeature>& Roads,
    const TMap<int64, FOSMNode>& Nodes,
    const FOSMWay& RoadWay)
{
    FRoadFeature NewRoad;
    NewRoad.SourceId = RoadWay.Id;
    NewRoad.Tags = RoadWay.Tags;
    NewRoad.Centerline = UGeoProjection::Project(RoadWay.NodeIds, Nodes);
    Roads.Add(NewRoad);
}