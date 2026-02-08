#pragma once

#include "CoreMinimal.h"
#include "FeatureType.generated.h"

UENUM(BlueprintType)
enum class EFeatureType : uint8
{
    Building UMETA(DisplayName = "Building"),
    Road     UMETA(DisplayName = "Road")
};
