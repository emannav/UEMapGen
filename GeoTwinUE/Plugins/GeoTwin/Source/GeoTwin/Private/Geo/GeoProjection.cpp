#include "Geo/GeoProjection.h"
class GeoProjection {
	
	int oneBlock;
	int size;
	FVector2D centrePoint;
	
	//Calculates the size of one 'block' based on size of the whole map and distance between centre and max values
	GeoProjection(FVector2D CentrePoint, FVector2D OutMax, int sizeInput) {
		size = sizeInput;
		centrePoint = CentrePoint;
		oneBlock = (OutMax.X - CentrePoint.X) / size / 2;
	}

	//Calculates X,Y val of specific point based on its distance from the centre and the value of one 'block'
	FVector2D LongLatConversion(FVector2D Point) {
		FVector2D pointXY(((Point.X - centrePoint.X) / oneBlock), ((Point.Y - centrePoint.Y) / oneBlock));
	}
};

