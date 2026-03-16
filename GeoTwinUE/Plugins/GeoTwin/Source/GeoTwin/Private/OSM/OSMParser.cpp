#include "OSM/OSMParser.h"

#include "ThirdParty/tinyxml2/tinyxml2.h"
#include "ThirdParty/tinyxml2/tinyxml2.cpp"
#include "OSM/OSMTypes.h"

using namespace tinyxml2;

// Reads the doc
static bool LoadDocument(const FString& FilePath, XMLDocument& Doc, FString& OutError)
{
    const FTCHARToUTF8 Utf8Path(*FilePath);

    const XMLError Result = Doc.LoadFile(Utf8Path.Get());
    if (Result != XML_SUCCESS)
    {
        OutError = FString::Printf(TEXT("Failed to load OSM file: %s"), *FilePath);
        return false;
    }

    XMLElement* OsmRoot = Doc.FirstChildElement("osm");
    if (!OsmRoot)
    {
        OutError = TEXT("XML file does not contain an <osm> root element.");
        return false;
    }

    return true;
}

// Parse the nodes
static void ReadNodes(XMLElement* OsmRoot, TMap<int64, FOSMNode>& OutNodes)
{
    OutNodes.Empty();

    for (XMLElement* NodeElem = OsmRoot->FirstChildElement("node");
        NodeElem != nullptr;
        NodeElem = NodeElem->NextSiblingElement("node"))
    {
        const XMLAttribute* IdAttr = NodeElem->FindAttribute("id");
        const XMLAttribute* LatAttr = NodeElem->FindAttribute("lat");
        const XMLAttribute* LonAttr = NodeElem->FindAttribute("lon");

        if (!IdAttr || !LatAttr || !LonAttr)
        {
            continue;
        }

        FOSMNode Node;
        Node.Id = IdAttr->Int64Value();
        Node.Latitude = LatAttr->DoubleValue();
        Node.Longitude = LonAttr->DoubleValue();

        OutNodes.Add(Node.Id, Node);
    }
}

// Parse the ways
static void ReadWays(XMLElement* OsmRoot, TArray<FOSMWay>& OutWays)
{
    OutWays.Empty();

    for (XMLElement* WayElem = OsmRoot->FirstChildElement("way");
        WayElem != nullptr;
        WayElem = WayElem->NextSiblingElement("way"))
    {
        const XMLAttribute* IdAttr = WayElem->FindAttribute("id");
        if (!IdAttr)
        {
            continue;
        }

        FOSMWay Way;
        Way.Id = IdAttr->Int64Value();

        // Read node references in order
        for (XMLElement* NdElem = WayElem->FirstChildElement("nd");
            NdElem != nullptr;
            NdElem = NdElem->NextSiblingElement("nd"))
        {
            const XMLAttribute* RefAttr = NdElem->FindAttribute("ref");
            if (RefAttr)
            {
                Way.NodeIds.Add(RefAttr->Int64Value());
            }
        }

        // Read tags
        for (XMLElement* TagElem = WayElem->FirstChildElement("tag");
            TagElem != nullptr;
            TagElem = TagElem->NextSiblingElement("tag"))
        {
            const XMLAttribute* KAttr = TagElem->FindAttribute("k");
            const XMLAttribute* VAttr = TagElem->FindAttribute("v");

            if (KAttr && VAttr)
            {
                Way.Tags.Add(
                    UTF8_TO_TCHAR(KAttr->Value()),
                    UTF8_TO_TCHAR(VAttr->Value())
                );
            }
        }

        OutWays.Add(MoveTemp(Way));
    }
}

// Essentially the launcher
bool UOSMParser::ParseOSMFile(
    const FString& FilePath,
    TMap<int64, FOSMNode>& OutNodes,
    TArray<FOSMWay>& OutWays,
    FString& OutError)
{
    OutNodes.Empty();
    OutWays.Empty();
    OutError.Empty();

    XMLDocument Doc;
    if (!LoadDocument(FilePath, Doc, OutError))
    {
        return false;
    }

    XMLElement* OsmRoot = Doc.FirstChildElement("osm");
    if (!OsmRoot)
    {
        OutError = TEXT("Missing <osm> root element.");
        return false;
    }

    ReadNodes(OsmRoot, OutNodes);
    ReadWays(OsmRoot, OutWays);

    return true;
}



