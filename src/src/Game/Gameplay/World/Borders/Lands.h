#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The lands of the painted world, as data (Data/World/lands.miniska : KEYS, SEASONS, AROUND, SEA, HOME, LIKE, the traits FACTION, OPEN, PLACE,
// OUTPOST, START ; read once at the start by who runs the scripts, World/Hooks/ScriptHooks : SetLandSetup ; without it, the base's four). Plain C++.
//
// The numbers : the lands 0 .. N - 1 (each a faction : the factions are the lands), then N the valley (and, of the dungeons, the tower), N + 1 the
// Beyond, N + 2 the paper. (The numbers of the lands : Data/World/lands.miniska KEYS.)
// The valley is a land of lands.miniska too (the base's "vallee", last in KEYS : FACTION false, OPEN, its seasons mixed : SEASONS -1), the one
// land with no faction : its number stays N, after the factions ; a layout may have none (LandSetup::valley empty : N is then no block's).
namespace borders {
	enum class Land : std::uint8_t {};
	// The most lands a world may have (the arrays kept by land)
	constexpr int MaxLands = 8;
	constexpr int MinLands = 1;
	// The base factions (the content a land borrows : its dungeons, their themes, its abilities, its Croquis... : Like) and the tower
	constexpr int BaseLands = 4;
	constexpr int BaseTower = 4;
	// The places that are no land of a faction have numbers of their own, after the most lands there may be : the valley (and the tower, the
	// faction of the dungeons of the Beyond), the Beyond, the paper ; the lands 0 .. N - 1 before them. A land added never moves them : the
	// numbers written in a world stay what they were (the design "lands as packs", stage 4)
	constexpr int ValleyNumber = MaxLands;
	constexpr int BeyondNumber = MaxLands + 1;
	constexpr int PaperNumber = MaxLands + 2;

	// Where the places are (Data/World/layout.miniska ; without it, the base's) : the valley around the start, the ring of the lands around it
	// cut by rays (the lands of LandSetup::around), the Beyond around all. Their sizes tried (blocks), how far their lines wave, what makes a
	// world good (World/Borders : Fit tries the shapes, keeps the best)
	struct LayoutSetup {
		// The land drawn as the wavy disc around the start (layout.miniska CENTER : its key, "" none) : the valley's number, -1 : none
		int center = ValleyNumber;
		// The radii of the valley tried, how far its edge waves (blocks), the least it may be bent to around the villages
		std::vector<int> valleys = { 170, 190, 210, 230 };
		double valleyWave = 24.;
		int valleyLeast = 110;
		// The outer radii of the ring tried, how far its edge waves (blocks), how far its rays wave (radians), the least depth of the ring
		std::vector<int> outers = { 540, 600, 660 };
		double outerWave = 40.;
		double rayWave = 0.12;
		int ringLeast = 220;
		// The rotations of the rays tried (a turn in so many)
		int rotations = 48;
		// What makes a world good : the land (percents, not water) of the valley, of each land, of the sea land
		int valleyLand = 60;
		int landShare = 30;
		int seaShare = 10;
		// (The coast of the sea land when it is an island, the sea it stands in : -1 the land share)
		int coastShare = 20;
		// The lands set apart, islands off a coast (not in the ring : LandSetup::around) : the land, the land of the ring it faces (or the
		// Beyond, BeyondNumber : an island out there, "distance" blocks at least past the outer edge of the ring). Its moat
		// (deep water around it, frozen in winter ; its ford on the side of the coast, shallow, dried in summer) is the way in
		struct Isle {
			int land;
			int coast;
		};
		std::vector<Isle> isles = { { 3, 1 } };
		// The radii of an island tried (its land, the moat around), how wide its moat, its ford (blocks), how far the island reaches into the
		// ring past its outer edge (the coast it faces, the moat its shore)
		std::vector<int> isleRadii = { 120, 140, 160 };
		int moat = 26;
		int ford = 6;
		int dip = 70;
		// The least land of an island (percents, not water)
		int isleLand = 45;
		int distance = 160;
	};

	// A kind of moat (EDGE "moat <kind>" : Data/World/moats/<kind>.ini, a pack adds its own) : the drawing of its obstacle (sheet : a sheet of
	// Sprites/Charsets, pnj<sheet>.png, its first frame ; or look=paper : its band bare paper, torn, as a hole), the season that opens its way
	// through (0 .. 3 : that way bare while its region is in that season ; a list : the season of each ford of the land, in the order of the
	// plan, again from the first past the last), how wide that way is (blocks) ; the water built in (season -1 : deep, frozen in winter ; its
	// ford, FORD wide, dried in summer)
	struct MoatKind {
		std::string name = "water";
		int sheet = 0;
		int season = -1;
		std::vector<int> seasons;
		bool paper = false;
		int way = 6;
		bool water() const { return season < 0; }
		// (The season that opens its ford "ford" of a land, 0 its first : the list's, again from its first)
		int seasonOf(const int ford) const { return seasons.size() > 1 && ford >= 0 ? seasons[static_cast<std::size_t>(ford) % seasons.size()] : season; }
	};

	// A kind of peak (PEAK "<kind>" in the file of a land : Data/World/peaks/<kind>.ini, a pack adds its own ; "snow" built in : under its
	// eternal snow, and a kind no pack in play brings ; SCRIPTING.md "The peaks") : its eternal snow or none (snow) ; a ring around its summit (ring : its radius, blocks ; 0 none ;
	// less room than ring_least : none), a band that is a wall (ring_width blocks, its line waving ring_wave of its radius) ; a stream from its
	// spring out of the ring to the band (stream : its length, blocks ; 0 none) that opens an arc of it (stream_opens : its half, blocks) while
	// the region of the spring is in its season (stream_season, 0 .. 3 ; never that season of that region of itself : as a moat) ; a pit near
	// the summit (pit : about the radius of its middle, a wall ; pit_rim : its rim walked on, wider ; pit_reach : how far from its middle a block
	// of it may be) ; its script, Levels/peaks/<kind>.miniska (the action key facing its band or its pit : "offer <x> <y>", the block faced ;
	// the cairn of its summit : "view" and "home", Levels/peak.miniska) ; its
	// textures (texture_band, texture_opened, texture_stream, texture_bed : Resources paths, 2 x 2 blocks, seamless) and colours (colour_edge,
	// colour_edge_light, colour_glow, colour_bank, colour_bank_light : "r g b") ; an ice cave under its snow, its crevasses near the summit
	// (cave : 1 ; the snow built in has one, a pack's kind none unless it says so ; its snow needed)
	struct PeakKind {
		std::string name = "snow";
		bool snow = true;
		bool cave = true;
		int radius = 0, least = 0, width = 5;
		double wave = 0.1;
		int stream = 0, opens = 4, season = 0;
		double pit = 0., rim = 0.;
		int pitReach = 7;
		std::string script;
		// (The band, the arc opened, the stream running, its bed dry)
		std::array<std::string, 4> textures;
		// (The edge of the band and the pit toward the ground, its light ; the glow along the band ; the banks of the stream, their light)
		std::array<std::array<std::uint8_t, 3>, 5> colours{};
		bool ring() const { return radius > 0; }
	};

	// A base faction (LIKE <number> in the file of a land : the content a land borrows ; Data/World/factions/<key>.ini, merged : the base's
	// and each pack's own ; SCRIPTING.md "The factions") : its number (0 .. BaseLands - 1 ; BaseTower : the towers of the Beyond) ; the kind
	// of its masterpiece (masterpiece : Data/Dungeons/<kind>.ini, Resources/Dungeon/<kind>.png) ; the abilities its two small dungeons give
	// (small : two of Levels/abilities.miniska : cut, break, dig, light, glide, spirits, climb, rod) ; the styles of the rooms of its dungeons
	// drawn at random (styles : six of corners, corridors, cave, partition, lake, colonnade) ; its key puzzles (key_small, key_big : by name,
	// Levels/dungeon.miniska) ; the traps of its rooms (traps : what Levels/trap.miniska is told) ; its masterpiece gives the harness of the
	// deep water (deep) ; the rank of its Carnet that gives the boat (boat : 0 none) ; its masterpiece a cave reached across a ford of the sea
	// (cave : World/Dungeon/Ford) ; the plan of its Croquis (croquis : a row each, croquis_bridges, croquis_easels, croquis_pots,
	// croquis_canvas, croquis_strokes : World/Dungeon/Croquis)
	struct FactionKind {
		std::string key;
		int number = -1;
		std::string masterpiece;
		std::array<std::string, 2> small;
		std::vector<std::string> styles;
		std::string keySmall, keyBig;
		int traps = 0;
		bool deep = false;
		int boat = 0;
		bool cave = false;
		std::vector<std::string> croquis;
		std::string croquisBridges;
		std::vector<std::pair<int, int>> croquisEasels;
		std::vector<std::array<int, 3>> croquisPots;
		std::pair<int, int> croquisCanvas{};
		int croquisStrokes = 1;
		// The look of its masterpiece (its kind) : the steps heard there ("wood", "stone"), the air of a cave heard, the fires heard (0 .. 1) ;
		// the backdrop of its battles, each part as Data/Battle/backdrop.miniska gives it to game.clash ("sky", "land", "air" : their values)
		std::string steps = "stone";
		bool stony = false;
		float fire = 0.F;
		std::vector<std::pair<std::string, std::vector<std::string>>> backdrop;
		// Each key of its file as written, in order (a key written again : a value more) : the keys above, and those the scripts read and the
		// generator does not (its texts, its type, its tools...: Map.faction, SCRIPTING.md "The factions")
		std::vector<std::pair<std::string, std::string>> values;
	};
	// The base factions in play, by number (none : no file of that number), read once from Data/World/factions as it is laid then
	// (SetLandSetup reads them again, after the packs are laid)
	const std::array<std::optional<FactionKind>, BaseTower + 1>& FactionKinds();
	inline const FactionKind* FactionKindOf(const int number) {
		const auto& kinds = FactionKinds();
		return number >= 0 && number <= BaseTower && kinds[static_cast<std::size_t>(number)] ? &*kinds[static_cast<std::size_t>(number)] : nullptr;
	}
	// The base faction whose masterpiece is of that kind (ex : the kind of a dungeon, WorldState::dungeonKind), none : nullptr
	inline const FactionKind* FactionOfKind(const std::string& kind) {
		for (const auto& faction : FactionKinds()) {
			if (faction && !kind.empty() && faction->masterpiece == kind) {
				return &*faction;
			}
		}
		return nullptr;
	}
	// Read again (what is wrong with them : an error each)
	std::vector<std::string> ReadFactionKinds();

	struct LandSetup {
		// (None until the data is read : Data/World/lands.miniska, World/Hooks/ScriptHooks ReadLandSetup ; the lands are data, never C++)
		// Their names in the data (the biomes of a land : Data/World/biomes.ini land=)
		std::vector<std::string> keys;
		// The season that opens the way into each (chunks::Season : 0 spring, 1 summer, 2 autumn, 3 winter ; two may share one)
		std::vector<int> seasons;
		// The lands around the valley, turning (a land between ray k and k + 1 : around[k] ; the neighbours meet at a crossing of both seasons, their Etude) ;
		// each land once, here or an island of the layout (LayoutSetup::isles)
		std::vector<int> around;
		// The lands of the rings past the first (borders::Plan::rings) or still to place there : those a save never placed in its ring nor as
		// islands (a pack added since : the gathering of the save's lands, World/Hooks/ScriptHooks UsePlaced) ; none in a world fitted now
		std::vector<int> outer;
		// The lands of a save whose files are not in play any more (a pack taken away : World/Hooks/ScriptHooks, BLANK) : their number kept, what
		// is written of them kept, the rest blank (no place of theirs, no goal of the route ; a Blank island's place : WorldState::placeAt)
		std::vector<int> blank;
		// The land that may be mostly water (its share of land wanted lower, its bank wet where the summer dries it), -1 : none
		int sea = -1;
		// The land whose masterpiece stands in the valley (the dungeon of the start), -1 : none
		int home = -1;
		// The base faction each land borrows what a pack does not give it (0 .. 3 : Data/World/factions)
		std::vector<int> like;
		// The place of each land of a faction (PLACE : "land", or "valley" : the brush and the boldness of the wild chromis of the valley there),
		// what the old map of its outpost shows (OUTPOST : "smalls" its small dungeons, "ways" the stones of its ways out) ; none : the base's
		std::vector<std::string> places;
		std::vector<std::string> outposts;
		// The edge of each land of a faction (EDGE : "paper", its paper and its Etudes ; "moat", a band of water around it, "moat <kind>" a band
		// of a kind of moat ; never both) ; none : an island's a moat, the others' the paper
		std::vector<std::string> edges;
		// The peak of each land of a faction (PEAK : "snow", under its eternal snow ; another kind, Data/World/peaks/<kind>.ini : PeakKind) ; none : the snow
		std::vector<std::string> peaks;
		// The kind of the peak of each land of a faction (its PEAK's), read by SetLandSetup
		std::vector<PeakKind> peakKinds;
		// The kind of the moat of each land of a faction (its EDGE's ; the paper, the water : the water's), read by SetLandSetup
		std::vector<MoatKind> moats;
		// The land with no faction, the valley (its key in KEYS, last ; "" : none) : walked with no tint (OPEN), its four seasons mixed, its
		// place the valley's (PLACE), its outpost's map its ways out (OUTPOST)
		std::string valley = "vallee";
		// The land the trainer wakes in (START : the start village, the workshop, the first Croquis) : the valley's number, or a land's
		int start = ValleyNumber;
		// Where they are
		LayoutSetup layout;
	};

	// The setup of the lands (the base's when none was set) ; set once, before the world is made (not while it is read)
	const LandSetup& Lands();
	// Checked (an error each ; none : set) ; a setup with errors is not set
	std::vector<std::string> SetLandSetup(LandSetup setup);
	// A kind of peak read from its file (Data/World/peaks/<name>.ini) ; what is wrong with it ("" : nothing)
	std::pair<PeakKind, std::string> ParsePeakKind(const std::string& name);

	inline int LandCount() { return static_cast<int>(Lands().keys.size()); }
	inline const LayoutSetup& Layout() { return Lands().layout; }
	inline Land LandOf(const int k) { return static_cast<Land>(k); }
	inline Land Valley() { return LandOf(ValleyNumber); }
	// A layout with a valley (a land with no faction), the land the trainer wakes in, the land of the disc around the start (-1 : none)
	inline bool HasValley() { return !Lands().valley.empty(); }
	inline int StartLand() { return Lands().start; }
	inline int CenterLand() { return Lands().layout.center; }
	inline Land Beyond() { return LandOf(BeyondNumber); }
	// The key of a land in the saves (Gameplay/Data/LandNames.h) : a land of a faction its KEYS, the valley's number its key ("vallee" with
	// none : the tower's), the Beyond "audela" ; and back (-1 : none)
	inline std::string KeyOf(const int land) {
		if (land >= 0 && land < LandCount()) {
			return Lands().keys[static_cast<std::size_t>(land)];
		}
		if (land == ValleyNumber) {
			return Lands().valley.empty() ? std::string{ "vallee" } : Lands().valley;
		}
		return land == BeyondNumber ? "audela" : std::to_string(land);
	}
	inline int LandOfKey(const std::string& key) {
		for (auto land = 0; land < LandCount(); land++) {
			if (KeyOf(land) == key) {
				return land;
			}
		}
		return key == KeyOf(ValleyNumber) ? ValleyNumber : key == KeyOf(BeyondNumber) ? BeyondNumber : -1;
	}
	// The keys of the lands of the saves as [Lands] keys lists them (and as the numbers of before them were : the factions, then the valley)
	inline std::vector<std::string> SaveKeys() {
		auto keys = Lands().keys;
		keys.push_back(KeyOf(ValleyNumber));
		return keys;
	}
	inline Land PaperLand() { return LandOf(PaperNumber); }
	inline bool IsLand(const Land land) { return static_cast<int>(land) < LandCount(); }
	// The place of a land ("valley", "land" ; the Beyond "beyond", "" : the paper) and what the map of its outpost shows ("ways", "smalls" ; the valley :
	// its ways out)
	inline std::string PlaceOf(const Land land) {
		const auto k = static_cast<std::size_t>(land);
		return IsLand(land) ? (k < Lands().places.size() ? Lands().places[k] : "land") : land == Valley() ? "valley" : land == Beyond() ? "beyond" : "";
	}
	inline std::string OutpostOf(const Land land) {
		const auto k = static_cast<std::size_t>(land);
		return IsLand(land) ? (k < Lands().outposts.size() ? Lands().outposts[k] : "smalls") : land == Valley() ? "ways" : "";
	}
	// The edge of a land ("paper" ; "moat" : water, "moat <kind>") : an island's a moat, whatever its EDGE ; the valley's, the Beyond's the paper
	inline bool IsIsle(const Land land) {
		for (const auto& isle : Lands().layout.isles) {
			if (isle.land == static_cast<int>(land)) {
				return true;
			}
		}
		return false;
	}
	inline std::string EdgeOf(const Land land) {
		const auto k = static_cast<std::size_t>(land);
		if (!IsLand(land)) {
			return "paper";
		}
		return k < Lands().edges.size() ? Lands().edges[k] : IsIsle(land) ? "moat" : "paper";
	}
	// The peak of a land ("snow", or a kind of a pack)
	inline std::string PeakOf(const Land land) {
		const auto k = static_cast<std::size_t>(land);
		return IsLand(land) && k < Lands().peaks.size() ? Lands().peaks[k] : "snow";
	}
	inline const PeakKind& PeakKindOf(const Land land) {
		static const auto snow = PeakKind{};
		const auto k = static_cast<std::size_t>(land);
		return IsLand(land) && k < Lands().peakKinds.size() ? Lands().peakKinds[k] : snow;
	}
	// The kind of the moat of a land ("water" ; "" : its edge is the paper)
	inline std::string MoatKindOf(const Land land) {
		const auto edge = EdgeOf(land);
		return edge == "paper" ? std::string{} : edge == "moat" ? std::string{ "water" } : edge.substr(5);
	}
	inline bool IsMoatLand(const Land land) { return !MoatKindOf(land).empty(); }
	// The kind of the moat of a land (the water's when its edge is the paper or the water ; its way the layout's FORD)
	inline MoatKind MoatOf(const Land land) {
		const auto k = static_cast<std::size_t>(land);
		if (IsLand(land) && k < Lands().moats.size() && !Lands().moats[k].water()) {
			return Lands().moats[k];
		}
		auto water = MoatKind{};
		water.way = Lands().layout.ford;
		return water;
	}
	// The season that opens a land, its tint (1 << season)
	inline int SeasonOf(const Land land) { return Lands().seasons[static_cast<std::size_t>(land)]; }
	inline int TintOf(const Land land) { return 1 << SeasonOf(land); }
	// The tints of all the lands (the way out to the Beyond needs them all : the base's 15)
	int AllTints();
	inline Land Around(const int k) { return LandOf(Lands().around[static_cast<std::size_t>(k)]); }
	// How many lands the ring has (the others : islands, the outer rings)
	inline int RingCount() { return static_cast<int>(Lands().around.size()); }
	// A land of a save whose pack is not in play (LandSetup::blank)
	inline bool IsBlank(const Land land) {
		const auto& blank = Lands().blank;
		return std::find(blank.begin(), blank.end(), static_cast<int>(land)) != blank.end();
	}
	// A land of the outer rings (or to place there)
	inline bool IsOuter(const Land land) {
		const auto& outer = Lands().outer;
		return std::find(outer.begin(), outer.end(), static_cast<int>(land)) != outer.end();
	}
	// The rays between the lands of the ring (a land alone in it : none, it meets no other)
	inline int Rays() { return RingCount() > 1 ? RingCount() : 0; }
	// The tint the canvas of a faction gives at the start : its land's ; an island's, that of the land it is reached from (its coast ; out in
	// the Beyond, the first land of the ring) (Data/World/land.miniska startSeason)
	inline int StartTint(const int faction) {
		for (const auto& isle : Lands().layout.isles) {
			if (isle.land == faction) {
				return TintOf(LandOf(isle.coast < LandCount() ? isle.coast : Lands().around[0]));
			}
		}
		// (A land of the ring with a moat : the tint of the next land around, its neighbour on the paper, as an island's coast)
		const auto& around = Lands().around;
		const auto at = std::find(around.begin(), around.end(), faction);
		if (at != around.end() && around.size() > 1 && IsMoatLand(LandOf(faction))) {
			return TintOf(LandOf(around[static_cast<std::size_t>((at - around.begin() + 1) % static_cast<std::ptrdiff_t>(around.size()))]));
		}
		return TintOf(LandOf(faction));
	}
	// The sea land (-1 : none), the land of the valley's masterpiece
	inline int SeaLand() { return Lands().sea; }
	inline int HomeLand() { return Lands().home; }
	// The base faction a faction borrows from (the tower : the base's tower)
	inline int Like(const int faction) { return faction < 0 || faction >= LandCount() ? BaseTower : Lands().like[static_cast<std::size_t>(faction)]; }
	// The faction of the tower (the dungeons : 0 .. N - 1 the lands', N the tower)
	inline int Tower() { return ValleyNumber; }
	// The lands of the factions then the valley's number (whether a valley or not : its neutral structures, its camp's canvas)
	inline std::vector<int> LandsAndValley() {
		auto out = std::vector<int>{};
		for (auto land = 0; land < LandCount(); land++) {
			out.push_back(land);
		}
		out.push_back(ValleyNumber);
		return out;
	}
	// The line of the crossings of the second ring (Crossing::line : 0 the valley, 1 the outer edge, 2 + k the ray k, then this)
	inline int IslandLine() { return 2 + MaxLands; }
	// The lines of the crossings of the outer ring "ring" (0 : the first past the lands, Plan::rings) : its inner edge (from the Beyond into its
	// lands), its outer edge (out to the Beyond past it), 2 + k the ray k (between its lands k - 1 and k)
	inline int RingLine(const int ring) { return IslandLine() + 1 + ring * (3 + MaxLands); }
	// The outer ring of a line (-1 : none), its part (0 inner, 1 outer, 2 + k the ray k)
	inline int RingOfLine(const int line) { return line > IslandLine() ? (line - IslandLine() - 1) / (3 + MaxLands) : -1; }
	inline int RingPart(const int line) { return line > IslandLine() ? (line - IslandLine() - 1) % (3 + MaxLands) : -1; }
}
