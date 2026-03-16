#pragma once /*Header file only included once per compilation*/

#include "Coreminimal.h" /*Given by unreal; defines core types and unreal containers*/
#include "UObject/NoExportTypes.h"
#include "OSMTypes.generated.h"


/**
 * A raw OSM (open street map) node
 * A direct reflection of OSM data.
 */

USTRUCT(BlueprintType)
struct FOSMNode
{
    GENERATED_BODY()
    int64 Id;
    double Latitude;
    double Longitude;
};

/**
 * A raw OSM way.
 * Has node references and arbitrary tags.
 */


USTRUCT(BlueprintType)

struct FOSMWay
{
    GENERATED_BODY()
    int64 Id;
    TArray<int64> NodeIds;
    TMap<FString, FString> Tags;
};
