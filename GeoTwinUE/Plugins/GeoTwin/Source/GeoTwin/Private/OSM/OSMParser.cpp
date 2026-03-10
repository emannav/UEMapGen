//includes structs defined in public OSMParser.h
#include "OSM/OSMParser.h"
#include "C:\Program Files\Epic Games\UE_5.7\Engine\Source\ThirdParty\TinyXML2\tinyxml2.h"
#include "C:\Program Files\Epic Games\UE_5.7\Engine\Source\ThirdParty\TinyXML2\tinyxml2.cpp"
#include <string>
#include <iostream>
#include <map>
#include <vector>

using namespace std;
using namespace tinyxml2;

AOSMParser::AOSMParser()
{

}

//& after type denotes being passed by value instead of reference, necessary for reading files.
//* after type denotes a pointer value
 XMLElement* loadable(string fileName, XMLDocument& doc) {
	//check doc can be opened
	//the tinyxml2 LoadFile function returns an int error code, 0 for no error
	if (!(doc.LoadFile(fileName.c_str()) == 0)) {
		cout << "ERROR: unable to open file" << endl;
		return nullptr;
	}
	//check doc is an osm file by searching for osm identifier
	XMLElement* osm = doc.FirstChildElement("osm");
	if (osm == nullptr) {
		cout << "ERROR: not an osm file" << endl;
		return nullptr;
	}
	return osm;
}

//Takes the osm identifier and iterates through its nodes to populate a map with each of them
int readNodes(XMLElement* doc, map<long long, Coordinates>& Nodes) {
	int numNodes = 0;
	//nodes contained within osm identifier, so child element
	XMLElement* node = doc->FirstChildElement("node");

	//iterate through each node
	while (node != nullptr) {
		const XMLAttribute* nodeId = node->FindAttribute("id");
		const XMLAttribute* nodeLat = node->FindAttribute("lat");
		const XMLAttribute* nodeLon = node->FindAttribute("lon");

		//Populates map with an id and a struct called Coordinates defined in the .h file.
		if (!(nodeId == nullptr || nodeLat == nullptr || nodeLon == nullptr)) {
			long long id = nodeId->Int64Value();
			Nodes[id] = Coordinates(id, nodeLat->DoubleValue(), nodeLon->DoubleValue());
			numNodes++;
		}

		//each node on the same level, so they are sibling elements
		node = node->NextSiblingElement("node");
	}

	return numNodes;

}

void addRoad(XMLElement* way, const XMLAttribute* wayId, map<long long, Coordinates>& Nodes, vector<Road>& Roads) {
	Road road(wayId->Int64Value());
	XMLElement* node = way->FirstChildElement("nd");

	while (node != nullptr) {
		//Adds id of each node on the way to the road's Node list
		const XMLAttribute* nodeRef = node->FindAttribute("ref");
		if (nodeRef != nullptr) {
			long long nodeId = nodeRef->Int64Value();
			if (Nodes.find(nodeId) != Nodes.end()) {
				road.Nodes.push_back(nodeId);
			}
		}
		node = node->NextSiblingElement("nd");
	}

	Roads.push_back(road);
}

void addBuilding(XMLElement* way, const XMLAttribute* wayId, map<long long, Coordinates>& Nodes, vector<Building>& Buildings,
	const char* buildingType) {
	Building building(wayId->Int64Value(), buildingType);
	XMLElement* node = way->FirstChildElement("nd");

	while (node != nullptr) {
		const XMLAttribute* nodeRef = node->FindAttribute("ref");
		if (nodeRef != nullptr) {
			long long nodeId = nodeRef->Int64Value();
			if (Nodes.find(nodeId) != Nodes.end()) {
				building.Nodes.push_back(nodeId);
			}
		}
		node = node->NextSiblingElement("nd");
	}

	Buildings.push_back(building);
}

//Takes pointers for building and road lists and populates them as it runs.
//Since pointers are used, no need to return them.
pair<int, int> readRoadsAndBuildings(XMLElement* doc, map<long long, Coordinates>& Nodes, vector<Road>& Roads, vector<Building>& Buildings) {
	int numRoads = 0;
	int numBuildings = 0;
	//Way is collection of nodes in OSM file
	//Road = way, building = way outline filled in
	XMLElement* way = doc->FirstChildElement("way");

	//Iterate through each way in the osm
	while (way != nullptr) {
		const XMLAttribute* wayId = way->FindAttribute("id");
		if (wayId != nullptr) {
			XMLElement* tag = way->FirstChildElement("tag");
			//iterate through each tag in the way to see whether it's a road or building
			while (tag != nullptr) {
				const XMLAttribute* wayType = tag->FindAttribute("k");
				//highway is the key for road
				if (strcmp(wayType->Value(), "highway") == 0) {
					numRoads++;
					addRoad(way, wayId, Nodes, Roads);
					break;
				}
				else if (strcmp(wayType->Value(), "building") == 0) {
					const XMLAttribute* buildingType = tag->FindAttribute("v");
					if (buildingType != nullptr) {
						numBuildings++;
						addBuilding(way, wayId, Nodes, Buildings, buildingType->Value());
					}
					break;
				}
				tag = tag->NextSiblingElement("tag");
			}
		}
		way = way->NextSiblingElement("way");

	}

	return { numRoads, numBuildings };

}

void AOSMParser :: parse(string fileName, XMLDocument& doc) {

	XMLElement* firstElement = loadable(fileName, doc);
	if (firstElement != nullptr) {
		map<long long, Coordinates> nodes;
		readNodes(firstElement, nodes);
		vector<Building> buildings;
		vector<Road> roads;
		readRoadsAndBuildings(firstElement, nodes, roads, buildings);
	}
}



