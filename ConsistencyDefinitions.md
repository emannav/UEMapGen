# GeoTwin – Development Contracts
---

## 1. Data Contracts (MUST NOT CHANGE WITHOUT DISCUSSION)

### OSMTypes (`OSMTypes.h`)
These represent **raw source data**.

- `FOSMNode`
  - `Id` — unique node identifier from OSM
  - `Latitude` — geographic latitude
  - `Longitude` — geographic longitude

- `FOSMWay`
  - `Id` — unique way identifier from OSM
  - `NodeIds` — ordered list of node references
  - `Tags` — raw key/value OSM tags (unchanged)

**Rules**
- Structs must reflect OSM data truthfully.
- No interpretations at all.

---

### FeatureTypes (`FeatureTypes.h`)
The **processed and engine suitable features**.

- `FBuildingFeature`
  - `SourceId` — OSM Way ID
  - `Footprint` — closed 2D polygon (expaned under Geometry Rules)
  - `HeightMeters` — parsed building height
  - `Tags` — raw OSM tags

- `FRoadFeature`
  - `SourceId` — OSM Way ID
  - `Centerline` — open 2D polyline
  - `WidthMeters` — parsed road width
  - `Tags` — raw OSM tags

**Rules**
- Feature structs are what binds parsing/generation/UI together.

---

## 2. Coordinates

All feature geometry uses **local XY space in METERS**.

- X axis: East&West
- Y axis: North&South
- Z axis: Up (unused currently; but will provide verticality)

**Rules**
- Footprint and centreline must follow the above rules.

---

## 3. Geometry Rules

### Buildings
- `Footprint` must be a **closed polygon** i.e. last point connects with first
- No self-intersections (do your best regarding this)
- Represents a filled 2D area

### Roads
- `Centerline` must be an **open polyline**
- Minimum 2 points
- Must NOT be closed

**Rules**
- Geometry validation IS A PART OF feature extraction (not generation/UI).
- Downstream systems assume these rules are upheld.

---

## 4. Tag Rules

- `Tags` maps CONTAIN **raw OSM tags**
- Keys are CASE SENSITIVE (OSM standard: lowercase)
- No renaming or normalisation

### Commonly expected tags
- Buildings: `building`, `name`, `height`, `building:levels`
- Roads: `highway`, `name`, `lanes`

**Rules**
- UI and debugging tools RELY on consistent tag keys.
- Missing tags are acceptable; renamed tags are not.

---

## 5. Source Identity (`SourceId`)

- `SourceId` ALWAYS refers to the **original OSM Way ID**
- Must be stable across multiple generations
- Must never be an array index or random value (except in MockFeatures)

**Rules**
- MockFeatures may use arbitrary IDs; real data MUST NOT.

---

## 6. WorldGenerator Integration Point

- `AWorldGenerator::Generate()` is the **single entry point** for generation
- All systems eventually route through this actor

**Rules**
- Do NOT rename or bypass this entry point.
- Extend functionality via properties, NOT parallel entry points.

---

## 7. Feature Metadata for Interaction (UI Safety)

All generated feature actors MUST attach a metadata component containing:
- `SourceId`
- `Tags`
- Feature type (building / road)

**Rules**
- UI and selection systems depend on consistent metadata.
- Visual changes must not remove or invalidate metadata.

---

