#include "LiDAR/LiDARReader.h"

THIRD_PARTY_INCLUDES_START
#include "gdal_priv.h"
#include "cpl_conv.h"
THIRD_PARTY_INCLUDES_END

// Much of the information regarding implementation was learned through the official LiDAR page

bool FLiDARReader::Load(const FString& DSMPath, const FString& DTMPath)
{
    // GDAL method to allow opening DSM/DTM files
    GDALAllRegister();

    // GDAL specific file open methods; helps check file format
    DSM = (void*)GDALOpen(TCHAR_TO_UTF8(*DSMPath), GA_ReadOnly);
    DTM = (void*)GDALOpen(TCHAR_TO_UTF8(*DTMPath), GA_ReadOnly);

    // Needs both for function to work
    return DSM && DTM;
}

bool FLiDARReader::GetHeightAtProjectedCoordinate(double X, double Y, float& OutHeightMeters)
{
    if (!DSM || !DTM)
    {
        return false;
    }

    // Heights from each dataset
    float DSMHeight = 0.0f;
    float DTMHeight = 0.0f;

    // Attempts to get surface height (buildings included)
    if (!SampleDatasetAtProjectedCoordinate(DSM, X, Y, DSMHeight))
    {
        return false;
    }

    // Attempts to get terrain height (buildings excluded)
    if (!SampleDatasetAtProjectedCoordinate(DTM, X, Y, DTMHeight))
    {
        return false;
    }

    // Calculate pure building heights
    OutHeightMeters = DSMHeight - DTMHeight;
    return true;
}

bool FLiDARReader::SampleDatasetAtProjectedCoordinate(void* DatasetPtr, double X, double Y, float& OutHeight)
{
    // Pointer to GDAL dataset
    GDALDataset* Dataset = static_cast<GDALDataset*>(DatasetPtr);
    if (!Dataset)
    {
        return false;
    }

    // Maps raster pixels to real world coordinates
    double GeoTransform[6];
    if (Dataset->GetGeoTransform(GeoTransform) != CE_None)
    {
        return false;
    }

    /* The GeoTransform comes form LiDAR's defined structure. Each slot corresponds to the following:
        GeoTransform:
        [0] = origin X
        [1] = pixel width
        [2] = rotation (usually 0)
        [3] = origin Y
        [4] = rotation (usually 0)
        [5] = pixel height (usually negative)
    */

    const double OriginX = GeoTransform[0];
    const double PixelWidth = GeoTransform[1];
    const double OriginY = GeoTransform[3];
    const double PixelHeight = GeoTransform[5];

    // Convert world coords into pixel coords
    int PixelX = static_cast<int>((X - OriginX) / PixelWidth);
    int PixelY = static_cast<int>((Y - OriginY) / PixelHeight);

    // GDAL parameter to define Bands
    GDALRasterBand* Band = Dataset->GetRasterBand(1);
    if (!Band)
    {
        return false;
    }

    float Value = 0.0f;

    // RasterIO reads data from said raster
    CPLErr Err = Band->RasterIO(
        GF_Read,
        PixelX,
        PixelY,
        1,
        1,
        &Value,
        1,
        1,
        GDT_Float32,
        0,
        0
    );

    if (Err != CE_None)
    {
        return false;
    }

    OutHeight = Value;
    return true;

}