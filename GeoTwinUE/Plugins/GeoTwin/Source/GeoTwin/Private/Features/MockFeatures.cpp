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

/**
 * Populates the provided arrays with mock buildings and roads
 * 
 * Stand-in method only
 */
void FMockFeatures::BuildMockFeatureSet(TArray<FBuildingFeature>& OutBuildings, TArray<FRoadFeature>& OutRoads)
{
    OutBuildings = BuildMockBuildings();
    OutRoads = BuildMockRoads();
}

//Generates features for 3 simple buildings with defined base polygons, tags, etc. 
TArray<FBuildingFeature> FMockFeatures::BuildMockBuildings()
{
    TArray<FBuildingFeature> Buildings;
    Buildings.Reserve(3);

    // Building 1: Fake residential block
    { // Side note: C++ allows independent scopes within methods
        FBuildingFeature buil; // Makes local variable B of type FBuildingFeature
        buil.SourceId = 1001;
        buil.Footprint = MakeClosedRectFootprint(-10.f, -8.f, -2.f, 4.f); // meters
        buil.HeightMeters = 12.f; // ~4 floors
        buil.Tags = MakeTags({
            {TEXT("building"), TEXT("residential")},
            {TEXT("name"), TEXT("Mock House A")}
            });
        Buildings.Add(MoveTemp(buil)); // MoveTemp moves contents instead of copying whole arg
    }

    // Building 2: Fake commercial building
    {
        FBuildingFeature buil;
        buil.SourceId = 1002;
        buil.Footprint = MakeClosedRectFootprint(4.f, -6.f, 16.f, 6.f);
        buil.HeightMeters = 28.f;
        buil.Tags = MakeTags({
            {TEXT("building"), TEXT("commercial")},
            {TEXT("name"), TEXT("Mock Plaza")}
            });
        Buildings.Add(MoveTemp(buil));
    }

    // Building 3: Fake utility building
    {
        FBuildingFeature buil;
        buil.SourceId = 1003;
        buil.Footprint = MakeClosedRectFootprint(-18.f, 10.f, -12.f, 16.f);
        buil.HeightMeters = 6.f;
        buil.Tags = MakeTags({
            {TEXT("building"), TEXT("service")},
            {TEXT("name"), TEXT("Mock Utility")}
            });
        Buildings.Add(MoveTemp(buil));
    }

    return Buildings;
}

//Generates features for 2 simple roads
TArray<FRoadFeature> FMockFeatures::BuildMockRoads()
{
    TArray<FRoadFeature> Roads;
    Roads.Reserve(2);

    // Road 1: Straight residential road
    {
        FRoadFeature R;
        R.SourceId = 2001;
        R.Centerline = {
            FVector2D(-25.f, 0.f),
            FVector2D(25.f, 0.f)
        };
        R.WidthMeters = 7.f;
        R.Tags = MakeTags({
            {TEXT("highway"), TEXT("residential")},
            {TEXT("name"), TEXT("Mock Street")}
            });
        Roads.Add(MoveTemp(R));
    }

    // Road 2: L-shaped footway
    {
        FRoadFeature R;
        R.SourceId = 2002;
        R.Centerline = {
            FVector2D(0.f, -20.f),
            FVector2D(0.f, -5.f),
            FVector2D(10.f, -5.f)
        };
        R.WidthMeters = 3.f;
        R.Tags = MakeTags({
            {TEXT("highway"), TEXT("footway")},
            {TEXT("name"), TEXT("Mock Path")}
            });
        Roads.Add(MoveTemp(R));
    }

    return Roads;
}
