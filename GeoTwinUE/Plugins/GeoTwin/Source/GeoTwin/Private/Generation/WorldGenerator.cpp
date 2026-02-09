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

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(
        TEXT("/Engine/BasicShapes/Cube.Cube"));

    CubeMesh = CubeFinder.Object;
}


static FVector2D GetAnchorCentre2D(const TArray<FVector2D>& Points)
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

void AWorldGenerator::Generate()
{
    UE_LOG(LogTemp, Warning, TEXT("WorldGenerator::Generate called"));

    ClearGenerated(); // Remove previously generated to prevent memory exhaustion.

    // Temporary: pulls mock data to validate integration
    TArray<FBuildingFeature> Buildings;
    TArray<FRoadFeature> Roads;
    FMockFeatures::BuildMockFeatureSet(Buildings, Roads);

    if (!CubeMesh)
    {
        UE_LOG(LogTemp, Error, TEXT("WorldGenerator: Cube mesh not loaded"));
        return;
    }


    // Building generation; simple cube approximations
    for (const FBuildingFeature& B : Buildings)
    {
        // A valid building footprint must be a closed polygon (min 4 points); sanity check
        if (B.Footprint.Num() < 4)
            continue;

        const FVector2D Centre = GetAnchorCentre2D(B.Footprint);

        FVector2D Min, Max;
        GetFootprintScale2D(B.Footprint, Min, Max);

        const float WidthM = FMath::Max(0.5f, Max.X - Min.X);
        const float DepthM = FMath::Max(0.5f, Max.Y - Min.Y);
        const float HeightM = FMath::Max(0.5f, B.HeightMeters);

        // Unreal units = cm. Our features = m. Convert here (*100.f).
        const FVector SpawnLocationCm(Centre.X * 100.f, Centre.Y * 100.f, (HeightM * 100.f) * 0.5f); 
        AActor* BuildingActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), SpawnLocationCm, FRotator::ZeroRotator);
        // Spawn succeeds
        if (!BuildingActor) continue;

        // Set the mesh component for the building
        UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(BuildingActor);
        if (!MeshComp)
        {
            continue;
        }

        // Set the actual mesh regarding the component
        UStaticMesh* MeshToUse = BuildingMesh ? BuildingMesh : CubeMesh;
        if (!MeshToUse)
        {
            continue;
        }

        MeshComp->SetStaticMesh(MeshToUse);



        // Cube is 100cm in engine basic shapes by default, so scale relative to that.
        const FVector Scale((WidthM * 100.f) / 100.f, (DepthM * 100.f) / 100.f, (HeightM * 100.f) / 100.f);
        MeshComp->SetWorldScale3D(Scale);

        MeshComp->RegisterComponent();
        BuildingActor->SetRootComponent(MeshComp);
        BuildingActor->AddInstanceComponent(MeshComp);

        // Metadata
        UFeatureMetadataComponent* Meta = NewObject<UFeatureMetadataComponent>(BuildingActor);
        Meta->SourceId = B.SourceId;
        Meta->Tags = B.Tags;
        Meta->FeatureType = EFeatureType::Building;
        Meta->RegisterComponent();
        BuildingActor->AddInstanceComponent(Meta);

        SpawnedActors.Add(BuildingActor);
    }
}
