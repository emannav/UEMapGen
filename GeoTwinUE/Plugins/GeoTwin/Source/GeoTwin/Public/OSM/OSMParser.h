#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "OSMTypes.h"

#include "OSMParser.generated.h"

/**
 * Parses raw OpenStreetMap XML into raw OSM node/way structures.
 * Doesn't do projection or feature extraction.
 */
UCLASS()
class GEOTWIN_API UOSMParser : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * Parse an .osm XML file into raw OSM nodes and ways.
     *
     * @param FilePath     Path to the .osm file
     * @param OutNodes     Parsed OSM nodes indexed by node ID
     * @param OutWays      Parsed OSM ways
     * @param OutError     Error message if fail
     * @return             True if succeeds
     */
    UFUNCTION(BlueprintCallable, Category = "GeoTwin|OSM")
    static bool ParseOSMFile(
        const FString& FilePath,
        TMap<int64, FOSMNode>& OutNodes,
        TArray<FOSMWay>& OutWays,
        FString& OutError);
};