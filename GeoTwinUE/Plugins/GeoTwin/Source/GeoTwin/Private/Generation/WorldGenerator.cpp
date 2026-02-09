#include "Generation/WorldGenerator.h"

// Built-in Unreal generation headers
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"

// Self made headers
#include "Features/MockFeatures.h"
#include "Interaction/FeatureMetadataComponent.h"
#include "Features/FeatureType.h"

AWorldGenerator::AWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
}

static FVector2D GetAnchorCenter2D(const TArray<FVector2D>& Points)
{
    // Needs a closed polygon and ignores last duplicate point.
    const int32 Count = Points.Num();

    if (Count < 3) {
        return FVector2D::ZeroVector;
    }

    // Ensures all points are processed unless the last is a duplicate.
    const int32 End = (Points[0] == Points[Count - 1]) ? (Count - 1) : Count;

    FVector2D Sum(0, 0); // Initialises vector Sum
    // Produce the mean vector i.e. the centre point
    for (int32 i = 0; i < End; ++i) {
        Sum += Points[i];
    }
    return Sum / float(End);
}

// Get bounds axis alligne from flat footprint
static void GetFootprintScale2D(const TArray<FVector2D>& Points, FVector2D& OutMin, FVector2D& OutMax)
{
    OutMin = FVector2D(FLT_MAX, FLT_MAX); // Starting large ensures first real point becomes initial bounds.    
    OutMax = FVector2D(-FLT_MAX, -FLT_MAX); // Starting small ensures first real point becomes initial bounds. 

    // Ensures all points are processed unless the last is a duplicate.
    const int32 Count = Points.Num();
    const int32 End = (Count > 1 && Points[0] == Points[Count - 1]) ? (Count - 1) : Count;

    // Iterate through each point and increase bounds to include it.
    for (int32 i = 0; i < End; ++i)
    {
        OutMin.X = FMath::Min(OutMin.X, Points[i].X);
        OutMin.Y = FMath::Min(OutMin.Y, Points[i].Y);
        OutMax.X = FMath::Max(OutMax.X, Points[i].X);
        OutMax.Y = FMath::Max(OutMax.Y, Points[i].Y);
    }
}

// Simple method to clear all generated actors.
void AWorldGenerator::ClearGenerated()
{
    for (AActor* A : SpawnedActors)
    {
        if (IsValid(A))
        {
            A->Destroy();
        }
    }
    SpawnedActors.Empty();

    UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: Cleared all generated actors"));
}

// Implement Unreal's built-in cube mesh for easy generation
static UStaticMesh* GetEngineCubeMesh()
{
    // Built-in cube mesh path
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
        TEXT("/Engine/BasicShapes/Cube.Cube"));

    return CubeMesh.Object;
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
