#pragma once /*Header file only included once per compilation*/

#include "Coreminimal.h" /*Given by unreal; defines core types and unreal containers*/
#include "UObject/NoExportTypes.h"
#include "Features/FeatureTypes.h"
#include "OSM/OSMTypes.h"
#include "Geo/GeoProjection.h"

using namespace std;

void checkFeatureType(TMap<int64, FOSMNode>& Nodes,
    TArray<FOSMWay>& Way,
    TArray<FBuildingFeature>& Buildings,
    TArray<FRoadFeature>& Roads) 
{

    for (auto way : Way) {

        for (auto tag : way.Tags) {

            if (tag.Key == "highway") {

                addRoad(Roads, Nodes, way);
                break;

            }

            else if (tag.Key == "building") {

                addBuilding(Buildings, Nodes, way);
                break;

            }

        }

    }

}

void addBuilding(TArray<FBuildingFeature>& Buildings,
                TMap<int64, FOSMNode>& Nodes,
                FOSMWay Building) 
{

    FBuildingFeature newBuilding;
    newBuilding.SourceId = Building.Id;
    newBuilding.Tags = Building.Tags;
    //TArray<LatLon> Coords = convertLatLon(Building.NodeIds, Nodes);
    
    //newBuilding.Footprint.add((maxX, maxY), (maxX, minY) etc)
    //Roads.add(newBuilding);

}

void addRoad(TArray<FRoadFeature>& Roads,
    TMap<int64, FOSMNode>& Nodes,
    FOSMWay Road)
{

    FBuildingFeature newRoad;
    newRoad.SourceId = Road.Id;
    newRoad.Tags = Road.Tags;
    //newRoad.Centreline = convertLatLon(Road.NodeIds, Nodes);
    //Roads.add(newRoad);

}

//TArray<LatLon> convertLatLon(TArray<int64> NodeIds,
                   //TMap<int64, FOSMNode>& Nodes)
//{
    //TArray<LatLon> coords;
    //for (auto nodeId : NodeIds)

    //{
        //FOSMNode node = find(Nodes.begin(), Nodes.end(), nodeId);
        //Coords.add(Project(LatLon(node.Latitude, node.Longitude)));
    //}
    // 
    // return coords;
//}