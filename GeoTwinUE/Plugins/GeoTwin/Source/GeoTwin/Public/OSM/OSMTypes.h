#pragma once /*Header file only included once per compilation*/

#include "CoreMinimal.h" /*Given by unreal; defines core types and unreal containers*/

/**
 * A raw OSM (open street map) node
 * A direct reflection of OSM data.
 */
struct FOSMNode
{
    int64 Id;
    double Latitude;
    double Longitude;
};

/**
 * A raw OSM way.
 * Has node references and arbitrary tags.
 */
struct FOSMWay
{
    int64 Id;
    TArray<int64> NodeIds;
    TMap<FString, FString> Tags;
};
