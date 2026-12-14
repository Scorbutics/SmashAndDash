#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <memory>
#include <mutex>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "../Generation/Infinite.h"
#include "Etudes.h"
#include "Lands.h"

// The borders of the painted world (plain C++, the game only : the Python reference does not know them ; tools/border-lab,
// ctest -R sad_borders). A painting has edges : around the start, the valley ; around it, four lands, one a faction ; between them and
// around them, the bare paper (the Blank : no ground, over the sea too), crossed only at the faded places (Crossing). Beyond the lands :
// the rest of the world. Everything is a pure function of the seed (and of the start, moved when the world does not fit : Fit).
//
// The shapes are polar around the start : the valley inside a wavy circle (radius Plan::valley), the lands between it and another one
// (Plan::outer), cut by four wavy rays ; the paper a band Paper blocks wide along each of these lines.
namespace borders {
	// Where a block is : a land (0 .. N - 1), the valley, the Beyond, the paper (Lands.h : the lands as data, their numbers : Data/World/lands.miniska).
	// Their seasons, their order around the
	// valley : Lands.h (SeasonOf, TintOf, Around)

	constexpr int Paper = 16;
	// The faded place of a crossing : how wide its way through the paper is
	constexpr int CrossingWidth = 7;
	// The Blank islands : in each square of BlankSquare x BlankSquare regions, a disc of BlankRadius blocks in the Beyond, far from its edge :
	// the world there hardly takes colours (the brush paints 2 blocks), its wild chromis very hostile, the best rewards (WorldState::placeAt)
	constexpr int BlankSquare = 4;
	constexpr int BlankRadius = 40;
	// The crossings of the second ring (Crossing::line IslandLine()) : a patch of paper in the Beyond, half as wide along its way as this
	constexpr double IslandWide = CrossingWidth / 2. + 4.5;

	struct Crossing {
		// The two sides (Valley and a land, two lands, a land and Beyond)
		Land a, b;
		// The middle of the way through, on the line of the border ; the stones, on each bank (a block of a land, never of the paper)
		worldgen::Block at, stoneA, stoneB;
		// The tints it needs (a bit each : 1 << season)
		int tints = 0;
		// A road goes through it
		bool road = false;
		// The border it is on : 0 the edge of the valley, 1 the outer edge (at the angle "param"), 2 + k the ray k (at the radius "param") ;
		// IslandLine() (2 + MaxLands : 10) : no border, a patch of bare paper in the Beyond with its way through, "param" the angle of the way (the Etudes of the
		// second ring : between two lands that do not touch)
		int line = 0;
		double param = 0.;
	};

	// The Etudes : the crossings between two lands, a puzzle each (SCRIPTING.md "The Etudes" ; which one and its rules : World/Borders/Etudes,
	// Data/World/etudes ; their blocks : WorldStreamer::stageEtude, their scripts : Levels/etude.miniska and one of their own ; the haunted cave :
	// its rooms, World/Dungeon/Cave ; the second ring : Island, the lands that do not touch). Its name, "" : a crossing that is none
	inline const std::string& EtudeOf(const Crossing& c) {
		static const auto none = std::string{};
		const auto a = static_cast<int>(c.a), b = static_cast<int>(c.b);
		// (An island of paper : placed for its Etude, whatever the edges of its lands)
		return IsLand(c.a) && IsLand(c.b) ? (c.line == IslandLine() ? EtudeOfPair(a, b) : EtudeBetween(a, b)) : none;
	}
	// The haunted cave : built in (its rooms)
	inline bool IsCave(const std::string& etude) { return etude == "cave"; }

	// Where a block is in an Etude : out of it, its landings (a deck 2 blocks onto each bank), its band (the crest, each land its side)
	enum class EtudePart { Out, Landing, Band };
	constexpr double EtudeLanding = 2.;
	struct Plan {
		worldgen::Block start;
		// The village of the start (its cell), how many were tried before it (0 : the first village of the generator)
		worldgen::Cell2 village;
		int moved = 0;
		int valley = 0;
		// The Etudes that stand inside a land placed (addIslands) : never again, whatever packs come after (a plan saved before them : once)
		bool insides = false;
		int outer = 0;
		// The angle of the first ray (radians), the rays of the lands from it (a land between ray k and k + 1 : Around(k))
		double rotation = 0.;
		std::vector<Crossing> crossings;
		// Where a line bends around a village : the line (as Crossing::line), where (an angle, a radius), how wide (radians, blocks), how far
		// (blocks, radians)
		struct Bend {
			int line;
			double at, width, amount;
		};
		std::vector<Bend> bends;
		// The islands (the layout's, in its order) : their land, their middle, the radius of their land (the moat around it), the angle of
		// their ford from their middle (both its banks dry)
		struct Isle {
			Land land;
			worldgen::Block middle;
			int radius;
			double ford = 0.;
		};
		std::vector<Isle> isles;
		// The coast of each island (the layout's when it was fitted : a land of the ring, or the Beyond) : a save played with another layout keeps
		// its islands
		std::vector<int> coasts;
		// The fords of the moats of the lands of the ring (EDGE "moat" : their water in place of the paper of their lines, the valley's edge
		// and their rays ; the outer edge stays the paper) : a ford a line, as a crossing would be there (b : the land of the moat ; line,
		// param : where), the shallow way across its water, dried in summer
		std::vector<Crossing> fords;
		// The lands of its ring, turning (the setup's AROUND when it was fitted : a save played with more lands keeps its ring, LandSetup::outer)
		std::vector<int> around;
		// The rings past the first, fitted as the world is played (a land a pack added since : LandSetup::outer) : an entry each, in order, never
		// fitted again once one of its chunks is written (a journal) ; a ring is a band from "inner" to "inner + width" (blocks from the start,
		// waving), its lands side by side from the angle "rotation", "span" (radians) each, the Beyond on both ends. Its crossings are in
		// "crossings" (RingLine)
		struct Ring {
			int inner = 0, width = 0;
			double rotation = 0., span = 0.;
			std::vector<Land> lands;
		};
		std::vector<Ring> rings;
		// What decided it : the share of land (not water) of the valley, of each land (by Land) ; its villages ; the paper on villages
		int valleyLand = 0;
		std::array<int, MaxLands> land{};
		std::array<int, MaxLands> villages{};
		int valleyVillages = 0;
		int cut = 0;
		// How long it took (ms) : the shape chosen, the crossings placed
		long long chooseMs = 0, placeMs = 0;
		// The world is good to play (else : why) ; refused for a lack of land alone (the valley, a land, an island too much water : its
		// crossings, villages and islands good), by how many percents in all (0 : a harder reason, or none)
		std::string refused;
		int lacking = 0;
	};

	class Borders {
	public:
		// The borders of a world : "start" (a village cell), else the first village of the generator ; Fit moves it ("lacking" : its crossings
		// placed even when its lands lack land, Fit's last resort)
		Borders(worldgen::Infinite& world, std::optional<worldgen::Cell2> village = std::nullopt, bool lacking = false);
		// Those of a plan made before (Load)
		Borders(Plan plan, std::int64_t seed);

		const Plan& plan() const { return m_plan; }
		// ("islands" : the patches of paper of the islands of the Etudes ; false : the land under them)
		Land landAt(int x, int y, bool islands = true) const;
		// A point is inside the line of the edge of the valley (the middle of its paper) : where the seasons of the valley are (chunks::ValleyMix)
		bool insideValley(double x, double y) const;
		// The way into a land first met : from the valley ; without a valley, the Etude between it and the start land, else one of its Etudes
		// (none : the start land without a valley, an island)
		std::optional<Crossing> entryOf(Land land) const;
		// How far in the paper a point is (blocks, its block's middle at x + 0.5) : > 0 in it (up to Paper / 2), < 0 out of it, as far ;
		// in the way through a crossing : out of it (unless "crossings" is false : the band as it is). Smooth : the edge drawn (PaperLook), when the walls are the blocks (landAt)
		double paperAt(double x, double y, bool crossings = true) const;
		// Where a point is in the way through a crossing (blocks) : along the border (0 its middle), across it (0 on the line of the border)
		std::pair<double, double> crossingFrame(int k, double x, double y) const;
		// The part of the Etude of the crossing k a block is in (EtudeOf : it is one)
		EtudePart etudePart(int k, int x, int y) const;
		// What a block of the Etude of the crossing k is, in that state (its landings and its crest a deck, each land its side : its rules)
		EtudeCell etudeCell(int k, int x, int y, const EtudeState& state) const;
		// The block of the Etude of the crossing k nearest to the point of its frame (u along, "t" across : its sign the side, < 0 : a) ; its
		// band and landings only (the haunted cave : before its mouths, where the trainer comes out)
		worldgen::Block etudeSpot(int k, double u, double t) const;
		// The block n blocks aside from the middle of the crest of the Etude of the crossing k, along it (an Etude's thing "aside <n>" : the kiln) :
		// on the middle line of its crest, a crossing on a slant too (BorderLab etudes : on its deck)
		worldgen::Block etudeAside(int k, int n) const;
		// The Etudes of the second ring (IslandLine : four lands only, the two pairs that do not touch, Around(0) and (2), Around(3) and (1)) : placed in
		// the Beyond, past the way out of their first land, on dry ground ;
		// none placed yet (a plan saved before them) : added. True : added
		// The Etudes that stand inside a land (EtudesInside) whose two lands have no crossing of theirs : an island of paper in that land,
		// halfway between its edges, on one level, away from the villages ; added to a plan saved before them too
		// "written" : a chunk written already (a plan read back : an island inside a land never on one, its stones are written with its chunk)
		bool addIslands(worldgen::Infinite& world, const std::function<bool(int, int)>& written = {});
		// The middle of the Blank island of a square of regions (BlankSquare), none ; a block in one
		std::optional<worldgen::Block> blankIsland(int sx, int sy) const;
		// (A block of a Blank island, or of a land whose pack is gone : LandSetup::blank)
		bool blankAt(int x, int y) const;
		// The moat of an island at a block : how much of its water there is (0 none, 1 all of it ; its shore between), "ford" : on its ford
		// (shallow : dried in summer ; else deep, frozen in winter only). The terrain lowered there (worldgen::Infinite::setMoatOf)
		// "which" : the ford of its land it is on (0 its first, in the order of the plan ; an island's 0), -1 : none
		double moatAt(int x, int y, bool& ford, Land* whose = nullptr, int* which = nullptr) const;
		// The band of a moat at a point (a kind of moat drawn as paper, its torn edge : MoatKind::paper) : its land, how deep into the band
		// (blocks from its nearer bank ; out of it : below 0), how far out of the way through of its nearest ford (below 0 : in it), that ford
		struct MoatBand {
			Land land;
			double inside;
			double way;
			int ford;
		};
		std::optional<MoatBand> moatBand(double x, double y) const;
		// The number of a ford of a ring moat among the fords of its land (MoatKind::seasonOf) : the one from the valley 0, then those across
		// the rays, in the order of the ring
		int fordIndex(const Crossing& ford) const;
		// The same for the moats of water only (a kind of moat : its band dry ground, its obstacle drawn on it as its chunks come) : the
		// terrain lowered, the water of the game
		double waterAt(int x, int y, bool& ford) const;
		// The ground out of the water at the ends of the ford of an island, on both banks : kept flat (Infinite::setFordWay), no terrace
		// between the ford and the land around (as beside the roads)
		bool fordWay(int x, int y) const;
		// The two ends of the ford of each island, on dry ground : the island's, the coast's (roads from them, Infinite::setFordWay)
		std::vector<worldgen::Block> fordEnds() const;
		// The fords of the moats of the lands of the ring : the land they come from, the land of the moat, their ends (12 blocks off its band :
		// outside, inside), their number among the fords of the land (fordIndex)
		struct RingFord {
			Land from, land;
			worldgen::Block out, in;
			int index;
		};
		std::vector<RingFord> ringFords() const;
		// There are moats : islands, or lands of the ring with a moat
		bool hasMoats() const { return !m_plan.isles.empty() || !m_plan.fords.empty() || m_ringMoats; }
		// The seasons a region (of worldgen::Region blocks a side) never has by nature, a bit each, until a season is chosen there : the
		// water of a moat, the summer and the winter ; a kind of moat, its season (a season each ford : the season of the fords whose way
		// is in the region)
		int moatSeasons(int rx, int ry) const;
		// The middle of a land : its block deepest in it (farthest from its edges, on a grid of MiddleStep blocks ; none : not there). The
		// capital of a land is the village nearest it (worldgen::Infinite::setLandMiddles)
		static constexpr int MiddleStep = 16;
		std::optional<worldgen::Block> middleOf(Land land) const;
		// How far from the start the places reach (blocks : the ring, the islands and their moats)
		int reach() const;
		// (The ring of the lands and its islands, without the outer rings)
		int innerReach() const;
		// The crossing a block is in (its way through the paper), -1 : none
		int crossingAt(int x, int y) const;
		// The player, with these tints (a bit each) and those crossings opened (a bit each), may stand on this block
		bool mayStand(int x, int y, int tints) const;
		// The lands of LandSetup::outer not in a ring yet given a ring past the others, on dry ground, no nearer than "least" blocks from the
		// start (past what is written) ; the last ring dropped first when none of its chunks is written yet ("written" : a chunk is) and its
		// lands are not those to place now. True : the plan changed (refused : why, nothing changed)
		bool growRings(worldgen::Infinite& world, const std::function<bool(int cx, int cy)>& written, int least, std::string& refused);
		// The farthest ring's outer edge (the start : the ring of the lands)
		int ringsReach() const;

	private:
		struct Near {
			double r, a, size;
			worldgen::Block center;
			worldgen::Cell2 cell;
		};
		void choose(worldgen::Infinite& world);
		// The lines pushed away from the villages : how many still touch the paper
		int bend();
		// (crossings : false, the shape is refused already : only why)
		void place(worldgen::Infinite& world, bool crossings);
		// The line of a border near a point : the radius of the valley, of the outer edge, at an angle ; the angle of ray k at a radius
		double valleyAt(double angle) const;
		double outerAt(double angle) const;
		double rayAt(int k, double radius) const;
		// The ring alone : the valley, its lands, the Beyond, the paper of their lines
		Land ringAt(int x, int y) const;
		double ringPaperAt(double x, double y) const;
		// The moat of a land of the ring at a point (the corner of a block, as ringAt) : how deep into it (blocks from its outer bank : 0 ..
		// Layout().moat its water, < 0 the bank outside, more : the land inside), its sector ; none near (or the outer paper, the Beyond)
		struct RingMoat {
			double depth;
			int sector;
		};
		std::optional<RingMoat> ringMoat(double x, double y) const;
		// The frame of a ford of a ring moat : along its line (0 its middle), how deep into the moat across it (as RingMoat::depth)
		std::pair<double, double> fordFrame(const Crossing& ford, double x, double y) const;
		// The blocks of the way of a ford of a ring moat (its frame back : along within "half" of its middle, across the band, "moat" deep), every 2
		std::vector<worldgen::Block> fordPoints(const Crossing& ford, double half, double moat) const;
		// Which sectors of the ring have a moat (their land's EDGE)
		void readMoats();
		// The sector of the ring at an angle (the land Around(k) between ray k and k + 1)
		int sectorAt(double a, double r) const;
		// An island : the radius of its land at an angle from its middle, the outer edge of its moat ; the coast lies past its moat there
		double isleAt(std::size_t i, double angle) const;
		bool coastAt(std::size_t i, double angle) const;
		// The islands placed on the ring chosen (choose) : the share of land of each ; 100 when one finds no room (a cut, refused)
		int placeIsles(worldgen::Infinite& world);
		// The way through of a crossing, as distances (along the border, across it)
		bool inCrossing(const Crossing& c, int x, int y) const;
		// The stones of the crossings from "first", each on its bank (the nearest block of its land beside the way, off the paper, dry first) ;
		// none found : why
		std::string settleStones(worldgen::Infinite& world, std::size_t first);
		// An outer ring (Plan::rings) : its edges, its ray k (between its lands k - 1 and k : 0 and its count its ends, against the Beyond) at a
		// radius, the place of a point in it (none : out of it ; its paper ; a land), how far in its paper a point is (as ringPaperAt)
		double ringInnerAt(int i, double angle) const;
		double ringOuterAt(int i, double angle) const;
		double ringRayAt(int i, int k, double radius) const;
		std::optional<Land> outerAt(int i, double r, double a) const;
		double outerPaperAt(int i, double r, double a) const;
		// An outer ring fitted for these lands from "inner" (blocks) : its crossings placed (refused : why)
		bool fitRing(worldgen::Infinite& world, const std::vector<Land>& lands, int inner, std::string& refused);
		// The islands of the second ring (addIslands), and those inside a land
		bool addRingIslands(worldgen::Infinite& world);
		bool addInsides(worldgen::Infinite& world, const std::function<bool(int, int)>& written);
		std::optional<Crossing> islandInside(worldgen::Infinite& world, Land first, Land second, Land land, const std::function<bool(int, int)>& written) const;

		Plan m_plan;
		std::int64_t m_seed = 0;
		std::vector<bool> m_moatSector;
		bool m_ringMoats = false;
		std::vector<Near> m_villages;
		// (The middles of the lands, found once : middleOf)
		struct Middles {
			std::once_flag once;
			std::map<int, worldgen::Block> blocks;
		};
		std::shared_ptr<Middles> m_middles = std::make_shared<Middles>();
		// (ringAt kept while the islands are placed on a shape (placeIsles : the shape the same, its roads asking the same blocks again) ; else
		// not kept)
		mutable std::unordered_map<std::uint64_t, Land> m_ringKept;
		mutable bool m_keepRing = false;
	};

	// The first village (by the order of the generator, nearest to the middle of the world first) whose borders are good, from the
	// first one : a world given by its seed keeps its seed, its start moves (world.setStart ; std::nullopt : none of the Tries, the
	// start as it was)
	constexpr int Tries = 14;
	// (Then, none of them fitting : villages farther from the first one, within FarSearch cells)
	constexpr int FarTries = 30, FarSearch = 14;
	std::optional<Plan> Fit(worldgen::Infinite& world);
	// What a plan must give besides good borders (the places of the lands : dungeon::Places, set by dungeon::UsePlacesCheck) : why it is
	// refused, empty : it is kept ; none set : every plan with good borders
	using PlanCheck = std::function<std::string(const Plan& plan, worldgen::Infinite& world)>;
	void SetPlanCheck(PlanCheck check);
	// What an outer ring must leave to the Beyond (the places of the Beyond the plan before it has : dungeon::Places, its white tower and
	// its frozen lake, set by dungeon::UsePlacesCheck) : boxes of blocks (x0, y0, x1, y1), none touched by a ring fitted after them
	class Borders;
	using RingKeep = std::function<std::vector<std::array<int, 4>>(const Borders& before, worldgen::Infinite& world)>;
	void SetRingKeep(RingKeep keep);
	// What an outer ring fitted must give besides its crossings (dungeon::UsePlacesCheck : room for the places of its lands, every goal of the
	// route reached from the start of each faction) : why it is refused, empty : kept ; none set : the plan check (SetPlanCheck)
	void SetRingCheck(PlanCheck check);
	// A plan as text (the file of a world : what a load reads instead of fitting it again) ; std::nullopt : not a plan
	void Save(const Plan& plan, std::ostream& out);
	std::optional<Plan> Load(std::istream& in);
	// The plan of the world of a folder (<folder>/borders.txt), fitted and written there the first time (setStart on "world" when there is
	// one) ; std::nullopt : the world has no borders (none fits it)
	constexpr const char* File = "borders.txt";
	std::optional<Plan> LoadOrFit(const std::string& folder, worldgen::Infinite& world);
	// The villages a start may be moved to, the first village first
	std::vector<worldgen::Cell2> StartCandidates(worldgen::Infinite& world, int count, int search = 6);
}
