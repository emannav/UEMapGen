#include "Coreminimal.h" /*Given by unreal; defines core types and unreal containers*/
#include "UObject/NoExportTypes.h"
#include "Features/FeatureTypes.h"
#include "OSM/OSMTypes.h"
#include "Geo/GeoProjection.h"
#include "Features/FeatureBuilder.h"

using namespace std;

void UFeatureBuilder::BuildFeatures(TMap<int64, FOSMNode>& Nodes,
    TArray<FOSMWay>& Way,
    TArray<FBuildingFeature>& Buildings,
    TArray<FRoadFeature>& Roads) 
{

    for (auto way : Way) {

        for (auto tag : way.Tags) {

            if (tag.Key == "highway") {

                AddRoad(Roads, Nodes, way);
                break;

            }

            else if (tag.Key == "building") {

                AddBuilding(Buildings, Nodes, way);
                break;

            }

        }

    }

}

void AddBuilding(TArray<FBuildingFeature>& Buildings,
                TMap<int64, FOSMNode>& Nodes,
                FOSMWay Building) 
{

    FBuildingFeature newBuilding;
    newBuilding.SourceId = Building.Id;
    newBuilding.Tags = Building.Tags;
    TArray<FVector2D> Coordinates = UGeoProjection::Project(Building.NodeIds, Nodes);
    
    newBuilding.Footprint.Emplace(*max_element(Coordinates.begin(), Coordinates.end()), *min_element(Coordinates.begin(), Coordinates.end()));

    Buildings.Emplace(newBuilding);

}

void AddRoad(TArray<FRoadFeature>& Roads,
    TMap<int64, FOSMNode>& Nodes,
    FOSMWay Road)
{

    FRoadFeature newRoad;
    newRoad.SourceId = Road.Id;
    newRoad.Tags = Road.Tags;
    newRoad.Centerline = UGeoProjection::Project(Road.NodeIds, Nodes);
    Roads.Emplace(newRoad);

}