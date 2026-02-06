#pragma once

#include "FeatureType.generated.h"

/**
 * Identifies the strict type of a genned feature.
 */
UENUM(BlueprintType)
enum class EFeatureType : uint8
{
    Building UMETA(DisplayName = "Building"),
    Road     UMETA(DisplayName = "Road")
};
