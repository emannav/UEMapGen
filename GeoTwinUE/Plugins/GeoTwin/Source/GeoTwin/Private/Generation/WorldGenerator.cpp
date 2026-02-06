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

    // Temporary: showcases metadata attachment for UI/interaction
    if (Buildings.Num() > 0)
    {
        AActor* DummyActor = GetWorld()->SpawnActor<AActor>();

        UFeatureMetadataComponent* Meta =
            NewObject<UFeatureMetadataComponent>(DummyActor);

        Meta->SourceId = Buildings[0].SourceId;
        Meta->Tags = Buildings[0].Tags;
        Meta->FeatureType = EFeatureType::Building;

        Meta->RegisterComponent();
        DummyActor->AddInstanceComponent(Meta);

        UE_LOG(LogTemp, Warning, TEXT("Attached metadata component to dummy actor"));
    }
}
