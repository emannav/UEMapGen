#include "GeoTwin.h"
#include "UnrealGDAL.h"
#include "Modules/ModuleManager.h"

#define LOCTEXT_NAMESPACE "FGeoTwinModule"

void FGeoTwinModule::StartupModule()
{
	FUnrealGDALModule* UnrealGDAL =
		FModuleManager::Get().LoadModulePtr<FUnrealGDALModule>("UnrealGDAL");

	if (!UnrealGDAL)
	{
		UE_LOG(LogTemp, Error, TEXT("GeoTwin: Failed to load UnrealGDAL module"));
		return;
	}

	UnrealGDAL->InitGDAL();

	UE_LOG(LogTemp, Log, TEXT("GeoTwin: GDAL initialised"));
}

void FGeoTwinModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FGeoTwinModule, GeoTwin)