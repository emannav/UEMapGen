# CS4825_202526_UE

## Description
An Unreal Engine 5 (UE5) project that displays the capabilities of the custom made plugin GeoTwin. GeoTwin allows the user to download OpenStreetMap (OSM) data and generate it during runtime as an explorable map. 

## Visuals
Depending on what you are making, it can be a good idea to include screenshots or even a video (you'll frequently see GIFs rather than actual videos). Tools like ttygif can help, but check out Asciinema for a more sophisticated method.

## Installation
### Installing project dependencies
1. Clone the repository into a local folder by running the following in a command window: "git clone https://gitlab.cim.rhul.ac.uk/uyac001/cs4825_202526_ue.git"
2. Download the Epic Games Launcher [here](https://www.epicgames.com/site/en-US/home)
3. Use the Epic Games Launcher to download version 5.7.2 of Unreal Engine
4.	Download the Microsoft Visual Studio installer [here](https://visualstudio.microsoft.com/downloads/), during the process install the following dependencies:
    * .NET Desktop Development
    * Desktop development with C++
    * WinUI application development
    * Game development with C++
 
5.	Copy the version selector from the following path: <br>
 Program files -> Epic Games ->Launcher -> Binaries -> Win 64 
6.	Paste the version selector in the following path: <br>
 Program files -> Epic Games -> UE5.7 -> Engine -> Binaries -> Win64
7.	Run the UE version selector
8.	Navigate to the GeoTwinUE folder within the repository folder
9.	Right click the "GeoTwinUE.uproject" file and click "Generate Visual Studio project files", you may need to click "show more options" before this is visible. This should generate the "GeoTwin.sln" file
10. Open the GeoTwin.sln file in Visual Studio
11. In the solution explorer window click on "GeoTwinUE (Visual Studio 2022)"
12. Click "build" at the top of the window, followed by "Build GeoTwinUE" to build all the project files


### Using OSM data
In order to use data from OpenStreetMaps (OSM) please follow the instructions below before running the application: <br>

1. 

## Usage

1. Launch Unreal Engine 5.7.2 
2. Once launched, click on "My Projects" in the main menu
3. Click browse and navigate to the GeoTwinUE folder within the repository folder
4. Open the GeoTwinUE.uproject to launch the project in the Unreal Engine Editor 
5. One open press the green arrow play button at the top of the window to start the game application

## Roadmap
* release-2.0 : Lidar Data integrated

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

