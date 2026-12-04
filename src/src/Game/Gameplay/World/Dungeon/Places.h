#pragma once
#include <array>
#include <map>
#include <optional>
#include <utility>
#include "../Borders/Borders.h"
#include "../Generation/Infinite.h"

// Where the dungeons are (World/Dungeon/DungeonFiles SiteOf, the moats, the ford of the first cave) : in the painted world (World/Borders),
// the valley has the Tree (the region of the start : SiteOf), each land but the Racines its masterpiece (the Tree is theirs : the Pinceaux
// the workshop, the Forges the forge, the Marees the grotto), in a region of that land ; nothing else there. The Beyond, a world without
// borders : the regions drawn from their square (Chosen, FactionOf), the towers (Tower). Plain C++.
namespace dungeon {
	class Places {
	public:
		// No borders : the regions drawn, everywhere
		Places() = default;
		Places(worldgen::Infinite& plain, const borders::Borders* borders);
		// The kind of the dungeon of a region (the faction of its theme : 0 to 3, 4 the tower), none ; "home" : the region of the start (its
		// Tree is SiteOf's, none here)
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
		// its neighbours (its theme the neighbour's : "theme", a land 0 .. 3), their entrance on dry ground away from the paper, out of the
		// region of the start and of the masterpiece ; none : no room there. Drawn the first time they are asked for
		struct Small {
			worldgen::Block entrance;
			int theme = 0;
		};
		const std::array<std::array<std::optional<Small>, 2>, borders::Lands>& smalls(worldgen::Infinite& plain) const;
		// The small dungeons in the game (the others : the lab only, until they are built) : the first one of the Racines (Cut), of the Forges (Break)
		static bool SmallBuilt(int land, int which) {
			return which == 0 && (land == static_cast<int>(borders::Land::Racines) || land == static_cast<int>(borders::Land::Forges));
		}

	private:
		bool inside(int rx, int ry) const;
		const borders::Borders* m_borders = nullptr;
		std::map<std::pair<int, int>, int> m_masterpieces;
		std::optional<worldgen::Pond> m_lake;
		std::optional<worldgen::Block> m_white;
		std::pair<int, int> m_home{};
		mutable std::map<std::pair<int, int>, std::optional<worldgen::Block>> m_holes;
		mutable std::optional<std::array<std::array<std::optional<Small>, 2>, borders::Lands>> m_smalls;
	};
}
