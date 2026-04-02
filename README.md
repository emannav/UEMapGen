# CS4825_202526_UE

## Description
GeoTwinUE is an Unreal Engine 5 (UE5) project that displays the capabilities of the custom made plugin GeoTwin. Within it a user can navigate a generated map, learn about the metadata of buildings and filter what buildings/roads are generated.

GeoTwin allows the user to download OpenStreetMap (OSM) data and generate it into a map of buildings and roads during runtime as an explorable map. 

## Visuals
![User Interface Example](/Images/User%20Interface%201.png)
The User Interface

![Filter Menu Example 2](/Images/User%20interface%202.png)
The Filter menu 

## Installation
### Installing project dependencies
1. Clone the repository into a local folder by running the following in a command window: "git clone https://gitlab.cim.rhul.ac.uk/uyac001/cs4825_202526_ue.git"
2. Download the Epic Games Launcher [here](https://www.epicgames.com/site/en-US/home)
3. Use the Epic Games Launcher to download version 5.7.2 of Unreal Engine
4.	Download the Microsoft Visual Studio installer [here](https://visualstudio.microsoft.com/downloads/). During the install process, install Visual Studio 2022 and the following dependencies:
    * .NET Desktop Development
    * Desktop development with C++
    * WinUI application development
    * Game development with C++
5. Download the following zip folder dependency [here](https://gitlab.cim.rhul.ac.uk/zeac037/lidarsupportmodule). 
6. Extract the folder and copy the UnrealGDAL folder within it 
7. Navigate to the GeoTwinUE repository folder and to the plugins folder within through:       
    * GeoTwinUE > Plugins 
8. Replace the UnrealGDAL folder with the copied folder
 
### Building game files
1. Copy the UnrealVersionSelector from the following path: 
    * Program files (x86) > Epic Games > Launcher > Engine > Binaries > Win 64  
2. Paste the version selector in the following path: 
    * Program files > Epic Games > UE5.7 > Engine > Binaries > Win64 
3. Run the UE version selector 
4. Navigate to the GeoTwinUE folder within the repository folder 
5. Right click the GeoTwinUE.uproject file and click “Generate Visual Studio project files”, you may need to click “show more options” before this is visible. This should generate the “GeoTwin.sln” file. 
6. Open the GeoTwin.sln file in Visual Studio, you may be prompted to install extra components 
7. In the solution explorer window click on GeoTwinUE 
8. Click build at the top of the window, followed by Build GeoTwinUE. This will build all the project files 

### Seting up OSM file path
Each map generated uses data from OpenStreetMaps. At the time of release-1.0 this data is pulled from a .osm file. Follow the instructions below to provide the path of this file to the project. 

1. Navigate to the GeoTwinUE folder within the repository folder 
2. Find the “map.osm” file in the following path: 
3. GeoTwinUE > Plugins > GeoTwin > Resources 
4. Right click the “map.osm” file and click “Copy as a path”. To load a custom map, move the OSM file into this folder and copy the path of your custom map instead. To get the .osm file for a custom area, visit the OpenStreetMap website here and use export. 
5. Launch Unreal Engine 5.7.2 
6. Once launched, click on "My Projects" in the main menu 
7. Click browse and navigate to the GeoTwinUE folder within the repository folder 
8. Open the GeoTwinUE.uproject to launch the project in the Unreal Engine Editor 
9. Open the “Content Drawer” and double click “BP_TestActor” to open its blueprint 
10. On the left side of the screen, click on the variable “File Path” and in the right window paste the copied file path in Step 3 into the “Default Value” 
11. Save the blueprint and press compile in the top left corner 

By default, this is empty. If unchanged it will generate a mock map. 


## Usage
1. Launch Unreal Engine 5.7.2 
2. Once launched, click on "My Projects" in the main menu
3. Click browse and navigate to the GeoTwinUE folder within the repository folder
4. Double click the GeoTwinUE.uproject to launch the project in the Unreal Engine Editor 
5. Press the green arrow play button at the top of the window to start the game application

## Authors and acknowledgment
### Developers
* Layer 1 OSM Parsing - Kyle Piaza-Nickson
* Layer 2 Feature Extraction - Eman Naveed
* Layer 3 Generation - Daljit Dhillon 
* Layer 4 Interaction - Charlotte Lam

### Clients/Product Owners
* Carlos Matos
* Barreiro Nuno

## License
All C++ Source code is open source but should be attributed to our developers. All Blueprints and Content (Including starter, templates and custom created) used from UE5 are licensed technology licensed by Epic Games. If this is distributed then royalties may apply under the following [agreement](https://www.unrealengine.com/en-US/eula/unreal). 

