struct Coordinates {
	long ID;
	double latitude;
	double longitude;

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

struct Road : Component{
	
};

struct Building : Component {
	const char* Type;

	Building(long long id, const char* type) : Component(id) {
		Type = type;
	}
};