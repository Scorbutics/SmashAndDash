#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>
#include "../Generation/Infinite.h"

// The borders of the painted world (plain C++, the game only : the Python reference does not know them ; tools/border-lab,
// ctest -R sad_borders). A painting has edges : around the start, the valley ; around it, four lands, one a faction ; between them and
// around them, the bare paper (the Blank : no ground, over the sea too), crossed only at the faded places (Crossing). Beyond the lands :
// the rest of the world. Everything is a pure function of the seed (and of the start, moved when the world does not fit : Fit).
//
// The shapes are polar around the start : the valley inside a wavy circle (radius Plan::valley), the lands between it and another one
// (Plan::outer), cut by four wavy rays ; the paper a band Paper blocks wide along each of these lines.
namespace borders {
	// Where a block is. The lands in the order of the factions of Levels/faction.miniska (0 Pinceaux, 1 Racines, 2 Forges, 3 Marees)
	enum class Land : std::uint8_t { Pinceaux = 0, Racines = 1, Forges = 2, Marees = 3, Valley = 4, Beyond = 5, Paper = 6 };
	constexpr int Lands = 4;
	// The season (chunks::Season : 0 spring, 1 summer, 2 autumn, 3 winter) that opens the way into a land, its tint
	constexpr std::array<int, Lands> TintOf = { 2, 0, 3, 1 };
	// The lands around the valley, turning (the pairs of neighbours meet at a crossing of both tints : their Etude ; the other two
	// pairs, Pinceaux-Racines and Forges-Marees, are of the second ring)
	constexpr std::array<Land, Lands> Around = { Land::Racines, Land::Forges, Land::Pinceaux, Land::Marees };

	constexpr int Paper = 16;
	// The faded place of a crossing : how wide its way through the paper is
	constexpr int CrossingWidth = 7;
	// The Blank islands : in each square of BlankSquare x BlankSquare regions, a disc of BlankRadius blocks in the Beyond, far from its edge :
	// the world there hardly takes colours (the brush paints 2 blocks), its wild chromis very hostile, the best rewards (WorldState::placeAt)
	constexpr int BlankSquare = 4;
	constexpr int BlankRadius = 40;
	// The crossings of the second ring : a patch of paper in the Beyond (Crossing::line), half as wide along its way as this
	constexpr int Island = 6;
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
		// Island (6) : no border, a patch of bare paper in the Beyond with its way through, "param" the angle of the way (the Etudes of the
		// second ring : between two lands that do not touch)
		int line = 0;
		double param = 0.;
	};

	// The Etudes : the crossings between two neighbouring lands, a puzzle each (SCRIPTING.md "The Etudes" ; their blocks :
	// WorldStreamer::stageEtude, their scripts : Levels/etude.miniska and one of their own). The Racines and the Marees : the dam (spring and
	// summer : Levels/dam.miniska) ; the Racines and the Forges : the charcoal kiln (spring and winter : Levels/kiln.miniska) ; the Pinceaux and
	// the Forges : the haunted cave (autumn and winter : its rooms, World/Dungeon/Cave) ; the Pinceaux and the Marees : the drowned gallery
	// (autumn and summer : a raft of leaves on the side of the Pinceaux, its bed drained on the side of the Marees, its canvases standing there)
	enum class Etude { None, Dam, Kiln, Cave, Gallery, Herbarium, Amphora };
	inline Etude EtudeOf(const Crossing& c) {
		const auto a = static_cast<int>(c.a), b = static_cast<int>(c.b);
		const auto low = std::min(a, b), high = std::max(a, b);
		if (low == static_cast<int>(Land::Racines)) {
			return high == static_cast<int>(Land::Marees) ? Etude::Dam : high == static_cast<int>(Land::Forges) ? Etude::Kiln : Etude::None;
		}
		// The Pinceaux and the Forges : the haunted cave (winter and autumn : Levels/cave_mouth.miniska, World/Dungeon/Cave) ; the Pinceaux and
		// the Marees : the drowned gallery (autumn and summer)
		// The lands that do not touch (the second ring, Island : in the Beyond) : the Pinceaux and the Racines, the herbarium (autumn and
		// spring) ; the Forges and the Marees, the amphora (winter and summer)
		if (low == static_cast<int>(Land::Pinceaux)) {
			return high == static_cast<int>(Land::Forges) ? Etude::Cave : high == static_cast<int>(Land::Marees) ? Etude::Gallery
				: high == static_cast<int>(Land::Racines) ? Etude::Herbarium : Etude::None;
		}
		return low == static_cast<int>(Land::Forges) && high == static_cast<int>(Land::Marees) ? Etude::Amphora : Etude::None;
	}

	// Where a block is in an Etude : out of it, its landings (a deck 2 blocks onto each bank), its band (the crest, each land its side)
	enum class EtudePart { Out, Landing, Band };
	constexpr double EtudeLanding = 2.;
	// What a block of an Etude is (WorldStreamer::stageEtude draws it : its floors walked on, its walls)
	enum class EtudeCell { Out, Water, Bed, Lily, Rocks, Deck, Ravine, Vines, Thicket, Ashes,
		// The haunted cave : its rock face, its mouths, the curtain of dead leaves over the one of the Pinceaux, the chasm before the one of
		// the Forges (its ice in winter), the floor before a mouth
		Rock, Mouth, Curtain, Chasm, Ice, CaveFloor,
		// The drowned gallery : a raft of fallen leaves on its water, a canvas standing in it
		Raft, Canvas,
		// The dam : its wall below its crest on the side of the Marees (its sluice open where the way goes : a wall elsewhere)
		DamWall };
	// The state of an Etude : the season painted on its stones (-1 none), its lever (etude_<k> : the dam, the basin of the Racines high ;
	// the kiln, lit), crossed once (etude_<k>_fini : open for good)
	struct EtudeState {
		int season = -1;
		bool lever = false;
		bool done = false;
	};
	struct Plan {
		worldgen::Block start;
		// The village of the start (its cell), how many were tried before it (0 : the first village of the generator)
		worldgen::Cell2 village;
		int moved = 0;
		int valley = 0;
		int outer = 0;
		// The angle of the first ray (radians), the four rays of the lands from it (a land between ray k and k + 1 : Around[k])
		double rotation = 0.;
		std::vector<Crossing> crossings;
		// Where a line bends around a village : the line (as Crossing::line), where (an angle, a radius), how wide (radians, blocks), how far
		// (blocks, radians)
		struct Bend {
			int line;
			double at, width, amount;
		};
		std::vector<Bend> bends;
		// What decided it : the share of land (not water) of the valley, of each land (by Land) ; its villages ; the paper on villages
		int valleyLand = 0;
		std::array<int, Lands> land{};
		std::array<int, Lands> villages{};
		int valleyVillages = 0;
		int cut = 0;
		// How long it took (ms) : the shape chosen, the crossings placed
		long long chooseMs = 0, placeMs = 0;
		// The world is good to play (else : why)
		std::string refused;
	};

	class Borders {
	public:
		// The borders of a world : "start" (a village cell), else the first village of the generator ; Fit moves it
		Borders(worldgen::Infinite& world, std::optional<worldgen::Cell2> village = std::nullopt);
		// Those of a plan made before (Load)
		Borders(Plan plan, std::int64_t seed);

		const Plan& plan() const { return m_plan; }
		Land landAt(int x, int y) const;
		// A point is inside the line of the edge of the valley (the middle of its paper) : where the seasons of the valley are (chunks::ValleyMix)
		bool insideValley(double x, double y) const;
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
		// The Etudes of the second ring (Island) : placed in the Beyond, past the way out of their first land (the Racines : the herbarium ;
		// the Marees : the amphora), on dry ground ; none placed yet (a plan saved before them) : added. True : added
		bool addIslands(worldgen::Infinite& world);
		// The middle of the Blank island of a square of regions (BlankSquare), none ; a block in one
		std::optional<worldgen::Block> blankIsland(int sx, int sy) const;
		bool blankAt(int x, int y) const;
		// The crossing a block is in (its way through the paper), -1 : none
		int crossingAt(int x, int y) const;
		// The player, with these tints (a bit each) and those crossings opened (a bit each), may stand on this block
		bool mayStand(int x, int y, int tints) const;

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
		// The way through of a crossing, as distances (along the border, across it)
		bool inCrossing(const Crossing& c, int x, int y) const;

		Plan m_plan;
		std::int64_t m_seed = 0;
		std::vector<Near> m_villages;
	};

	// The first village (by the order of the generator, nearest to the middle of the world first) whose borders are good, from the
	// first one : a world given by its seed keeps its seed, its start moves (world.setStart ; std::nullopt : none of the Tries, the
	// start as it was)
	constexpr int Tries = 8;
	std::optional<Plan> Fit(worldgen::Infinite& world);
	// A plan as text (the file of a world : what a load reads instead of fitting it again) ; std::nullopt : not a plan
	void Save(const Plan& plan, std::ostream& out);
	std::optional<Plan> Load(std::istream& in);
	// The plan of the world of a folder (<folder>/borders.txt), fitted and written there the first time (setStart on "world" when there is
	// one) ; std::nullopt : the world has no borders (none fits it)
	constexpr const char* File = "borders.txt";
	std::optional<Plan> LoadOrFit(const std::string& folder, worldgen::Infinite& world);
	// The villages a start may be moved to, the first village first
	std::vector<worldgen::Cell2> StartCandidates(worldgen::Infinite& world, int count);
}
