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

static void AddBuilding(
    TArray<FBuildingFeature>& Buildings,
    const TMap<int64, FOSMNode>& Nodes,
    const FOSMWay& BuildingWay)
{
    FBuildingFeature NewBuilding;
    NewBuilding.SourceId = BuildingWay.Id;
    NewBuilding.Tags = BuildingWay.Tags;
    NewBuilding.Footprint = UGeoProjection::Project(BuildingWay.NodeIds, Nodes);

    // Ensure closed polygon if data is not already closed
    if (NewBuilding.Footprint.Num() > 0 &&
        NewBuilding.Footprint[0] != NewBuilding.Footprint.Last())
    {
        NewBuilding.Footprint.Add(NewBuilding.Footprint[0]);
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