#include "Etudes.h"
#include "Lands.h"
#include <algorithm>
#include <deque>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>

namespace {
	std::mutex& Lock() {
		static auto lock = std::mutex{};
		return lock;
	}

	// The cells, by their number (a deque : a cell keeps its place) ; those built in first
	std::deque<borders::Cell>& Table() {
		static auto table = [] {
			using What = borders::Cell::What;
			return std::deque<borders::Cell>{ { "out", What::Out, "", 0 }, { "deck", What::Floor, "deck", 0 }, { "rock", What::Wall, "cave_rock", 0 },
				{ "mouth", What::Floor, "cave_mouth", 0 }, { "curtain", What::Wall, "cave_curtain", 0 }, { "chasm", What::Wall, "cave_chasm", 0 },
				{ "ice", What::Floor, "cave_ice", 0 }, { "cave_floor", What::Floor, "cave_floor", 0 } };
		}();
		return table;
	}

	borders::Cell Parse(const std::string& line) {
		using What = borders::Cell::What;
		auto in = std::istringstream{ line };
		auto cell = borders::Cell{};
		auto what = std::string{};
		in >> cell.name >> what;
		static const auto whats = std::map<std::string, What>{ { "water", What::Water }, { "bed", What::Bed }, { "floor", What::Floor }, { "wall", What::Wall },
			{ "bedwall", What::BedWall }, { "obstacle", What::Obstacle } };
		const auto found = whats.find(what);
		if (cell.name.empty() || found == whats.end()) {
			throw std::invalid_argument{ "the cell \"" + line + "\" : <name> <water|bed|floor|wall|bedwall|obstacle> [<drawing> | <sprite>]" };
		}
		cell.what = found->second;
		if (cell.what == What::Obstacle) {
			if (!(in >> cell.sprite) || cell.sprite <= 0) {
				throw std::invalid_argument{ "the cell \"" + line + "\" : an obstacle, its sprite (a number)" };
			}
		} else if (cell.what != What::Water && cell.what != What::Bed) {
			if (!(in >> cell.drawing)) {
				throw std::invalid_argument{ "the cell \"" + line + "\" : its drawing (Resources/Etude/<drawing>.png)" };
			}
		}
		auto more = std::string{};
		if (in >> more) {
			throw std::invalid_argument{ "the cell \"" + line + "\" : \"" + more + "\" too many" };
		}
		return cell;
	}

	borders::EtudeRulesFactory& Factory() {
		static auto factory = borders::EtudeRulesFactory{};
		return factory;
	}
}

borders::EtudeCell borders::DefineCell(const std::string& line) {
	const auto cell = Parse(line);
	auto guard = std::lock_guard{ Lock() };
	auto& table = Table();
	for (auto i = std::size_t{ 0 }; i < table.size(); i++) {
		if (table[i].name == cell.name) {
			if (table[i].what != cell.what || table[i].drawing != cell.drawing || table[i].sprite != cell.sprite) {
				throw std::invalid_argument{ "the cell " + cell.name + " is defined otherwise already" };
			}
			return static_cast<EtudeCell>(i);
		}
	}
	table.push_back(cell);
	return static_cast<EtudeCell>(table.size() - 1);
}

borders::EtudeCell borders::CellNamed(const std::string& name) {
	auto guard = std::lock_guard{ Lock() };
	const auto& table = Table();
	for (auto i = std::size_t{ 0 }; i < table.size(); i++) {
		if (table[i].name == name) {
			return static_cast<EtudeCell>(i);
		}
	}
	return -1;
}

const borders::Cell& borders::CellOf(const EtudeCell cell) {
	auto guard = std::lock_guard{ Lock() };
	const auto& table = Table();
	return cell >= 0 && static_cast<std::size_t>(cell) < table.size() ? table[static_cast<std::size_t>(cell)] : table.front();
}

void borders::SetEtudeRules(EtudeRulesFactory factory) {
	auto guard = std::lock_guard{ Lock() };
	Factory() = std::move(factory);
}

borders::EtudeRules* borders::Rules() {
	thread_local auto rules = std::unique_ptr<EtudeRules>{};
	thread_local auto asked = false;
	if (!asked) {
		asked = true;
		auto factory = EtudeRulesFactory{};
		{
			auto guard = std::lock_guard{ Lock() };
			factory = Factory();
		}
		if (factory) {
			rules = factory();
		}
	}
	return rules.get();
}

const std::string& borders::EtudeBetween(const int a, const int b) {
	static const auto none = std::string{};
	// (Read once, by the first thread that asks : the same for all)
	static auto pairs = std::map<std::pair<int, int>, std::string>{};
	static auto once = std::once_flag{};
	std::call_once(once, [] {
		auto* rules = Rules();
		if (rules == nullptr) {
			return;
		}
		for (const auto& line : rules->pairs()) {
			auto in = std::istringstream{ line };
			auto x = -1, y = -1;
			auto name = std::string{};
			if (!(in >> x >> y >> name) || x < 0 || y < 0 || x == y) {
				throw std::runtime_error{ "Data/World/etudes.miniska ETUDES : \"" + line + "\" : <land a> <land b> <name>" };
			}
			pairs[{ std::min(x, y), std::max(x, y) }] = name;
		}
	});
	// (A land with a moat meets its neighbours by it : no Etude, Lands.h EdgeOf)
	if (borders::IsMoatLand(borders::LandOf(a)) || borders::IsMoatLand(borders::LandOf(b))) {
		return none;
	}
	const auto found = pairs.find({ std::min(a, b), std::max(a, b) });
	return found == pairs.end() ? none : found->second;
}

const borders::EtudeKind& borders::KindOf(const std::string& etude) {
	static auto kinds = std::map<std::string, EtudeKind>{};
	static auto lock = std::mutex{};
	{
		auto guard = std::lock_guard{ lock };
		if (const auto found = kinds.find(etude); found != kinds.end()) {
			return found->second;
		}
	}
	auto kind = EtudeKind{};
	if (auto* rules = Rules(); rules != nullptr) {
		for (const auto& line : rules->cells(etude)) {
			const auto cell = DefineCell(line);
			kind.cells.push_back(cell);
			kind.wet = kind.wet || CellOf(cell).wet();
		}
	}
	auto guard = std::lock_guard{ lock };
	return kinds.emplace(etude, std::move(kind)).first->second;
}
