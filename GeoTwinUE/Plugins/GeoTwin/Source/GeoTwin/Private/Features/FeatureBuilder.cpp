#pragma once /*Header file only included once per compilation*/

#include "Coreminimal.h" /*Given by unreal; defines core types and unreal containers*/
#include "UObject/NoExportTypes.h"
#include "Features/FeatureTypes.h"
#include "OSM/OSMTypes.h"
#include "Geo/GeoProjection.h"

void checkFeatureType(TMap<int64, FOSMNode>& Nodes,
    TArray<FOSMWay>& Way,
    TArray<FBuildingFeature>& Buildings,
    TArray<FRoadFeature>& Roads) 
{

    for (auto way : Way) {

        for (auto tag : way.Tags) {

            if (tag.Key == "highway") {

                //addRoad method
                break;

            }

            else if (tag.Key == "building") {

                //addBuilding method
                break;

            }

        }

    }

}