#pragma once

#include "CoreMinimal.h"

class FLiDARReader
{
public:
    bool Load(const FString& DSMPath, const FString& DTMPath);

    bool GetHeightAtProjectedCoordinate(double X, double Y, float& OutHeightMeters);

private:
    // GDAL dataset pointers
    void* DSM = nullptr;
    void* DTM = nullptr;

    bool SampleDatasetAtProjectedCoordinate(void* Dataset, double X, double Y, float& OutHeight);
};