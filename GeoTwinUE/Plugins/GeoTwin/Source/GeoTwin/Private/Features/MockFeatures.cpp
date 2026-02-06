#include "Features/MockFeatures.h"

/**
* Constructs a tag map from a set of key-value pairs.
* 
* Ensures mock features definitions are small and readable
* Mirrors how OSM tags would be represented without worrying about 
* parsing or semantic logic.
*/
static TMap<FString, FString> MakeTags(std::initializer_list<TPair<FString, FString>> Pairs)
{
    TMap<FString, FString> Tags;
    for (const auto& P : Pairs)
    {
        Tags.Add(P.Key, P.Value);
    }
    return Tags;
}

/**
 * Allows building generation to be a filled 2D shape, not just an outline.
 * Defines the area a building will occupy in terms of boundaries and interior.
 * Rectangle chosen as it is the simplest valid polygon.
 * 
 * All coords defined in local space (X,Y) as meters.
 */
static TArray<FVector2D> MakeClosedRectFootprint(float MinX, float MinY, float MaxX, float MaxY)
{
    // Closed polygon thus last equals first.
    return {
        {MinX, MinY},
        {MaxX, MinY},
        {MaxX, MaxY},
        {MinX, MaxY},
        {MinX, MinY}
    };
}