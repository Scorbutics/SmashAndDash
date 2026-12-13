#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// The Etudes are data (SCRIPTING.md "The Etudes") : which one lies between two lands (Data/World/etudes.miniska ETUDES), and what each block
// of its band is in each state of it (Data/World/etudes/<name>.miniska : its cells, cell(...), its things, its texts), a script a pack adds or
// replaces. The borders know them by this interface only (plain C++) : who runs the scripts registers itself (World/Hooks/ScriptHooks.cpp,
// skalang : the game, the web worker, the labs) ; a program that does not has no Etude (its crossings between two lands : paper). The haunted
// cave is built in ("cave" : its rooms, World/Dungeon/Cave), its texts in its script.
namespace borders {
	// The state of an Etude : the season painted on its stones (-1 none), its lever (etude_<k> : the dam, the basin high ;
	// the kiln, lit), crossed once (etude_<k>_fini : open for good)
	struct EtudeState {
		int season = -1;
		bool lever = false;
		bool done = false;
	};

	// What a block of an Etude is : a cell, by its number (CellOf : its name, what it is, its drawing). 0 : out of it
	using EtudeCell = int;
	struct Cell {
		std::string name;
		// water (deep, nothing drawn), bed (shallow water dried : walked on), floor (walked on : its drawing over the ground, or over the water of
		// a wet Etude), wall (its drawing, solid), bedwall (a wall standing on a dried bed : the canvases), obstacle (a dried bed, an object on it :
		// its sprite, Sprites/Charsets/pnj<n>.png)
		enum class What { Out, Water, Bed, Floor, Wall, BedWall, Obstacle } what = What::Out;
		// Its drawing (Resources/Etude/<name>.png) ; an obstacle : its sprite
		std::string drawing;
		int sprite = 0;
		// Walked on
		bool walked() const { return what == What::Bed || what == What::Floor; }
		// Water under it (a wet Etude : its band water first, then dried)
		bool wet() const { return what == What::Water || what == What::Bed || what == What::BedWall || what == What::Obstacle; }
		bool shallow() const { return what == What::Bed || what == What::BedWall || what == What::Obstacle; }
	};
	namespace Cells {
		// Those built in : out of the Etude, the deck (its landings, its crest), the haunted cave's
		constexpr EtudeCell Out = 0, Deck = 1, Rock = 2, Mouth = 3, Curtain = 4, Chasm = 5, Ice = 6, CaveFloor = 7;
	}
	// The cell of a name (a new one : added, "line" its definition, "<name> <what> [<drawing> | <sprite>]") ; throws when the line is wrong
	// or says another thing than the cell of that name already
	EtudeCell DefineCell(const std::string& line);
	// The cell of a name, -1 : none
	EtudeCell CellNamed(const std::string& name);
	const Cell& CellOf(EtudeCell cell);

	// The rules of the Etudes, by their scripts (a thread each)
	class EtudeRules {
	public:
		virtual ~EtudeRules() = default;
		// The block of the band of an Etude (out of its landings and its crest), on the side "side" (EtudeSide : 0 its first land, 1 its second), at (u, t)
		// in its frame (along the border, across it : its sign the side), in that state : its cell (by name, its cells())
		virtual std::string cell(const std::string& etude, int side, double u, double t, const EtudeState& state) = 0;
		// Its cells, "<name> <what> [<drawing> | <sprite>]"
		virtual std::vector<std::string> cells(const std::string& etude) = 0;
		// What it places beside its stones and on its crest (InfiniteWriter) : "stones <dx> <dy> <event>" (beside each stone of a bank),
		// "aside <n> <event>" (n blocks from the middle of its crest, across the way) ; the event "<script>, <arguments>", $k $x $y
		virtual std::vector<std::string> things(const std::string& etude) = 0;
		// A text of it (NAME : as the carnet de route names it, HINT : as the people say it)
		virtual std::string text(const std::string& etude, const std::string& what) = 0;
		// The Etudes between the lands : "<key of land a> <key of land b> <name>" (Data/World/etudes.miniska ETUDES, a list a pack replaces
		// whole ; none : the LANDS of each Etude, Data/World/etudes/<name>.miniska)
		virtual std::vector<std::string> pairs() = 0;
		// The failures since the last call
		virtual std::vector<std::string> errors() = 0;
	};
	using EtudeRulesFactory = std::function<std::unique_ptr<EtudeRules>()>;
	void SetEtudeRules(EtudeRulesFactory factory);
	// The rules of this thread (made the first time it asks), null : none
	EtudeRules* Rules();

	// The Etude between two lands (their numbers, either order), "" : none (no rules : none)
	const std::string& EtudeBetween(int a, int b);
	// The Etude of two lands whatever their edges (an island of paper placed for it, a land with a moat among them : Borders addIslands), "" : none
	const std::string& EtudeOfPair(int a, int b);
	// The Etudes that stand inside a land when their two lands have no crossing of theirs (they touch by a ford of a moat, or no island of the
	// second ring : INSIDE in its file, the key of that land) : its name, the keys of its two lands, the key of the land it stands in
	struct EtudeInside {
		std::string name, a, b, land;
	};
	std::vector<EtudeInside> EtudesInside();
	// The side of a land in its Etude, as its cell(...) is told : 0 the first land of its pair, 1 the second
	int EtudeSide(const std::string& etude, int land);
	// Its cells defined (wet : some of them hold water) ; cached
	struct EtudeKind {
		std::vector<EtudeCell> cells;
		bool wet = false;
	};
	const EtudeKind& KindOf(const std::string& etude);
}
