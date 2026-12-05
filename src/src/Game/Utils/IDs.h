#include "Core/Utils/SkaConstants.h"

#define TAILLEBLOC 48 //Taille d'un bloc dans le chipset du monde courant

#define BATTLE_START_TICKS 1000

#define GUI_DEFAULT_DISPLAY_PRIORITY 32000
// The drawings from this priority are the interface : not zoomed with the world (the camera of the battles)
constexpr int WorldInterfacePriority = GUI_DEFAULT_DISPLAY_PRIORITY - 10;
// Drawings over the world, zoomed with it (ex : the damage of the battles)
constexpr int WorldOverlayPriority = GUI_DEFAULT_DISPLAY_PRIORITY - 50;
// The drawing order of the world, from the bottom : the flat tiles of the maps (grounds, carpets), then the characters on
// the ground and the standing tiles of the maps (their depth : the property "base" of the tileset, ska TileProperties ;
// a lamp, a tree, a building, its roof included, are drawn at the base line of their object) sorted together by their
// ground line : a character by its feet (the bottom of its hitbox), a standing object by the middle of the block it
// stands on (TopLayerPriority : a character on the row behind it is hidden by it, on its block or in front of it, drawn
// over it), then the characters in the air (ex : flying, AirHeight pixels high or more : over the highest objects, a building of 5
// rows ; sorted by their ground line). A bird coming down under AirHeight is sorted on the ground : behind a tree top.
// A hop stays on the ground.
constexpr int TopLayerPriority = 24;
constexpr long AirHeight = 260;
constexpr int AirPriority = 25000;
// The fog and the weather : over the world, zoomed with it (they cover the whole screen whatever the zoom)
constexpr int FogPriority = WorldOverlayPriority - 2;
// The light of the map (ska::LightMap) : over the ground, the characters and the top layer, under the fog and the weather
constexpr int LightMapPriority = WorldOverlayPriority - 3;
// The silhouettes of the characters hidden behind the objects of the map (SilhouetteSystem) : over the world, under its
// light
constexpr int SilhouettePriority = WorldOverlayPriority - 4;
constexpr int WeatherPriority = WorldOverlayPriority - 1;
// The dust at the feet of the player (WalkFeelSystem) : over the characters, under their silhouettes and the light
constexpr int WalkDustPriority = WorldOverlayPriority - 5;
// The projectiles of the skills : zoomed with the world (under WorldInterfacePriority), over their trails (GUIBattle,
// WorldOverlayPriority)
constexpr int SKILLS_DEFAULT_DISPLAY_PRIORITY = WorldOverlayPriority + 1;

#define DEFAULT_BGM "./Music/Greencity.mp3"
