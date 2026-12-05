#pragma once
#include "../Mobs/WildPokemonComponent.h"
#include "../Control/Endurance.h"
#include <chipmunk/chipmunk.h>
#include <utility>
#include <array>
#include <map>
#include <tuple>
#include <vector>
#include <string>
#include "Chunks/Painted.h"
#include <tuple>
#include "../../Graphic/ScreenFade.h"
#include <memory>
#include <optional>
#include "Core/ECS/Basics/Script/ScriptRunner.h"
#include "Core/State/StateBase.h"
#include "Core/Inputs/System/InputSystem.h"

#include "Graphic/System/CameraSystem.h"
#include "../Data/SavegameManager.h"
#include "../Mobs/MobSpawner.h"
#include "WorldImpl.h"
#include "WorldStreamer.h"
#include "ChunkEntities.h"
#include "Core/Rectangle.h"
#include "Audio/Music.h"
#include "../../Gameplay/PokemonGameEventDispatcher.h"
#include "Graphic/System/JumpAnimationStateMachine.h"
#include "Physic/SpaceCollisionEventSender.h"
#include "Base/Patterns/SubObserver.h"
#include "Graphic/Polygon.h"
#include "Core/ECS/EntityLocator.h"
#include "Scripting/EntityHandles.h"
#include "Graphic/SDLSurface.h"
#include "../Data/Bag.h"
#include "../Data/Carnet.h"
#include "../Data/ChoicePrompt.h"
#include "../Data/ScreenModel.h"

namespace ska {
	namespace scripting {
		class ScriptVM;
		class EngineModule;
	}
}
struct GameScriptModules;
class Walker;
class Peddlers;
class Storm;
class Roof;
class Haunt;
class Charge;
class BattleRules;
class BattleStage;

// End of a battle
struct BattleResult {
	bool won = false;
	// The player left the arena (neither won nor lost)
	bool fled = false;
	// The Pokemon of the player : its index in the team (-1 : not from the team), its hit points left
	int teamIndex = -1;
	int hpLeft = 0;
	// Its species and its maximum of hit points in the battle (it may evolve in the outro : the hit points it lost are kept)
	int monster = 0;
	int maxHp = 0;
	// Experience won
	int experience = 0;
};
#include "Game/Graphic/DebugDrawer.h"

namespace ska {
	namespace cp {
		class SpaceSystem;
	}
	class IniReader;
	class CameraSystem;
	class Window;
	class ShadowSystem;
	class GraphicSystem;
	class Ticked;
	class StateHolder;
	class Space;
}
class CustomEntityManager;
struct ArrivalComponent;

namespace borders {
	class Borders;
}

class WorldState : 
	public ska::StateBase,
	public MobSpawner,
	public ska::SubObserver<ska::GameEvent> {

public:
	WorldState(CustomEntityManager& data, PokemonGameEventDispatcher& pged, Settings& settings);
	WorldState(const WorldState&) = delete;
	WorldState& operator=(const WorldState&) = delete;

	~WorldState() override;

	int spawnMob(ska::Rectangle pos, unsigned int rmin, unsigned int rmax, unsigned int nbrSpawns, ska::IniReader* dataSpawn, std::optional<float> heading = std::nullopt) override;
	// A wild Pokemon on a block of the map, with its attitude ("aggressive", "fearful", "passive"), its walk (pathType 1 :
	// it wanders), how long it stays before it flies away (a bird)
	ska::EntityId createWild(int monster, int level, int pathType, const std::string& attitude, ska::Point<int> block, std::optional<int> stay);
	// A wild Pokemon arrives near the player at the next frame, as the rules want it (flying in, out of a hideout, walking
	// in) : the scripts (Battle.spawnWild ; the rules are scripts, not called while a script runs). False : no player
	// grade : its grade ("alpha"...), "" : rolled as for any wild Pokemon
	bool spawnWild(int monster, int level, const std::string& grade = "");
	// A guardian of a lair (Battle.guard : Levels/lair.miniska) : a wild Pokemon of a grade on its block, passive, it stays
	// there (it never leaves the map : DespawnSystem, ChunkEntities) ; its level the level given plus the levels of its grade
	void guard(int monster, int level, const std::string& grade, ska::Point<int> block, const std::string& lair = {});
	// The guardian of a lair is there (on the map, or asked to be placed)
	bool guarded(const std::string& lair);
	// The same, of an attitude (Battle.ambush)
	void ambush(int monster, int level, const std::string& grade, const std::string& attitude, ska::Point<int> block);
	// The verbs of the arrivals (Data/Battle/arrivals.miniska ; Battle.land, Battle.emerge, Battle.walkIn). False : no player.
	// A bird flies in from out of the screen (beyond the block, seen from the player) and lands on the block ; it flies away
	// after "stay" ms (0 : it stays)
	bool land(int monster, int level, const std::string& attitude, ska::Point<int> block, int stay);
	// The hideout rustles "rustle" ms, then the Pokemon hops out of it onto the block. "effect" : what the hideout throws
	// while it rustles ("leaves", "dust" : a rock, "splash" : the water)
	bool emerge(int monster, int level, const std::string& attitude, ska::Point<int> hideout, ska::Point<int> block, int rustle, const std::string& effect);
	// The leaves of a tree rustle "rustle" ms, then the Pokemon comes down from them on a silk thread onto the block
	// (under the tree)
	bool drop(int monster, int level, const std::string& attitude, ska::Point<int> leaves, ska::Point<int> block, int rustle);
	// It walks in from out of the screen (no room for it : false)
	bool walkIn(int monster, int level, const std::string& attitude);
	// The script of the arrivals that do not walk in : the spawner starts it
	static constexpr auto PaintedFile = "./Levels/painted.miniska";
	static constexpr auto StartFile = "./Levels/start.miniska";
	static constexpr auto BrazierFile = "./Levels/brazier.miniska";
	static constexpr auto ShrubFile = "./Levels/shrub.miniska";
	static constexpr auto InkFile = "./Levels/ink.miniska";
	static constexpr auto CrackFile = "./Levels/crack.miniska";
	static constexpr auto FactionFile = "./Levels/faction.miniska";
	static constexpr auto FossilFile = "./Levels/fossil.miniska";
	static constexpr auto PeakFile = "./Levels/peak.miniska";
	static constexpr auto CrevasseFile = "./Levels/crevasse.miniska";
	static constexpr auto LeavesFile = "./Levels/leaves.miniska";
	// The people of the world : villagers, residents (Levels/people.miniska)
	static constexpr auto PeopleFile = "./Levels/people.miniska";
	// The scripts of the chunks compiled (onEventUpdate, once)
	bool m_scriptsPrepared = false;
	static constexpr auto SurfFile = "./Levels/surf.miniska";
	static constexpr auto RackFile = "./Levels/rack.miniska";
	static constexpr auto ArrivalsFile = "./Data/Battle/arrivals.miniska";
	static constexpr auto CarnetFile = "./Data/Carnet/carnet.miniska";
	// An arrival is over (ArrivalSystem) : the wild Pokemon on its block
	void wildArrived(const ArrivalComponent& arrival);
	// A wild bird flies away (its stay is over, a fearful one sees the player) : a drawing flies off, the wild Pokemon goes
	void takeOff(ska::EntityId wild);
	// The birds fly in from this far (blocks) and this high (pixels : over the highest buildings, the air of the drawing)
	static constexpr float FlightDistance = 13.F;
	static constexpr int FlightHeight = 280;

	const ska::EntityLocator& getEntityLocator() const;
	// The entities given to the scripts (handles)
	const ska::scripting::EntityHandles& getEntityHandles() const { return m_entityHandles; }
	ska::TileWorld& getWorld();
	SavegameManager& getSaveGame();
	// Items and money of the player
	Bag& getBag() { return m_bag; }
	// The Carnet of the trainer (Data/Carnet.h) : a species seen on the screen (CarnetSystem), fought (a battle starts), caught
	// (in the team : after each battle, a Pokemon given by a script). A new stage : its notice (CarnetNotice) and the script
	// of the pages (Data/Carnet/carnet.miniska, "stage", <species>, <seen|fought|caught>)
	Carnet& getCarnet() { return m_carnet; }
	void carnetSee(int species, int level);
	void carnetFight(int species, int level);
	void carnetSyncTeam(bool given = false);
	// What the trainer holds (TrainerThings.h) : given now, or as its save says (a trainer just created)
	void give(const std::string& thing);
	void equipTrainer();
	// The player is on the water ; in the boat of the Marees (Levels/surf.miniska), not on a Pokemon
	// The characters of the chunks whose name begins so : their names, their positions
	std::vector<std::pair<std::string, ska::Point<float>>> charactersNamed(const std::string& prefix);
	// The biome of a block : 0 meadow, 1 woods, 2 snow, 3 desert, 4 sea ; -1 : indoors, another world
	int biome(int x, int y);
	// In the safe area of a village (outdoors : the box of its buildings and yards, a margin around ; encounters.miniska villageMargin) :
	// no wild Pokemon appears there nor walks in
	bool inVillage(int x, int y);
	// The trainer on a peak (Places::peaks : its land, -1 : none) ; a climb there needs the crampons (item 51 in the bag) :
	// false, refused (told once in a while : Levels/peak.miniska ice)
	int onPeak();
	bool mayClimb();
	CustomEntityManager& entities() { return m_entityManager; }
	// The trainer holds that thing ("brush", "carnet" : TrainerThings.h)
	bool holds(const std::string& thing);
	// The start of a new game goes on (Levels/start.miniska : depart_ouvert, not yet depart_fini ; the saves from before it have a team)
	bool starting();
	// A healing centre entered : its rack of canvases (Levels/rack.miniska)
	void placeRack();
	// The share of the safe area of the village of a block that is painted (percents ; -1 : not in a village)
	int villagePainted(int x, int y);
	// Paints around a block of the world (outdoors), at once
	void paintAt(int x, int y, float radius);
	// On its water Pokemon or in its boat : what Levels/surf.miniska put the player on (not the blocks around : against a bank, the middle of their
	// block can be over the water)
	bool afloat();
	bool boating();
	// The Pokemon of the team that fights now (its place) : the first able one ; on the water, without the boat, the first able one that
	// swims or flies (none : no fight)
	std::optional<int> fighterIndex();
	static bool swims(int species);
	static bool flies(int species);
	// It never leaves the water : a Water type ([Description] lives=both : on the land too)
	static bool waterOnly(int species);
	bool holdsCarnet();
	bool holdsBrush();
	// The trainer runs (its RunnerComponent : TrainerThings.h)
	bool trainerRuns();
	// Running is loud (Data/Battle/encounters heard) : the sight of a wild Pokemon toward the trainer, its own one (blocks) farther while the
	// trainer runs in a zone well above its team ; refreshed twice a second
	int heardFar(int sight) const;
	// A wild Pokemon walks to or from the trainer by its attitude (Data/Battle/encounters.miniska reactStep, flightSight) ;
	// "sight" : how far an aggressive one sees (blocks)
	void react(GridMovementComponent& grid, WildPokemonComponent::Attitude attitude, ska::EntityId trainer, int sight);
	void refreshHeard(unsigned int ellapsedTime);
	// The new stages since the last call (the notices to show)
	std::vector<std::pair<int, Carnet::Stage>> takeCarnetNews();
	ska::cp::Space& getSpace();
	// Runs the skalang scripts started by the script triggers
	ska::ScriptRunner& getScriptRunner();
	ska::scripting::ScriptVM& getScripts();
	// Camera of the map
	ska::CameraSystem& getCamera() { return *m_cameraSystem; }
	// Zoom of the camera on the map : close to the player, as the classic games (about 17 x 10 blocks). 4 / 3 : a pixel of
	// the 16 px tiles (enlarged 3 times in the 48 px chipsets) is 4 pixels of the screen, all of the same size
	static constexpr float MapZoom = 4.F / 3.F;
	// The map is a floor of a dungeon (World/Dungeon) : the camera holds on its rooms, the room the player is in as high as the screen
	bool dungeon() const;
	// Which one ("arbre", "grotte", "forge", "atelier" : World/Dungeon), "" : not in a dungeon
	std::string dungeonKind() const;
	float mapZoom() const;
	// What stands anchored there (a door, a hedge, a rock), as a whole block (its body is its feet only : one would walk above it in a
	// doorway), around a box (pixels)
	std::vector<cpBB> postsNear(const cpBB& box);
	// The room of a dungeon a point is in (pixels), the one the camera shows (between two of them while it goes)
	static constexpr int RoomPixelsX = 17 * 48;
	static constexpr int RoomPixelsY = 13 * 48;
	static ska::Point<int> RoomOf(float x, float y) { return { static_cast<int>(x) / RoomPixelsX * RoomPixelsX, static_cast<int>(y) / RoomPixelsY * RoomPixelsY }; }
	ska::Rectangle roomArea() const { return m_roomArea; }
	void setRoomArea(const ska::Rectangle& area) { m_roomArea = area; }
	// The wild Pokemon in a rectangle of blocks
	int wildIn(const ska::Rectangle& blocks);
	// The fade of the map changes
	ScreenFade& getFade() { return m_fade; }
	// A map about to be entered at a position (pixels, in it) can be entered without holding the frame (WorldStreamer::prepare)
	bool prepareMap(const std::string& map, ska::Point<int> position);
	// Battle rules and AI (scripts)
	BattleRules& getBattleRules();
	// The level of the first Pokemon of the team able to fight (1 : none)
	int teamLevel();
	// The block of the world of the village where the game starts ([World] town_x, town_y of the save, written when its
	// world is generated ; an older save : the middle of the world) : the farther from it, the stronger the wild Pokemon
	ska::Point<int> townBlock();
	// The battle going on (StateFight), else nullptr : the scripts act on it (Battle.announce)
	void setBattleStage(BattleStage* stage) { m_battleStage = stage; m_challenged = stage == nullptr ? std::nullopt : m_challenged; }
	// The one a fight is about to be against, or is against : nothing takes it off the map (a fight against nobody never starts)
	void setChallenged(ska::EntityId opponent) { m_challenged = opponent; }
	std::optional<ska::EntityId> challenged() const { return m_challenged; }
	BattleStage* battleStage() { return m_battleStage; }
	// A choice asked by a script (GameDialog.select), drawn by PromptBox
	ChoicePrompt& prompt() { return m_prompt; }
	// The player walked by the tools
	// The trainer answers to the keys : no message, no menu, no fight
	bool playerFree();
	Walker& walker() { return *m_walker; }
	// The screen described by a script (game.screen), drawn by ScriptScreen
	Ui::ScreenModel& screen() { return m_screen; }
	// What the verbs of game.screen act on : the screen of the scripts, a piece of the interface while its script lays it out
	Ui::ScreenModel& screenTarget() { return m_screenTarget != nullptr ? *m_screenTarget : m_screen; }
	void setScreenTarget(Ui::ScreenModel* target) { m_screenTarget = target; }
	// The last Pokemon caught went to the PC, the team was full
	void setBoxed(bool boxed) { m_boxed = boxed; }
	bool boxed() const { return m_boxed; }
	Settings& getSettings() { return m_settings; }
	// A screen is open (ScriptScreen), a dialog is shown (DialogBox) : they hold the controls of the trainer
	// (HoldPlayerControls)
	void setMenuOpen(bool open) { m_menuOpen = open; }
	bool menuOpen() const { return m_menuOpen; }
	void setDialogOpen(bool open) { m_dialogOpen = open; }
	bool dialogOpen() const { return m_dialogOpen; }
	// The keys move the trainer (its controls are not held : no menu, no dialog, no battle)
	bool trainerControlled();

	// End of a battle : its result is given to the scripts waiting for it (Battle.start), and to the hooks
	// ("battle.won", "battle.lost", with the player)
	void battleEnded(const BattleResult& result);
	// Starts the hooks of an engine event about the player (nothing when there is no player)
	void emitPlayerHook(const std::string& event);
	unsigned int battles() const { return m_battles; }
	bool lastBattleWon() const { return m_lastBattleWon; }
	bool lastBattleFled() const { return m_lastBattleFled; }

	bool loadedOnce() const;
	std::vector<ska::IniReader>& getMobSettings() override;
	int commonness(int monster) override;

	// Name of the current map (the chunk of the player outdoors, ex : "w_5_4")
	std::string getMapName() const;
	// The tiles of the chunk of a block (their texture, their clips : the battleground of a clash is drawn with them)
	const ska::Tileset& getTileset(ska::Point<int> block) const { return m_streamer->tilesetAt(block); }
	// The block of the world of the first block of a map of the world the player is in ((0, 0) for another map)
	ska::Point<int> originOf(const std::string& map) const { return m_streamer->originOf(map); }
	// The time played (ms : the clock the chunks are dated with) ; the borders of the painted world (none : no infinite world)
	long long played() const;
	const borders::Borders* bordersOf() const;
	// A step of the chunks around the player (StateMap) : the ones to come, the ones to leave
	void updateStreaming(unsigned int ellapsedTime);
	// Saves the game : the player (its map, its block in it), the variables, the entities of the chunks
	void saveGame();
	// The tools (Save.snapshot, Save.restore : a clean state for each case, tools/warm.py) : the save as it is now, kept aside under a
	// name (its folder but its world : <save>.snapshots/<name>) ; put back, read again in place (the variables, the trainer, the bag, the
	// Carnet, the team, the PC, the painted world, the storm, the palette, the characters and wild Pokemon kept with the chunks). False : none
	bool snapshot(const std::string& name);
	bool restore(const std::string& name);
	// What the feet are on outdoors (WorldStreamer::footingAt : 0 the ground, 1 the ice of a massif, 2 a snowdrift)
	int footing(int x, int y);
	// The chunks' characters of a restore not put back yet (at the next step)
	bool restoring() const { return !m_chunksToRestore.empty(); }

	// A character of the map (Character.addCharacter) : it belongs to its chunk (ChunkEntities)
	ska::EntityId addCharacter(int sprite, ska::Point<int> block, const std::string& name, const std::string& script, std::vector<std::string> arguments);
	// Nothing pushes it any more (Character.anchor)
	void anchor(ska::EntityId entity);
	// An entity leaves the map, its physics bodies freed
	void removeCharacter(ska::EntityId entity);
	// Its physics bodies leave the map (freed at a next step, once no system has it) : for an entity about to be removed
	void releaseBodies(ska::EntityId entity);
	// The music of the map (a clash plays its own one, then this one again)
	ska::Music& getWorldMusic() { return m_worldBGM; }

	bool spawnWildNow(int monster, int level, const std::string& grade);
	std::vector<std::tuple<int, int, std::string>> m_wildToSpawn;
	// The species that have data (Data/Monsters/<id>.ini), where they live (its data read once)
	struct Species {
		int id = 0;
		std::string type1, type2;
		// Its official rate (Data/Battle/spawns.ini, hundredths of a percent ; 0 : never met), the level it is found from
		int rate = 0;
		int from = 0;
	};
	const std::vector<Species>& species();
	std::vector<Species> m_species;
	// The species that live in a place beside the ones of its chunk, their weights : asked once (biome, level, shore)
	std::map<std::tuple<int, int, bool>, std::vector<std::pair<int, int>>> m_habitats;
	// Water or the burrows of a dry bed around a block ; the species that comes there in the place of the one drawn
	bool shore(ska::Point<int> block);
	int drawSpecies(int drawn, int level, ska::Point<int> block);
	const std::vector<std::pair<int, int>>& habitat(int biome, int level, bool near);
	// The few of them that are there in this season (Data/Battle/encounters.miniska castSize) : the same ones in all a square of 2 x 2 regions
	std::vector<std::pair<int, int>> cast(ska::Point<int> block, int biome, int level, bool near, std::optional<chunks::Season> as = {});
	// How often each species is met (its data read once)
	std::map<int, int> m_commonness;
	// The world painted, when it was saved last (ms)
	chunks::Painted m_painted;
	unsigned int m_paintedAge = 0;
	// The region the player is in, the share of it told to the script last, when it was counted (ms), changed since
	std::pair<int, int> m_paintedRegion{ -1, -1 };
	bool m_spawnsHeld = false;
	int m_paintedTold = 0;
	unsigned int m_paintedCount = 0;
	bool m_paintedChanged = false;
	std::optional<std::pair<std::string, std::string>> m_title;
	std::string m_chunksToRestore;
	bool m_onCrevasse = false;
	void updatePainted(unsigned int ellapsedTime);
	void savePainted();
	// The size of each grade met (percent)
	std::map<std::string, int> m_gradeScales;
	// How far an aggressive wild Pokemon of a level sees the player, asked as it is spawned (encounters.miniska sight)
	// How far an aggressive wild Pokemon sees, by its level and its place (asked before a script places it : WorldState::createWild)
	std::map<std::pair<int, int>, int> m_sights;
	struct Guard { int monster; int level; std::string grade; ska::Point<int> block; std::string attitude = "passive"; std::string lair; };
	ska::Rectangle m_roomArea{};
	std::vector<Guard> m_guardsToPlace;
	// One wild Pokemon near a point (the player) : as its arrival wants it (the script of the arrivals) ; walking in, between
	// rmin and rmax pixels away
	bool spawnOne(int idMob, int level, int pathType, ska::Point<int> near, float angle, unsigned int rmin, unsigned int rmax, const std::vector<unsigned int>& idBlocks, const std::string& forcedGrade = "");
	bool walkInAt(int idMob, int level, int pathType, const std::string& attitude, ska::Point<int> near, float angle, unsigned int rmin, unsigned int rmax, const std::vector<unsigned int>& idBlocks, ska::EntityId* created = nullptr);
	// A pack of "size" walks in : its leader (Grade::Leader) and its members around it, on a leash, the same attitude
	// The members of the pack of a wild Pokemon on a leash to its leader
	void linkPack(ska::EntityId wild);
	bool spawnPack(int idMob, int zoneLevel, int size, ska::Point<int> near, float angle, unsigned int rmin, unsigned int rmax, const std::vector<unsigned int>& idBlocks);
	std::optional<ska::Point<float>> playerPosition();
	// The invariant of the borders : the trainer never stays where it may not stand (WorldStreamer::standable) : whatever brought it there (a
	// warp, a jump, a script), it is put back on the last block it stood on
	void keepStanding();
	// The level of the zone of the player (the chunk it is in, the infinite world), 0 : none (a room, an old world)
	int zoneLevel();
	// The player is in the world outdoors (not in a room, a floor of a dungeon)
	bool outdoors();
	// What is painted of the infinite world, nullptr : all of it is (a room, a dungeon, a world that is not infinite)
	const chunks::Painted* painted();
	// A block of a room drawn as the world (0), a sketch (1), the bare paper (2) : Map.paperBlock (Levels/croquis.miniska), PaperLook ; kept by
	// map (its script places them again as it comes)
	void setPaperBlock(int x, int y, int state);
	const std::map<std::pair<int, int>, int>& paperBlocks() const;
	// The way home (Levels/home.miniska) : the chunk and the block in it, in front of the door of the workshop of the start village ; ""
	// when there is none (no infinite world)
	std::string homeMap() const;
	ska::Point<int> homeBlock() const;
	// The bare paper (World/Borders) of a block of the world, as drawn : WorldStreamer::paperKind, paperAlpha
	int paperKind(int x, int y) const;
	int paperAlpha(int x, int y, int i, int j) const;
	// The blocks around the player, or its region (<= 0), gain their colours : how much of the region is painted (percents)
	int paint(int radius);
	// A title over the map (Map.title : a masterpiece entered, a floor of it), shown by the banner of the zones (ZoneBanner) : its name, the line
	// under it ; taken once
	void title(std::string name, std::string line) { m_title = std::make_pair(std::move(name), std::move(line)); }
	std::optional<std::pair<std::string, std::string>> takeTitle() { return std::exchange(m_title, std::nullopt); }
	// All of a land painted (its masterpiece over : Levels/dungeon.miniska, Map.paintLand) : the cells painted ; indoors 0, painted as the
	// trainer is outdoors again (the game variable LandToPaint, 1 + the land)
	int paintLand(int land);
	static constexpr auto LandToPaint = "peindre_terre";
	int paintedPercent();
	// The tools (Map.quiet) : no wild Pokemon come of themselves (a scene of a case)
	bool spawnsHeld() const override { return m_spawnsHeld; }
	void holdSpawns(bool held) { m_spawnsHeld = held; }
	// Where a block of the world is (World/Borders) : the valley, a land, the Beyond, a Blank island (Borders::blankAt) ; a room, a world without
	// borders : a land. The brush paints more or less there, the wild Pokemon are calmer or fiercer (Data/Battle/encounters.miniska)
	enum class Place { Valley = 0, Land = 1, Beyond = 2, Blank = 3, Hole = 4 };
	Place placeAt(int x, int y);
	// The trainer stands in a blank hole (its fights : no fleeing, StateFight)
	bool inHole();
	// The run (its RunnerComponent : the first Croquis) works outdoors only in a region painted at least this much (percents ; trainerRuns)
	// The same one, changed by the storms
	chunks::Painted& paintedWorld() { return m_painted; }
	Storm& storm() { return *m_storm; }
	Roof& roofView() { return *m_roof; }
	// The room of the haunted cave played (World/Haunt)
	Haunt& haunt() { return *m_haunt; }
	Charge& charge() { return *m_charge; }
	// The pillars, the coils the spark is at (Levels/puzzles/spark) : the middle of their blocks (pixels)
	std::vector<ska::Point<float>> litPillars();
	// The tools : the blocks of an area the feet of the player can be on, from a block, by the pixel as the physics lets it (nothing pushed, no
	// block rounded : through a gap, if there is one)
	std::vector<ska::Point<int>> walkedBlocks(ska::Point<int> from, const ska::Rectangle& area);
	// The roof of a tower (World/Roof)
	bool roof() const;
	worldgen::Infinite* plan();
	int paintedBlocks() const { return m_painted.blocks(); }
	// The endurance of the trainer (Control/Endurance : its palette, PaletteGauge) ; the gait of its last step (GridMovementSystem : 0 still,
	// 1 walking, 2 running), read once by updateEndurance ; its palette shown (not full, a climb refused ; never indoors nor in a village)
	Endurance& endurance() { return m_endurance; }
	void trainerGait(int gait) { m_trainerGait = std::max(m_trainerGait, gait); }
	bool enduranceShown();
	// The carnet de route (Chunks/Journey) : what is painted around the player, a picture of width x height pixels, scale blocks a pixel ;
	// its name for the screens (Ui::MemoryPictures), "" : no infinite world. Indoors : around the last block outdoors (a room : its door)
	std::string journey(int width, int height, int scale);
	// The species met the least often where the player is (0 : none) : asks the rules, not in a step of a script
	int rarest();
	// From the player to the nearest envoy, in blocks
	std::optional<ska::Point<int>> nearestEnvoy();
	// The biome the player is in (0 meadow, 1 woods, 2 snow, 3 desert, 4 sea ; -1 : indoors)
	int biome();
	// The season of the region of the player (0 spring .. 3 winter), -1 : none (a room, an old world). The one chosen for a
	// region is the game variable season_<rx>_<ry> (1 + the season ; 0 : its own)
	int season();
	// From the player to the middle of the nearest region of a boss (WorldStreamer::nearestBoss), in blocks
	std::optional<ska::Point<int>> nearestBoss();
	// A block a wild Pokemon can stand on : no wall, nobody there, on land (water : the water, a swimmer)
	bool freeBlock(int x, int y, bool water = false);
	bool waterBlock(int x, int y) const;
	// The drawing of a wild Pokemon arriving or leaving (no physics body)
	ska::EntityId arrivalDrawing(int monster, ArrivalComponent arrival);
	// Another world (the outdoors from a door, a room) : the map, the block of the player in it (none : the one of the
	// save). The block of the player in the world is given
	ska::Point<int> reinit(const std::string& map, std::optional<ska::Point<int>> localBlock);

protected:
    virtual void afterLoad(ska::State* scene) override;
	virtual void beforeUnload() override;
	virtual void onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) override;
	virtual void onEventUpdate(unsigned int ellapsedTime) override;

private:
	bool onGameEvent(ska::GameEvent& ge);
	void beforeLoad(ska::State* lastState) override;

	bool m_loadedOnce = false;

	Settings& m_settings;

	SavegameManager m_saveManager;
	Bag m_bag;
	Carnet m_carnet;
	std::vector<std::pair<int, Carnet::Stage>> m_carnetNews;
	void carnetChanged(int species, Carnet::Stage stage);

	ska::Music m_worldBGM;

	ska::GraphicSystem* m_graphicSystem = nullptr;
	ska::ShadowSystem* m_shadowSystem = nullptr;
	
	PokemonGameEventDispatcher& m_eventDispatcher;
	CustomEntityManager& m_entityManager;
	ska::WalkAnimationStateMachine* m_walkASM = nullptr;
	
	ska::EntityLocator m_entityLocator;
	std::optional<ska::EntityId> m_challenged;
	// The safe areas of the villages by their cell (x0, y0, x1, y1 ; none : no village there), the margin
	std::map<std::pair<int, int>, std::optional<std::array<int, 4>>> m_villageAreas;
	std::optional<int> m_villageMargin;
	// The walk of the wild Pokemon (react), asked as the village margin, the trainer walking or running ; before : plain ones
	unsigned int m_chargeStep[2] = { 280, 280 };
	unsigned int m_flightStep[2] = { 280, 280 };
	int m_flightSight = 4;
	unsigned int m_villageCount = 0;
	ska::scripting::EntityHandles m_entityHandles;

	ska::TilesetCorrespondanceMapper m_correspondanceMapper;
	ScreenFade m_fade;
	// The map the world was entered by (then the map of the player : getMapName)
	std::string m_mapName;
	
	WorldImpl m_world;
	std::unique_ptr<ChunkEntities> m_chunkEntities;
	std::optional<ska::Point<int>> m_standing;
	// The last block outdoors the trainer stood on (the carnet de route indoors)
	std::optional<ska::Point<int>> m_journeyAt;
	Endurance m_endurance;
	int m_trainerGait = 0;
	bool m_enduranceSafe = true;
	// (The last time the ice was told, ms of the game)
	unsigned int m_iceTold = 0;
	// (The trainer was on a peak of the Beyond : its blizzard told as it steps onto one)
	bool m_blizzardTold = false;
	unsigned int m_clock = 0;
	void updateEndurance(unsigned int ellapsedTime);
	int m_heard = 100;
	unsigned int m_heardAge = 0;
	std::map<int, int> m_heardOf;
public:
	// The tools : the kept entities of the maps whose name starts so forgotten (Map.forget : maps written again under a game)
	void forgetMaps(const std::string& prefix) { m_chunkEntities->forget(prefix); }
private:
	std::unique_ptr<WorldStreamer> m_streamer;
	std::map<std::string, std::map<std::pair<int, int>, int>> m_paperBlocks;
	// The records of the entities were read from the save
	bool m_recordsLoaded = false;
	// The bodies to free : queued at this step, at the step before
	std::vector<std::size_t> m_released;
	std::vector<std::size_t> m_releasing;

	ska::CameraSystem* m_cameraSystem{};
	ska::Rectangle m_screenSize{};
	bool m_firstState{};

	ska::cp::SpaceSystem* m_spaceSystem = nullptr;
	std::unique_ptr<ska::cp::SpaceCollisionEventSender> m_collisionEventSender;
	
	ska::Polygon<int> m_posHeroPolygon;
	ska::Point<int> m_posHero;

	DebugDrawer m_debugDrawer;

	// skalang scripts (".miniska") : script VM and the functions given to the scripts
	std::unique_ptr<ska::scripting::ScriptVM> m_scripts;
	std::unique_ptr<ska::scripting::EngineModule> m_engineScriptModule;
	std::unique_ptr<GameScriptModules> m_gameScriptModules;
	std::unique_ptr<Walker> m_walker;
	std::unique_ptr<Peddlers> m_peddlers;
	std::unique_ptr<Storm> m_storm;
	std::unique_ptr<Roof> m_roof;
	std::unique_ptr<Haunt> m_haunt;
	std::unique_ptr<Charge> m_charge;
	std::unique_ptr<BattleRules> m_battleRules;
	unsigned int m_battles = 0;
	bool m_lastBattleWon = false;
	bool m_lastBattleFled = false;

	BattleStage* m_battleStage = nullptr;
	ChoicePrompt m_prompt;
	Ui::ScreenModel m_screen;
	Ui::ScreenModel* m_screenTarget = nullptr;
	bool m_boxed = false;
	bool m_menuOpen = false;
	bool m_dialogOpen = false;
};

