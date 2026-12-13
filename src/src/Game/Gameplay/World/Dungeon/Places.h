#pragma once
#include <array>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "../Borders/Borders.h"
#include "../Generation/Infinite.h"

// Where the dungeons are (World/Dungeon/DungeonFiles SiteOf, the moats, the ford of the first cave) : in the painted world (World/Borders),
// the valley has the masterpiece of the home land (the region of the start : SiteOf ; borders::HomeLand), each other land its masterpiece (its
// faction's kind, Data/World/factions), in a region of that land ; nothing else there. The Beyond, a world without
// borders : the regions drawn from their square (Chosen, FactionOf), the towers (Tower). Plain C++.
namespace dungeon {
	class Places {
	public:
		// No borders : the regions drawn, everywhere
		Places() = default;
		Places(worldgen::Infinite& plain, const borders::Borders* borders);
		// The kind of the dungeon of a region (its faction : a land 0 .. N - 1, borders::Tower() the tower), none ; "home" : the region of the start (its
		// dungeon is SiteOf's, none here)
		std::optional<int> at(worldgen::Infinite& plain, int rx, int ry, std::pair<int, int> home) const;
		// The land a masterpiece stands in (its entrance only there), none : any
		std::optional<borders::Land> landOf(int rx, int ry) const;
		// The entrance of the dungeon of a region may stand on that block (a masterpiece : in its land)
		bool stands(int rx, int ry, int x, int y) const;
		// The masterpieces of the lands : their regions, their faction
		const std::map<std::pair<int, int>, int>& masterpieces() const { return m_masterpieces; }
		// The frozen lake (SCRIPTING.md "The frozen lake") : in the Beyond, the nearest region to the start that has room for it ; no other
		// dungeon in its region. None without borders
		const std::optional<worldgen::Pond>& lake() const { return m_lake; }
		std::optional<std::pair<int, int>> lakeRegion() const;
		// The white tower (SCRIPTING.md "The ending") : the middle of the Blank island nearest the start on dry ground ; a tower of the storms
		// stands there (at : 4, whatever its square). None without borders
		const std::optional<worldgen::Block>& white() const { return m_white; }
		std::optional<std::pair<int, int>> whiteRegion() const;
		// The blank hole of a region (SCRIPTING.md "The blank holes") : 1 region in 4 of the lands and of the Beyond, not the region of the start nor
		// one of a place of its own (the lake, the white tower, a masterpiece) ; its middle, none
		std::optional<worldgen::Block> hole(worldgen::Infinite& plain, int rx, int ry) const;
		// The small dungeons of the lands (the design : docs, "Inside a land") : two in each land, each in the part of the land along one of
		// its neighbours (its theme the neighbour's : "theme", a land), their entrance on dry ground away from the paper, out of the
		// region of the start and of the masterpiece ; none : no room there. Drawn the first time they are asked for
		struct Small {
			worldgen::Block entrance;
			int theme = 0;
		};
		const std::array<std::array<std::optional<Small>, 2>, borders::MaxLands>& smalls(worldgen::Infinite& plain) const;
		// The neutral structures of the lands (the design, "Neutral structures") : in each land an old outpost (0 : near its way out to the
		// Beyond, a little inside), a painter's camp (1 : in the middle of the land) and an abandoned castle (2 : toward its outer edge, off its
		// middle), on dry ground away from the paper, out of the region of the start and of the masterpiece, away from the small dungeons and each
		// other ; none : no room. Their place, the block their site is looked for near
		static constexpr int Neutrals = 3;
		const std::array<std::array<std::optional<worldgen::Block>, Neutrals>, borders::MaxLands>& neutrals(worldgen::Infinite& plain) const;
		// Those of the valley (no lock : nothing is known yet) : an old outpost inside from its nearest way out (its map : the stones of its ways
		// out), a painter's camp across the valley, a lookout tower to the side (Levels/structure.miniska tour, open : the view), away from the
		// village of the start ; the Places' land of the valley is borders::Valley() (the base's 4)
		const std::array<std::optional<worldgen::Block>, Neutrals>& valleyNeutrals(worldgen::Infinite& plain) const;
		// The peaks (the design, "The peaks") : in each land the region of its highest ground (dry, away from the paper ; not the region of the
		// start nor of the masterpiece) : always in winter (WorldStreamer::regionSeason), its slopes
		// climbed with the crampons only, the palette not refilled there (WorldState::onPeak) ; its summit (the highest of its samples), none
		const std::array<std::optional<worldgen::Block>, borders::MaxLands>& peaks(worldgen::Infinite& plain) const;
		// The peaks of the Beyond : one at most in each square of BeyondPeaks x BeyondPeaks regions, its highest ground (dry, away from the paper ;
		// not the region of a place of its own : the lake, the white tower) ; its summit, none
		static constexpr int BeyondPeaks = 6;
		std::optional<worldgen::Block> beyondPeak(worldgen::Infinite& plain, int sx, int sy) const;
		// (A peak of the Beyond : its zone BeyondZone levels higher at the summit, Infinite::zoneLevel)
		static constexpr int BeyondRise = 8, BeyondRing = 24, BeyondReach = BeyondRise * BeyondRing, BeyondZone = 10;
		// (Their eternal snow, its radius : a land's peak its top, the Beyond's a massif)
		static constexpr int LandSnow = 42, BeyondSnow = 120;
		// Whose peak this region is part of : a land (its own region), the Beyond (borders::Beyond() : every region of the Beyond
		// within BeyondReach of its summit, an end-game zone), -1 : none ; its summit (the highest of its samples)
		int peakAt(worldgen::Infinite& plain, int rx, int ry) const;
		// The land of the peak of a region that has an ice cave under its snow (a massif of the Beyond ; a land's whose kind of peak has its
		// snow and cave : PeakKind), -1 : none
		int iceCaveAt(worldgen::Infinite& plain, int rx, int ry) const;
		// A block joined to the edge of its region by land (samples 4 blocks apart, well out of the water) : not an island nor a headland the sea cuts
		// off (a peak there could not be climbed : tools/route-lab peakmap)
		static bool Joined(worldgen::Infinite& plain, int x, int y);
		std::optional<worldgen::Block> summitOf(worldgen::Infinite& plain, int rx, int ry) const;
		// The peak a region is part of, as the generator rises it (Infinite::setPeaks) ; none
		std::optional<worldgen::Infinite::Peak> peakOf(worldgen::Infinite& plain, int rx, int ry) const;
		// The rings of the peaks (a land whose kind of peak has one : borders::PeakKind, Data/World/peaks ; SCRIPTING.md "The peaks") : its
		// summit (the land's peak), the inner edge of its band (blocks from the summit, its line wavy : BandAt), kind.width blocks wide ; small
		// enough that nothing of the land is in it nor past it (a village, a small dungeon, a structure, a masterpiece, the paper) ; radius 0 :
		// no room (an open peak)
		struct Ring {
			worldgen::Block summit;
			int radius = 0;
			int land = 0;
			// (What its room was short of : tools/route-lab ring)
			std::string limit;
			// Its spring, out of the ring (its stream runs to the band along this angle from the summit : StreamAt) ; the block of the spring
			double spring = 0.;
			worldgen::Block source;
			// The middle of its pit (PitAt)
			std::pair<double, double> pit;
			borders::PeakKind kind;
		};
		const std::vector<Ring>& rings(worldgen::Infinite& plain) const;
		// A block of the band of a ring
		static bool BandAt(const Ring& ring, int x, int y, std::int64_t seed);
		// (The room a ring of that radius takes around its summit, to its wavy outer edge)
		static double RingRoom(const borders::PeakKind& kind, int radius) { return radius * (1. + kind.wave) + kind.width; }
		// (How far from its summit a block of a ring, its stream, its pit may be, at most)
		static int RingReach(const Ring& ring) { return static_cast<int>(RingRoom(ring.kind, ring.radius)) + ring.kind.stream; }
		// A block of the bed of its stream (from its spring to the band, out of the ring, winding) ; a block of the band its stream opens in its season
		static bool StreamAt(const Ring& ring, int x, int y, std::int64_t seed);
		static bool OpenAt(const Ring& ring, int x, int y, std::int64_t seed);
		// Its pit, near its summit (its middle 3 to 7 blocks from it, where the most of it lies on the level of the summit : pitOf) : its
		// middle a wall, about kind.pit blocks out from it, in a rim walked on kind.rim blocks wider, their edges wavy ; 0 none, 1 the
		// middle, 2 the rim
		static int PitAt(const Ring& ring, int x, int y, std::int64_t seed);
		// The level of the small dungeons of a land : the zone where the way from the valley comes in (its crossing's bank) ; both the same
		int smallLevel(worldgen::Infinite& plain, int land) const;
		// The small dungeons in the game : all of them (their guardians give the tools of the abilities built : Data/World/factions tools=)
		static bool SmallBuilt(int, int) { return true; }

	private:
		bool inside(int rx, int ry) const;
		const borders::Borders* m_borders = nullptr;
		std::map<std::pair<int, int>, int> m_masterpieces;
		std::optional<worldgen::Pond> m_lake;
		std::optional<worldgen::Block> m_white;
		std::pair<int, int> m_home{};
		mutable std::map<std::pair<int, int>, std::optional<worldgen::Block>> m_holes;
		mutable std::optional<std::array<std::array<std::optional<Small>, 2>, borders::MaxLands>> m_smalls;
		mutable std::optional<std::array<std::array<std::optional<worldgen::Block>, Neutrals>, borders::MaxLands>> m_neutrals;
		mutable std::optional<std::array<std::optional<worldgen::Block>, Neutrals>> m_valleyNeutrals;
		mutable std::optional<std::array<std::optional<worldgen::Block>, borders::MaxLands>> m_peaks;
		mutable std::optional<std::vector<Ring>> m_rings;
		// The room around a block for a ring (to the outer edge of the ring : what must stay out of it, a margin each) ; what it is short of
		double roomAt(worldgen::Infinite& plain, const borders::PeakKind& kind, const worldgen::Block& top, std::string* why) const;
		// The way of the stream of a ring and its spring ; its pit (rings)
		void pitOf(worldgen::Infinite& plain, Ring& ring) const;
		void springOf(worldgen::Infinite& plain, Ring& ring) const;
		mutable std::map<std::pair<int, int>, std::optional<worldgen::Block>> m_beyondPeaks;
		// (The summit of the Beyond's peak a region is part of)
		mutable std::map<std::pair<int, int>, std::optional<worldgen::Block>> m_beyondOf;
		std::optional<worldgen::Block> beyondOf(worldgen::Infinite& plain, int rx, int ry) const;
	};

	// What a plan of the borders leaves without room (empty : nothing) : the masterpiece of each land but the home's, its two small
	// dungeons, its neutral structures, its peak, the valley's structures ; set as the check of borders::Fit by UsePlacesCheck (a world
	// that cannot be finished is not kept : its next start is tried)
	std::string PlacesMissing(const borders::Plan& plan, worldgen::Infinite& world);
	// The masterpiece of the home land (lands.miniska HOME) stands in the region of the start : the where= of its kind
	// (Data/Dungeons : "valley" met when there is a valley, else "land" : its own land, as the others)
	bool HomeInValley();
	void UsePlacesCheck();
}
