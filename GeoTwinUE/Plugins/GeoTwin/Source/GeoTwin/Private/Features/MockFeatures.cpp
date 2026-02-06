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