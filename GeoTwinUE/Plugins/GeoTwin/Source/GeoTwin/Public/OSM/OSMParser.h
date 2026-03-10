#include "C:\Program Files\Epic Games\UE_5.7\Engine\Source\ThirdParty\TinyXML2\tinyxml2.h"
#include <string>
#include <iostream>
#include <map>
#include <vector>

using namespace std;
using namespace tinyxml2;

struct Coordinates {
	long ID;
	double latitude;
	double longitude;

	Coordinates() {
		ID = 0;
		latitude = 0.0;
		longitude = 0.0;
	}

	Coordinates(long id, double lat, double lon) {
		ID = id;
		latitude = lat;
		longitude = lon;
	}
};

struct Component {
	long long ID;
	vector<long long> Nodes;

	Component() {
		ID = 0;
	}

	Component(long long id) {
		ID = id;
	}
};

struct Road : Component {

};

struct Building : Component {
	const char* Type;

	Building(long long id, const char* type) : Component(id) {
		Type = type;
	}
};

class GEOTWIN_API AOSMParser : public AActor
{

public:
	AOSMParser();

	UFUNCTION(CallInEditor, Category = "World Generation")
	void parse(string fileName, XMLDocument& doc);
};