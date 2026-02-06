#include "Generation/WorldGenerator.h"
#include "Features/MockFeatures.h"

AWorldGenerator::AWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AWorldGenerator::Generate()
{
    UE_LOG(LogTemp, Warning, TEXT("WorldGenerator::Generate called"));

    // Temporary: pulls mock data to validate integration
    TArray<FBuildingFeature> Buildings;
    TArray<FRoadFeature> Roads;

    FMockFeatures::BuildMockFeatureSet(Buildings, Roads);

    UE_LOG(LogTemp, Warning, TEXT("Mock buildings: %d, mock roads: %d"),
        Buildings.Num(), Roads.Num());
}
