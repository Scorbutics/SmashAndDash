// The hooks of the regions (Generation/Hooks.h) and the rules of the Etudes (Borders/Etudes.h) run by skalang : a VM of their own, with no
// engine and no native module but the mathematics (std.native.math : a hook, a rule is a pure function ; it imports at most other scripts,
// "wd:"), made for each writer, each thread (a thread natively, the world worker on the web). Used by the game (Packs), the web worker
// (WorldWorkerMain), the labs : UseScriptHooks.
#include <algorithm>
#include <filesystem>
#include <cstdio>
#include <tuple>
#include <memory>
#include <optional>
#include <map>
#include <set>
#include <sstream>
#include "Config/LoggerConfigLang.h"
#include "Service/ReservedKeywordsPool.h"
#include "Service/StatementParser.h"
#include "Service/SemanticTypeChecker.h"
#include "Service/TypeBuilder/TypeBuilder.h"
#include "Service/TypeBuilder/TypeBuildUnit.h"
#include "Service/TypeCrosser/TypeCrossExpression.h"
#include "Generator/BytecodeGenerator.h"
#include "Generator/Value/BytecodeScriptCache.h"
#include "Generator/Value/BytecodeScriptGenerationHelper.h"
#include "BytecodeInterpreter/BytecodeInterpreter.h"
#include "BytecodeInterpreter/BytecodeCoroutine.h"
#include "BytecodeInterpreter/BytecodeScript.h"
#include "BytecodeInterpreter/Value/BytecodeInterpreterTypes.h"
#include "NodeValue/ScriptAST.h"
#include "NodeValue/ScriptHandleAST.h"
#include "NodeValue/Symbol.h"
#include "Base/IO/Assets.h"
#include "Base/IO/Files/FileUtils.h"
#include "ScriptHooks.h"
#include "../../../Packs/Packs.h"
#include "../../../Packs/Served.h"
#include "std/module/math.h"
#include "../Borders/Etudes.h"
#include "../Borders/Lands.h"
#include "../Borders/Borders.h"
#include "../Dungeon/Places.h"
#include "../Chunks/ChunkGenerator.h"
#include "Service/ScriptNameBuilder.h"
#include "../Generation/Infinite.h"
#include "../Generation/Biomes.h"
#include "../Generation/City.h"
#include "../Generation/Hooks.h"
#include "../Generation/Noise.h"
#include "../Generation/Villages.h"
#include "Runtime/Service/BridgeBuilder.h"

namespace {
	// The verbs of the plan of a city (Generation/City.h) : City = import "bind:world.city" (src/scripts/world.city.miniska). They draw the
	// plan being made (start), in the city's own frame
	class CityModule : public ska::lang::Module<ska::bytecode::Interpreter> {
	public:
		explicit CityModule(ska::lang::ModuleConfiguration<ska::bytecode::Interpreter>& config) :
			ska::lang::Module<ska::bytecode::Interpreter>{ config, "world.city", "std:world.city" },
			m_builder(ska::BridgeBuilder<ska::bytecode::Interpreter>{ m_bridge }) {
			using ska::NodeValue;
			const auto integer = [](const NodeValue& v) { return static_cast<int>(v.nodeval<ska::Integer>()); };
			const auto text = [](const NodeValue& v) { return *v.nodeval<ska::StringShared>(); };
			m_builder.bindField("start", [this, integer](std::vector<NodeValue> a) {
				auto& p = *(m_plan = std::make_shared<worldgen::CityPlan>());
				p.x0 = integer(a[0]);
				p.y0 = integer(a[1]);
				p.width = integer(a[2]);
				p.height = integer(a[3]);
				if (p.width < 3 || p.height < 3 || p.width > worldgen::CityMost || p.height > worldgen::CityMost) {
					throw std::runtime_error{ "City.start : 3 to " + std::to_string(worldgen::CityMost) + " blocks a side" };
				}
				const auto size = static_cast<std::size_t>(p.width) * static_cast<std::size_t>(p.height);
				p.cells.assign(size, worldgen::CityCell::Garden);
				p.levels.assign(size, 0);
				p.paving.assign(size, 255);
				p.gate = { p.x0 + p.width / 2, p.y0 + p.height };
				p.middle = { p.x0 + p.width / 2, p.y0 + p.height / 2 };
				return NodeValue{};
			});
			m_builder.bindField("width", [this](std::vector<NodeValue>) { return NodeValue{ static_cast<ska::Integer>(plan().width) }; });
			m_builder.bindField("height", [this](std::vector<NodeValue>) { return NodeValue{ static_cast<ska::Integer>(plan().height) }; });
			m_builder.bindField("fill", [this, integer, text](std::vector<NodeValue> a) {
				const auto cell = worldgen::CityCellNamed(text(a[4]));
				rect("City.fill", integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), [&](std::size_t i) { plan().cells[i] = cell; });
				return NodeValue{};
			});
			m_builder.bindField("cell", [this, integer](std::vector<NodeValue> a) {
				const auto& p = plan();
				return NodeValue{ std::make_shared<std::string>(worldgen::CityCellName(p.cell(p.x0 + integer(a[0]), p.y0 + integer(a[1])))) };
			});
			m_builder.bindField("level", [this, integer](std::vector<NodeValue> a) {
				const auto level = integer(a[4]);
				if (level < 0 || level > 15) {
					throw std::runtime_error{ "City.level : 0 to 15" };
				}
				rect("City.level", integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), [&](std::size_t i) { plan().levels[i] = static_cast<std::uint8_t>(level); });
				return NodeValue{};
			});
			m_builder.bindField("levelAt", [this, integer](std::vector<NodeValue> a) {
				const auto& p = plan();
				return NodeValue{ static_cast<ska::Integer>(p.level(p.x0 + integer(a[0]), p.y0 + integer(a[1]))) };
			});
			m_builder.bindField("pave", [this, integer, text](std::vector<NodeValue> a) {
				auto& p = plan();
				const auto name = text(a[4]);
				auto index = std::uint8_t{ 255 };
				if (!name.empty()) {
					const auto found = std::find(p.pavings.begin(), p.pavings.end(), name);
					if (found == p.pavings.end()) {
						if (!worldgen::PavingDrawn(name)) {
							throw std::runtime_error{ "City.pave : no paving " + name + " drawn (ancient, mosaic, slab, cobble, pebble)" };
						}
						p.pavings.push_back(name);
					}
					index = static_cast<std::uint8_t>(std::find(p.pavings.begin(), p.pavings.end(), name) - p.pavings.begin());
				}
				rect("City.pave", integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), [&](std::size_t i) { p.paving[i] = index; });
				return NodeValue{};
			});
			m_builder.bindField("stairs", [this, integer](std::vector<NodeValue> a) {
				auto& p = plan();
				const auto x = integer(a[0]), y = integer(a[1]);
				rect("City.stairs", x, y, 1, 1, [&](std::size_t i) { p.cells[i] = worldgen::CityCell::Stairs; });
				p.stairs.push_back({ p.x0 + x, p.y0 + y });
				return NodeValue{};
			});
			m_builder.bindField("structure", [text](std::vector<NodeValue> a) {
				auto out = std::make_shared<ska::NodeValueArrayRaw>();
				const auto& structures = worldgen::BiomeKinds().structures();
				if (const auto found = structures.find(text(a[0])); found != structures.end()) {
					const auto& st = found->second;
					for (const auto n : { st.w, st.h, st.doorless ? -1 : st.door }) {
						out->push_back(NodeValue{ static_cast<ska::Integer>(n) });
					}
				}
				return NodeValue{ ska::NodeValueArray{ out } };
			});
			m_builder.bindField("building", [this, integer, text](std::vector<NodeValue> a) {
				const auto name = text(a[0]), kind = text(a[1]);
				if (kind != "house" && kind != "center" && kind != "shop") {
					throw std::runtime_error{ "City.building : the kind " + kind + " (house, center, shop)" };
				}
				const auto& st = structureOf("City.building", name);
				if (st.doorless) {
					throw std::runtime_error{ "City.building : " + name + " has no door (a piece : City.piece)" };
				}
				auto& p = plan();
				const auto x = integer(a[2]), y = integer(a[3]);
				rect("City.building", x, y, st.w, st.h, [&](std::size_t i) { p.cells[i] = worldgen::CityCell::Building; });
				p.buildings.push_back(worldgen::Building{ kind, "", p.x0 + x, p.y0 + y, st.w, st.h, st.door, st.h - 1, name, st.room });
				return NodeValue{};
			});
			m_builder.bindField("piece", [this, integer, text](std::vector<NodeValue> a) {
				const auto name = text(a[0]);
				const auto& st = structureOf("City.piece", name);
				auto& p = plan();
				const auto x = integer(a[1]), y = integer(a[2]);
				rect("City.piece", x, y, st.w, st.h, [&](std::size_t i) { p.cells[i] = worldgen::CityCell::Building; });
				p.pieces.push_back({ name, p.x0 + x, p.y0 + y });
				return NodeValue{};
			});
			m_builder.bindField("gate", [this, integer](std::vector<NodeValue> a) {
				auto& p = plan();
				p.gate = { p.x0 + integer(a[0]), p.y0 + p.height };
				return NodeValue{};
			});
			m_builder.bindField("middle", [this, integer](std::vector<NodeValue> a) {
				auto& p = plan();
				p.middle = { p.x0 + integer(a[0]), p.y0 + integer(a[1]) };
				return NodeValue{};
			});
			m_builder.bindField("lamps", [this](std::vector<NodeValue> a) {
				plan().lamps = a[0].nodeval<bool>();
				return NodeValue{};
			});
			m_builder.bindField("lamp", [this, text](std::vector<NodeValue> a) {
				const auto name = text(a[0]);
				const auto& st = structureOf("City.lamp", name);
				if (st.w != 1 || !st.doorless) {
					throw std::runtime_error{ "City.lamp : " + name + " is not a piece 1 block wide (door=-)" };
				}
				plan().lamps = true;
				plan().lamp = name;
				return NodeValue{};
			});
			m_builder.bindField("dice", [this, integer](std::vector<NodeValue> a) {
				const auto h = worldgen::H01(integer(a[0]), integer(a[1]), m_seed + 7919 * integer(a[2]));
				return NodeValue{ static_cast<ska::Integer>(std::min(999, static_cast<int>(h * 1000))) };
			});
			m_builder.generate();
		}
		~CityModule() override = default;

		// A new plan is asked : its dice
		void begin(std::int64_t seed) {
			m_plan = nullptr;
			m_seed = seed;
		}
		std::shared_ptr<worldgen::CityPlan> take() { return std::exchange(m_plan, nullptr); }

	private:
		worldgen::CityPlan& plan() {
			if (m_plan == nullptr) {
				throw std::runtime_error{ "City : no plan (City.start first)" };
			}
			return *m_plan;
		}
		template <class F>
		void rect(const char* verb, int x, int y, int w, int h, F&& f) {
			auto& p = plan();
			if (w < 0 || h < 0 || x < 0 || y < 0 || x + w > p.width || y + h > p.height) {
				throw std::runtime_error{ std::string{ verb } + " : (" + std::to_string(x) + ", " + std::to_string(y) + ") " + std::to_string(w) + " x "
					+ std::to_string(h) + " out of the plan (" + std::to_string(p.width) + " x " + std::to_string(p.height) + ")" };
			}
			for (auto b = y; b < y + h; b++) {
				for (auto a = x; a < x + w; a++) {
					f(static_cast<std::size_t>(b) * static_cast<std::size_t>(p.width) + static_cast<std::size_t>(a));
				}
			}
		}
		static const worldgen::Structure& structureOf(const char* verb, const std::string& name) {
			const auto& structures = worldgen::BiomeKinds().structures();
			const auto found = structures.find(name);
			if (found == structures.end()) {
				throw std::runtime_error{ std::string{ verb } + " : no [Structure " + name + "] (biomes.ini)" };
			}
			return found->second;
		}

		ska::BridgeBuilder<ska::bytecode::Interpreter> m_builder;
		std::shared_ptr<worldgen::CityPlan> m_plan;
		std::int64_t m_seed = 0;
	};

	// What a hook of the regions may ask of the region it is asked about (Generation/Hooks.h HookRegion) : Region = import "bind:world.region"
	// (src/scripts/world.region.miniska)
	class RegionModule : public ska::lang::Module<ska::bytecode::Interpreter> {
	public:
		explicit RegionModule(ska::lang::ModuleConfiguration<ska::bytecode::Interpreter>& config) :
			ska::lang::Module<ska::bytecode::Interpreter>{ config, "world.region", "std:world.region" },
			m_builder(ska::BridgeBuilder<ska::bytecode::Interpreter>{ m_bridge }) {
			using ska::NodeValue;
			m_builder.bindField("pit", [this](std::vector<NodeValue>) {
				auto out = std::make_shared<ska::NodeValueArrayRaw>();
				for (const auto value : m_region.pit) {
					out->push_back(NodeValue{ static_cast<ska::Integer>(value) });
				}
				return NodeValue{ ska::NodeValueArray{ out } };
			});
			m_builder.bindField("fords", [this](std::vector<NodeValue>) {
				auto out = std::make_shared<ska::NodeValueArrayRaw>();
				for (const auto& line : m_region.fords) {
					out->push_back(NodeValue{ std::make_shared<std::string>(line) });
				}
				return NodeValue{ ska::NodeValueArray{ out } };
			});
			m_builder.generate();
		}
		~RegionModule() override = default;
		void begin(const worldgen::HookRegion& region) { m_region = region; }

	private:
		ska::BridgeBuilder<ska::bytecode::Interpreter> m_builder;
		worldgen::HookRegion m_region;
	};

	// The verbs of the plan of a village (Generation/Villages.h) : Village = import "bind:world.village" (src/scripts/world.village.miniska).
	// They grow the village being made (start), in the blocks of the world
	class VillageModule : public ska::lang::Module<ska::bytecode::Interpreter> {
	public:
		// (A village keeps within this of its middle)
		static constexpr int Reach = 32;

		explicit VillageModule(ska::lang::ModuleConfiguration<ska::bytecode::Interpreter>& config) :
			ska::lang::Module<ska::bytecode::Interpreter>{ config, "world.village", "std:world.village" },
			m_builder(ska::BridgeBuilder<ska::bytecode::Interpreter>{ m_bridge }) {
			using ska::NodeValue;
			const auto integer = [](const NodeValue& v) { return static_cast<int>(v.nodeval<ska::Integer>()); };
			const auto text = [](const NodeValue& v) { return *v.nodeval<ska::StringShared>(); };
			const auto strings = [](const std::vector<std::string>& items) {
				auto out = std::make_shared<ska::NodeValueArrayRaw>();
				for (const auto& item : items) {
					out->push_back(NodeValue{ std::make_shared<std::string>(item) });
				}
				return NodeValue{ ska::NodeValueArray{ out } };
			};
			const auto ints = [](const std::vector<int>& items) {
				auto out = std::make_shared<ska::NodeValueArrayRaw>();
				for (const auto item : items) {
					out->push_back(NodeValue{ static_cast<ska::Integer>(item) });
				}
				return NodeValue{ ska::NodeValueArray{ out } };
			};
			m_builder.bindField("start", [this, integer](std::vector<NodeValue> a) {
				m_village = worldgen::Village{};
				m_village->center = { integer(a[0]), integer(a[1]) };
				return NodeValue{};
			});
			m_builder.bindField("mark", [this, integer, text](std::vector<NodeValue> a) {
				auto& set = setOf("Village.mark", text(a[4]));
				rect("Village.mark", integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), [&set](int x, int y) { set.insert({ x, y }); return false; });
				return NodeValue{};
			});
			m_builder.bindField("pave", [this, integer, text](std::vector<NodeValue> a) {
				const auto paving = text(a[4]);
				if (!paving.empty() && !worldgen::PavingDrawn(paving)) {
					throw std::runtime_error{ "Village.pave : no paving " + paving + " (ancient, mosaic, slab, cobble, pebble ; \"\" : the biome's)" };
				}
				auto& v = village("Village.pave");
				rect("Village.pave", integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), [&v, &paving](int x, int y) {
					if (paving.empty()) {
						v.paving.erase({ x, y });
					} else {
						v.paving[{ x, y }] = paving;
					}
					return false;
				});
				return NodeValue{};
			});
			m_builder.bindField("has", [this, integer, text](std::vector<NodeValue> a) {
				return NodeValue{ setOf("Village.has", text(a[2])).count({ integer(a[0]), integer(a[1]) }) > 0 };
			});
			m_builder.bindField("any", [this, integer, text](std::vector<NodeValue> a) {
				const auto& set = setOf("Village.any", text(a[4]));
				return NodeValue{ rect(nullptr, integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), [&set](int x, int y) { return set.count({ x, y }) > 0; }) };
			});
			m_builder.bindField("blocks", [this, ints, text](std::vector<NodeValue> a) {
				auto out = std::vector<int>{};
				for (const auto& [x, y] : setOf("Village.blocks", text(a[0]))) {
					out.push_back(x);
					out.push_back(y);
				}
				return ints(out);
			});
			m_builder.bindField("roofs", [this, strings](std::vector<NodeValue>) { return strings(kind().roofs); });
			m_builder.bindField("buildings", [this, strings](std::vector<NodeValue>) {
				auto out = std::vector<std::string>{};
				for (const auto& [name, weight] : kind().buildings) {
					out.push_back(name);
				}
				return strings(out);
			});
			m_builder.bindField("weights", [this, ints](std::vector<NodeValue>) {
				auto out = std::vector<int>{};
				for (const auto& [name, weight] : kind().buildings) {
					out.push_back(weight);
				}
				return ints(out);
			});
			m_builder.bindField("center", [this](std::vector<NodeValue>) { return NodeValue{ std::make_shared<std::string>(kind().center) }; });
			m_builder.bindField("structure", [ints, text](std::vector<NodeValue> a) {
				const auto found = Size(text(a[0]));
				return ints(found ? std::vector<int>{ found->w, found->h, found->door } : std::vector<int>{});
			});
			m_builder.bindField("building", [this, integer, text](std::vector<NodeValue> a) {
				const auto name = text(a[0]), kind = text(a[1]), roof = text(a[2]);
				if (kind != "house" && kind != "center" && kind != "shop") {
					throw std::runtime_error{ "Village.building : the kind " + kind + " (house, center, shop)" };
				}
				const auto size = Size(name);
				if (!size || size->door < 0) {
					throw std::runtime_error{ "Village.building : " + name + " is no building (house, center, a [Structure <name>] with a door)" };
				}
				if (name == "house" && roof.empty()) {
					throw std::runtime_error{ "Village.building : a house of the game has a roof (Village.roofs)" };
				}
				const auto x = integer(a[3]), y = integer(a[4]);
				village("Village.building");
				rect("Village.building", x, y, size->w, size->h, [](int, int) { return false; });
				const auto builtIn = name == "house" || name == "center";
				const auto room = builtIn ? std::string{} : worldgen::BiomeKinds().structures().at(name).room;
				m_village->buildings.push_back(worldgen::Building{ kind, name == "house" ? roof : "", x, y, size->w, size->h, size->door, size->h - 1, builtIn ? "" : name, room });
				return NodeValue{};
			});
			m_builder.bindField("dice", [this, integer](std::vector<NodeValue> a) {
				const auto h = worldgen::H01(integer(a[0]), integer(a[1]), m_seed + 7919 * integer(a[2]));
				return NodeValue{ static_cast<ska::Integer>(std::min(999, static_cast<int>(h * 1000))) };
			});
			m_builder.bindField("piece", [this, integer, text](std::vector<NodeValue> a) {
				const auto name = text(a[0]);
				const auto& structures = worldgen::BiomeKinds().structures();
				if (structures.find(name) == structures.end()) {
					throw std::runtime_error{ "Village.piece : " + name + " is no structure ([Structure <name>] of biomes.ini)" };
				}
				const auto size = Size(name);
				const auto x = integer(a[1]), y = integer(a[2]);
				village("Village.piece");
				rect("Village.piece", x, y, size->w, size->h, [](int, int) { return false; });
				m_village->pieces.push_back({ name, x, y });
				return NodeValue{};
			});
			m_builder.bindField("dress", [this](std::vector<NodeValue> a) {
				village("Village.dress").dressed = a[0].nodeval<bool>();
				return NodeValue{};
			});
			m_builder.bindField("ground", [this, integer](std::vector<NodeValue> a) {
				const auto x = integer(a[0]), y = integer(a[1]);
				village("Village.ground");
				if (std::abs(x - m_village->center.first) > 2 * Reach || std::abs(y - m_village->center.second) > 2 * Reach) {
					throw std::runtime_error{ "Village.ground : " + std::to_string(x) + " " + std::to_string(y) + " is too far from the middle : " + std::to_string(2 * Reach) + " blocks at most" };
				}
				return NodeValue{ std::make_shared<std::string>(m_ground ? m_ground(x, y) : std::string{ "land" }) };
			});
			m_builder.bindField("order", [ints](std::vector<NodeValue> a) {
				auto keys = std::vector<ska::Integer>{};
				for (const auto& item : *a[0].nodeval<ska::NodeValueArray>()) {
					keys.push_back(item.nodeval<ska::Integer>());
				}
				auto out = std::vector<int>(keys.size());
				for (auto i = std::size_t{ 0 }; i < out.size(); i++) {
					out[i] = static_cast<int>(i);
				}
				std::stable_sort(out.begin(), out.end(), [&keys](int x, int y) { return keys[static_cast<std::size_t>(x)] < keys[static_cast<std::size_t>(y)]; });
				return ints(out);
			});
			m_builder.generate();
		}
		~VillageModule() override = default;

		void begin(const worldgen::VillageSite& site) {
			m_village.reset();
			m_seed = site.seed;
			m_kind = site.biome;
			m_ground = site.ground;
		}
		// (Asked where it stands : its block the middle of an empty plan, the ground around it)
		void beginSite(const worldgen::VillageSite& site) {
			begin(site);
			m_village = worldgen::Village{};
			m_village->center = { site.x, site.y };
		}
		std::optional<worldgen::Village> take() { return std::exchange(m_village, std::nullopt); }

	private:
		struct Sized { int w, h, door; };
		static std::optional<Sized> Size(const std::string& name) {
			if (name == "house") {
				return Sized{ 4, 4, 2 };
			}
			if (name == "center") {
				return Sized{ 5, 5, 2 };
			}
			const auto& structures = worldgen::BiomeKinds().structures();
			const auto found = structures.find(name);
			if (found == structures.end()) {
				return std::nullopt;
			}
			return Sized{ found->second.w, found->second.h, found->second.doorless ? -1 : found->second.door };
		}
		const worldgen::BiomeKind& kind() const { return worldgen::BiomeKinds()[m_kind]; }
		worldgen::Village& village(const char* verb) {
			if (!m_village) {
				throw std::runtime_error{ std::string{ verb } + " : no plan (Village.start first)" };
			}
			return *m_village;
		}
		worldgen::Blocks& setOf(const char* verb, const std::string& what) {
			auto& v = village(verb);
			if (what == "road") return v.road;
			if (what == "footprint") return v.footprint;
			if (what == "flowers") return v.flowers;
			if (what == "yard") return v.yard;
			if (what == "pond") return v.pond;
			if (what == "ring") return v.pondRing;
			if (what == "deck") return v.deck;
			throw std::runtime_error{ std::string{ verb } + " : \"" + what + "\" (road, footprint, flowers, yard, pond, ring, deck)" };
		}
		// Each block of a rectangle (within Reach of the middle : a verb fails out of it ; none : a question, the blocks out of it are not)
		template <class F>
		bool rect(const char* verb, int x, int y, int w, int h, F&& f) {
			const auto& v = village(verb != nullptr ? verb : "Village.any");
			if (w < 0 || h < 0) {
				throw std::runtime_error{ std::string{ verb != nullptr ? verb : "Village.any" } + " : a negative size" };
			}
			const auto [cx, cy] = v.center;
			if (verb != nullptr && w > 0 && h > 0 && (std::abs(x - cx) > Reach || std::abs(y - cy) > Reach || std::abs(x + w - 1 - cx) > Reach || std::abs(y + h - 1 - cy) > Reach)) {
				throw std::runtime_error{ std::string{ verb } + " : (" + std::to_string(x - cx) + ", " + std::to_string(y - cy) + ") " + std::to_string(w) + " x " + std::to_string(h)
					+ " from the middle : " + std::to_string(Reach) + " blocks at most" };
			}
			for (auto b = y; b < y + h; b++) {
				for (auto a = x; a < x + w; a++) {
					if (f(a, b)) {
						return true;
					}
				}
			}
			return false;
		}

		ska::BridgeBuilder<ska::bytecode::Interpreter> m_builder;
		std::optional<worldgen::Village> m_village;
		std::int64_t m_seed = 0;
		worldgen::Kind m_kind = 0;
		std::function<std::string(int, int)> m_ground;
	};

	// A VM of its own : the scripts compiled once, their exports called or read
	class BareScripts {
	public:
		BareScripts() :
			m_parser(m_reservedKeywords),
			m_typeBuilder(m_parser, m_typeCrosser),
			m_typeChecker(m_parser, m_typeCrosser),
			m_generator(m_reservedKeywords),
			m_interpreter(m_parser, m_generator, m_reservedKeywords),
			m_modules(m_scriptCache.astCache, m_typeBuilder, m_typeChecker, m_reservedKeywords, m_parser, m_scriptCache, m_interpreter),
			m_math(m_modules),
			m_city(m_modules),
			m_village(m_modules),
			m_region(m_modules) {
		}

		CityModule& city() { return m_city; }
		VillageModule& village() { return m_village; }
		RegionModule& region() { return m_region; }

		// A script, compiled the first time (throws : it does not, the first time ; none after : nullopt)
		std::optional<std::size_t> compile(const std::string& path) {
			if (const auto found = m_compiled.find(path); found != m_compiled.end()) {
				return found->second;
			}
			if (m_failed.count(path) > 0) {
				return std::nullopt;
			}
			try {
				if (!ska::Assets::exists(path)) {
					throw std::runtime_error{ "no file " + path };
				}
				auto file = ska::Assets::stream(path);
				auto ast = m_parser.subParse(m_scriptCache.astCache, ska::FileUtils::getCanonicalPath(path), file);
				const auto& generated = m_generator.generate(m_scriptCache, ska::bytecode::ScriptGenerationHelper{ m_scriptCache, *ast });
				const auto index = generated.id();
				m_compiled.emplace(path, index);
				return index;
			} catch (const std::exception&) {
				m_failed.insert(path);
				throw;
			}
		}

		// The type of an export, none
		std::optional<ska::Type> typeOf(const std::size_t index, const std::string& name) {
			for (const auto& exported : m_scriptCache.getExportedSymbols(index)) {
				if (exported.has_value() && exported->symbol != nullptr && exported->symbol->name() == name) {
					return exported->symbol->type();
				}
			}
			return std::nullopt;
		}

		// A function it exports, called with these arguments : its result
		ska::NodeValue call(const std::size_t index, const std::string& name, std::vector<ska::NodeValue> arguments) {
			auto function = m_interpreter.exported(m_executor, index, m_scriptCache, name);
			auto coroutine = m_interpreter.start(m_executor, m_scriptCache, function, std::move(arguments));
			if (coroutine.suspended()) {
				throw std::runtime_error{ name + " cannot wait" };
			}
			return coroutine.result();
		}

		// A value it exports (a variable of the script)
		ska::NodeValue value(const std::size_t index, const std::string& name) {
			return m_interpreter.exported(m_executor, index, m_scriptCache, name);
		}

		static std::string Signature(const ska::Type& type) {
			auto text = std::stringstream{};
			text << type;
			return text.str();
		}

		// (An int[] : its numbers)
		static std::vector<int> Ints(const ska::NodeValue& value, const std::string& what) {
			if (!value.is<ska::NodeValueArray>()) {
				throw std::runtime_error{ what + " : not an int[]" };
			}
			auto out = std::vector<int>{};
			for (const auto& item : *value.nodeval<ska::NodeValueArray>()) {
				if (!item.is<ska::Integer>()) {
					throw std::runtime_error{ what + " : not an int[]" };
				}
				out.push_back(static_cast<int>(item.nodeval<ska::Integer>()));
			}
			return out;
		}
		static int Int(const ska::NodeValue& value, const std::string& what) {
			if (!value.is<ska::Integer>()) {
				throw std::runtime_error{ what + " : not an int" };
			}
			return static_cast<int>(value.nodeval<ska::Integer>());
		}

		static double Float(const ska::NodeValue& value, const std::string& what) {
			if (value.is<double>()) {
				return value.nodeval<double>();
			}
			if (value.is<ska::Integer>()) {
				return static_cast<double>(value.nodeval<ska::Integer>());
			}
			throw std::runtime_error{ what + " : not a float" };
		}

		// (A bool[] : its values)
		static std::vector<bool> Bools(const ska::NodeValue& value, const std::string& what) {
			if (!value.is<ska::NodeValueArray>()) {
				throw std::runtime_error{ what + " : not a bool[]" };
			}
			auto out = std::vector<bool>{};
			for (const auto& item : *value.nodeval<ska::NodeValueArray>()) {
				if (!item.is<bool>()) {
					throw std::runtime_error{ what + " : not a bool[]" };
				}
				out.push_back(item.nodeval<bool>());
			}
			return out;
		}
		static bool Bool(const ska::NodeValue& value, const std::string& what) {
			if (!value.is<bool>()) {
				throw std::runtime_error{ what + " : not a bool" };
			}
			return value.nodeval<bool>();
		}
		static std::string String(const ska::NodeValue& value, const std::string& what) {
			if (!value.is<ska::StringShared>()) {
				throw std::runtime_error{ what + " : not a string" };
			}
			return *value.nodeval<ska::StringShared>();
		}

		// (A string[] : its strings)
		static std::vector<std::string> Strings(const ska::NodeValue& value, const std::string& what) {
			if (!value.is<ska::NodeValueArray>()) {
				throw std::runtime_error{ what + " : not a string[]" };
			}
			auto out = std::vector<std::string>{};
			for (const auto& item : *value.nodeval<ska::NodeValueArray>()) {
				if (!item.is<ska::StringShared>()) {
					throw std::runtime_error{ what + " : not a string[]" };
				}
				out.push_back(*item.nodeval<ska::StringShared>());
			}
			return out;
		}

	private:
		ska::ReservedKeywordsPool m_reservedKeywords;
		ska::TypeCrosser m_typeCrosser;
		ska::StatementParser m_parser;
		ska::TypeBuilder m_typeBuilder;
		ska::SemanticTypeChecker m_typeChecker;
		ska::bytecode::ScriptCache m_scriptCache;
		ska::bytecode::Generator m_generator;
		ska::bytecode::Interpreter m_interpreter;
		ska::bytecode::Executor m_executor;
		ska::lang::ModuleConfiguration<ska::bytecode::Interpreter> m_modules;
		ska::lang::MathModule<ska::bytecode::Interpreter> m_math;
		CityModule m_city;
		VillageModule m_village;
		RegionModule m_region;
		std::map<std::string, std::size_t> m_compiled;
		std::set<std::string> m_failed;
	};

	// The function a hook exports : place(rx, ry, seed, land, kinds) : string[]
	constexpr const char* Function = "place";

	class ScriptHooks : public worldgen::RegionHooks {
	public:
		ScriptHooks() {
			m_folder = worldgen::RegionHooksFolder();
			auto files = ska::Assets::list(m_folder);
			std::sort(files.begin(), files.end());
			for (const auto& file : files) {
				const auto dot = file.rfind(".miniska");
				if (dot != std::string::npos && dot + 8 == file.size()) {
					m_names.push_back(file.substr(0, dot));
				}
			}
		}

		~ScriptHooks() override = default;

		const std::vector<std::string>& names() const override { return m_names; }

		std::vector<worldgen::HookPlace> place(const worldgen::HookRegion& region) override {
			auto out = std::vector<worldgen::HookPlace>{};
			m_scripts.region().begin(region);
			for (const auto& name : m_names) {
				try {
					const auto index = compile(name);
					if (!index) {
						continue;
					}
					auto kinds = std::make_shared<ska::NodeValueArrayRaw>();
					for (const auto& kind : region.kinds) {
						kinds->push_back(ska::NodeValue{ std::make_shared<std::string>(kind) });
					}
					auto arguments = std::vector<ska::NodeValue>{ ska::NodeValue{ static_cast<ska::Integer>(region.rx) }, ska::NodeValue{ static_cast<ska::Integer>(region.ry) },
						ska::NodeValue{ static_cast<ska::Integer>(region.seed) }, ska::NodeValue{ std::make_shared<std::string>(region.land) }, ska::NodeValue{ ska::NodeValueArray{ kinds } } };
					auto places = std::vector<worldgen::HookPlace>{};
					for (const auto& line : BareScripts::Strings(m_scripts.call(*index, Function, std::move(arguments)), "place returns a string[]")) {
						places.push_back(worldgen::ParseHookPlace(name, line, worldgen::Region));
					}
					out.insert(out.end(), places.begin(), places.end());
				} catch (const std::exception& e) {
					m_errors.push_back("hook " + name + ", region " + std::to_string(region.rx) + " " + std::to_string(region.ry) + " : " + e.what());
				}
			}
			return out;
		}

		std::vector<std::string> errors() override {
			auto out = std::move(m_errors);
			m_errors.clear();
			return out;
		}

	private:
		// (Its type checked the first time : place(rx : int, ry : int, seed : int, land : string, kinds : string[]) : string[])
		std::optional<std::size_t> compile(const std::string& name) {
			if (m_failed.count(name) > 0) {
				return std::nullopt;
			}
			try {
				const auto index = m_scripts.compile(m_folder + "/" + name + ".miniska");
				if (index && m_checked.insert(name).second) {
					check(*index);
				}
				return index;
			} catch (const std::exception& e) {
				m_failed.insert(name);
				m_errors.push_back("hook " + name + " : " + e.what());
				return std::nullopt;
			}
		}

		void check(const std::size_t index) {
			const auto type = m_scripts.typeOf(index, Function);
			if (!type) {
				throw std::runtime_error{ "no function place(rx: int, ry: int, seed: int, land: string, kinds: string[]): string[]" };
			}
			const auto wanted = std::vector<ska::ExpressionType>{ ska::ExpressionType::INT, ska::ExpressionType::INT, ska::ExpressionType::INT, ska::ExpressionType::STRING,
				ska::ExpressionType::ARRAY, ska::ExpressionType::ARRAY };
			auto fits = *type == ska::ExpressionType::FUNCTION && type->size() == wanted.size();
			for (auto i = std::size_t{ 0 }; fits && i < wanted.size(); i++) {
				fits = (*type)[i].type() == wanted[i];
			}
			if (!fits) {
				throw std::runtime_error{ "place is " + BareScripts::Signature(*type) + ", not function(rx: int, ry: int, seed: int, land: string, kinds: string[]): string[]" };
			}
		}

		BareScripts m_scripts;
		std::string m_folder;
		std::vector<std::string> m_names;
		std::set<std::string> m_checked;
		std::set<std::string> m_failed;
		std::vector<std::string> m_errors;
	};

	// The rules of the Etudes (Borders/Etudes.h) : Data/World/etudes/<name>.miniska, their pairs their LANDS (or a pack's Data/World/etudes.miniska ETUDES)
	class ScriptEtudes : public borders::EtudeRules {
	public:
		std::string cell(const std::string& etude, const int side, const double u, const double t, const borders::EtudeState& state) override {
			// (Asked again and again for the same blocks : the labs walk each state, the chunks are staged again ; a pure function)
			const auto key = std::make_tuple(etude, side, u, t, state.season, state.lever, state.done);
			if (const auto found = m_cells.find(key); found != m_cells.end()) {
				return found->second;
			}
			auto answer = std::string{};
			try {
				if (const auto index = load(etude)) {
					const auto result = m_scripts.call(*index, "cell", { ska::NodeValue{ static_cast<ska::Integer>(side) }, ska::NodeValue{ u }, ska::NodeValue{ t },
						ska::NodeValue{ static_cast<ska::Integer>(state.season) }, ska::NodeValue{ state.lever }, ska::NodeValue{ state.done } });
					if (!result.is<ska::StringShared>()) {
						throw std::runtime_error{ "cell returns a string" };
					}
					answer = *result.nodeval<ska::StringShared>();
					const auto& known = cells(etude);
					if (std::none_of(known.begin(), known.end(), [&answer](const std::string& line) { return line.rfind(answer + " ", 0) == 0; })) {
						throw std::runtime_error{ "cell returned \"" + answer + "\", not one of its CELLS" };
					}
				}
			} catch (const std::exception& e) {
				fail(etude, e.what());
				answer.clear();
			}
			if (m_cells.size() > 400000) {
				m_cells.clear();
			}
			m_cells.emplace(key, answer);
			return answer;
		}

		std::vector<std::string> cells(const std::string& etude) override { return strings(etude, "CELLS"); }
		std::vector<std::string> things(const std::string& etude) override { return strings(etude, "THINGS"); }

		std::string text(const std::string& etude, const std::string& what) override {
			try {
				if (const auto index = load(etude); index && m_scripts.typeOf(*index, what)) {
					const auto value = m_scripts.value(*index, what);
					return value.is<ska::StringShared>() ? *value.nodeval<ska::StringShared>() : std::string{};
				}
			} catch (const std::exception& e) {
				fail(etude, e.what());
			}
			return {};
		}

		// The list of a pack (Data/World/etudes.miniska ETUDES, whole) ; none : each Etude of the folder (the base's and each pack's) by its
		// LANDS, "<key of land a> <key of land b>"
		std::vector<std::string> pairs() override {
			try {
				if (const auto index = m_scripts.compile("./Data/World/etudes.miniska"); index && m_scripts.typeOf(*index, "ETUDES")) {
					auto listed = BareScripts::Strings(m_scripts.value(*index, "ETUDES"), "Data/World/etudes.miniska ETUDES");
					if (!listed.empty()) {
						return listed;
					}
				}
			} catch (const std::exception& e) {
				m_errors.push_back(std::string{ "Data/World/etudes.miniska : " } + e.what());
			}
			auto out = std::vector<std::string>{};
			for (const auto& name : ska::Assets::list("Data/World/etudes")) {
				constexpr auto Extension = std::string_view{ ".miniska" };
				if (name.size() <= Extension.size() || name.compare(name.size() - Extension.size(), Extension.size(), Extension) != 0) {
					continue;
				}
				const auto etude = name.substr(0, name.size() - Extension.size());
				try {
					if (const auto index = load(etude); index && m_scripts.typeOf(*index, "LANDS")) {
						const auto value = m_scripts.value(*index, "LANDS");
						if (!value.is<ska::StringShared>()) {
							throw std::runtime_error{ "LANDS is a string, \"<key of land a> <key of land b>\"" };
						}
						out.push_back(*value.nodeval<ska::StringShared>() + " " + etude);
					}
				} catch (const std::exception& e) {
					fail(etude, e.what());
				}
			}
			return out;
		}

		std::vector<std::string> errors() override {
			auto out = std::move(m_errors);
			m_errors.clear();
			return out;
		}

	private:
		std::optional<std::size_t> load(const std::string& etude) {
			if (m_failed.count(etude) > 0) {
				return std::nullopt;
			}
			try {
				return m_scripts.compile("./Data/World/etudes/" + etude + ".miniska");
			} catch (const std::exception& e) {
				fail(etude, e.what());
				return std::nullopt;
			}
		}

		std::vector<std::string> strings(const std::string& etude, const std::string& name) {
			try {
				if (const auto index = load(etude); index && m_scripts.typeOf(*index, name)) {
					return BareScripts::Strings(m_scripts.value(*index, name), name);
				}
			} catch (const std::exception& e) {
				fail(etude, e.what());
			}
			return {};
		}

		// (Told once : the Etude is drawn as none after)
		void fail(const std::string& etude, const std::string& why) {
			if (m_failed.insert(etude).second) {
				m_errors.push_back("Etude " + etude + " (Data/World/etudes/" + etude + ".miniska) : " + why);
				std::fprintf(stderr, "%s\n", m_errors.back().c_str());
			}
		}

		BareScripts m_scripts;
		std::map<std::tuple<std::string, int, double, double, int, bool, bool>, std::string> m_cells;
		std::set<std::string> m_failed;
		std::vector<std::string> m_errors;
	};
}

namespace {
	// A land of its own file (Data/World/lands/<key>.miniska)
	struct LandFile {
		std::string key;
		bool faction = false, open = false, blank = false;
		int season = -1, like = -1;
		std::string place, outpost, edge, peak = "snow", name, the, holds, saying;
		std::string of, master, banner, creed, masterpiece, outside, peace, wakes, unfinished;
		std::vector<std::string> floors;
	};

	// (A text as skalang reads it)
	std::string Quoted(const std::string& text, const std::string& what) {
		if (text.find_first_of("\"\\\n") != std::string::npos) {
			throw std::runtime_error{ what + " : no \", \\ nor line break in a text" };
		}
		return "\"" + text + "\"";
	}

	template <class T, class F>
	std::string List(const std::vector<T>& values, F written, const char* empty) {
		if (values.empty()) {
			return std::string{ "[]: " } + empty;
		}
		auto out = std::string{ "[" };
		for (std::size_t k = 0; k < values.size(); k++) {
			out += (k == 0 ? "" : ", ") + written(values[k]);
		}
		return out + "]";
	}
}

namespace {
	// (The order of the lands of the save played : worldgen::UseLandOrder)
	std::vector<std::string>& SavedOrder() {
		static auto order = std::vector<std::string>{};
		return order;
	}
	// (What the save placed : worldgen::UseLandOrder)
	std::optional<worldgen::Placed>& SavedPlaced() {
		static auto placed = std::optional<worldgen::Placed>{};
		return placed;
	}

}

std::string worldgen::GatheredLands(std::vector<std::string>& errors) {
	constexpr auto Path = "Data/World/lands.miniska";
	try {
		// (A pack that has its own lands.miniska, whole : as it is, a pack of before the files of the lands ; a world whose lands have no
		// files (the world worker : it is sent lands.miniska gathered) : as it is)
		if (ska::Assets::readAll(Path).size() > 1) {
			return {};
		}
		auto files = std::vector<std::string>{};
		for (const auto& name : ska::Assets::list("Data/World/lands")) {
			constexpr auto Extension = std::string_view{ ".miniska" };
			if (name.size() > Extension.size() && name.compare(name.size() - Extension.size(), Extension.size(), Extension) == 0) {
				files.push_back(name.substr(0, name.size() - Extension.size()));
			}
		}
		if (files.empty()) {
			return {};
		}
		auto scripts = BareScripts{};
		// Their place (Data/World/layout.miniska ; a value left out : none, the lands by their key)
		auto order = std::vector<std::string>{};
		auto without = std::vector<std::string>{};
		auto around = std::vector<std::string>{};
		auto sea = std::string{}, home = std::string{}, start = std::string{ "vallee" };
		auto islands = std::vector<std::string>{};
		// (What the layout says : a value it says wins, whole ; one it leaves out, the files of the lands say it, below)
		auto declared = std::set<std::string>{};
		if (const auto layout = ska::Assets::exists("./Data/World/layout.miniska") ? scripts.compile("./Data/World/layout.miniska") : std::nullopt) {
			for (const auto* name : { "LANDS", "AROUND", "ISLANDS", "SEA", "HOME" }) {
				if (scripts.typeOf(*layout, name)) {
					declared.insert(name);
				}
			}
			const auto strings = [&](const char* name, std::vector<std::string>& to) {
				if (scripts.typeOf(*layout, name)) {
					to = BareScripts::Strings(scripts.value(*layout, name), std::string{ "layout.miniska " } + name);
				}
			};
			const auto string = [&](const char* name, std::string& to) {
				if (scripts.typeOf(*layout, name)) {
					to = BareScripts::String(scripts.value(*layout, name), std::string{ "layout.miniska " } + name);
				}
			};
			strings("LANDS", order);
			strings("WITHOUT", without);
			strings("AROUND", around);
			strings("ISLANDS", islands);
			// (A save : its own ring and islands, those of the layout it never placed in its outer rings)
			if (const auto& placed = SavedPlaced()) {
				around = placed->around;
				islands = placed->isles;
			}
			string("SEA", sea);
			string("HOME", home);
			string("START", start);
		}
		// What the file of each land says of its place, the layout leaving it out (a pack's land places itself) : ORDER (its place among the
		// lands, their numbers), RING (its place around the valley), SEA, HOME (true : it is), ISLAND (the coast it stands off : an island)
		struct OwnPlace {
			int order = 1 << 20;
			int ring = 1 << 20;
			bool sea = false;
			bool home = false;
			std::string island;
		};
		auto own = std::map<std::string, OwnPlace>{};
		for (const auto& key : files) {
			const auto index = scripts.compile("./Data/World/lands/" + key + ".miniska");
			auto& place = own[key];
			if (!index) {
				continue;
			}
			const auto what = [&key](const char* name) { return "lands/" + key + ".miniska " + name; };
			if (scripts.typeOf(*index, "ORDER")) {
				place.order = static_cast<int>(BareScripts::Int(scripts.value(*index, "ORDER"), what("ORDER")));
			}
			if (scripts.typeOf(*index, "RING")) {
				place.ring = static_cast<int>(BareScripts::Int(scripts.value(*index, "RING"), what("RING")));
			}
			if (scripts.typeOf(*index, "SEA")) {
				place.sea = BareScripts::Bool(scripts.value(*index, "SEA"), what("SEA"));
			}
			if (scripts.typeOf(*index, "HOME")) {
				place.home = BareScripts::Bool(scripts.value(*index, "HOME"), what("HOME"));
			}
			if (scripts.typeOf(*index, "ISLAND")) {
				place.island = BareScripts::String(scripts.value(*index, "ISLAND"), what("ISLAND"));
			}
		}
		if (declared.count("ISLANDS") == 0 && !SavedPlaced()) {
			for (const auto& key : files) {
				if (!own[key].island.empty()) {
					islands.push_back(key + " " + own[key].island);
				}
			}
		}
		// Their order : those of the save first (UseLandOrder : their numbers kept), then those listed, then the others by their ORDER and
		// their key ; the land with no faction last
		const auto out = [&without](const std::string& key) { return std::find(without.begin(), without.end(), key) != without.end(); };
		auto keys = std::vector<std::string>{};
		// (A land of the save whose file is not in play any more, its pack taken away : kept in its place, blank ; the valley excepted)
		auto gone = std::vector<std::string>{};
		for (const auto& key : SavedOrder()) {
			const auto here = std::find(files.begin(), files.end(), key) != files.end();
			if (!here && key != start && std::find(keys.begin(), keys.end(), key) == keys.end()) {
				keys.push_back(key);
				gone.push_back(key);
			} else if (here && !out(key) && std::find(keys.begin(), keys.end(), key) == keys.end()) {
				keys.push_back(key);
			}
		}
		for (const auto& key : order) {
			if (std::find(files.begin(), files.end(), key) != files.end() && !out(key) && std::find(keys.begin(), keys.end(), key) == keys.end()) {
				keys.push_back(key);
			}
		}
		auto rest = files;
		std::stable_sort(rest.begin(), rest.end(), [&own](const std::string& a, const std::string& b) {
			return std::make_pair(own[a].order, a) < std::make_pair(own[b].order, b);
		});
		for (const auto& key : rest) {
			if (!out(key) && std::find(keys.begin(), keys.end(), key) == keys.end()) {
				keys.push_back(key);
			}
		}
		// (The sea and the land of the start's masterpiece the layout leaves out : the first land that says it is)
		for (const auto& key : keys) {
			if (declared.count("SEA") == 0 && sea.empty() && own.count(key) > 0 && own[key].sea) {
				sea = key;
			}
			if (declared.count("HOME") == 0 && home.empty() && own.count(key) > 0 && own[key].home) {
				home = key;
			}
		}
		// (An island of the layout whose land or coast no pack in play brings : not placed, the land in the ring then ; a save's own are all
		// there, those gone kept blank)
		if (!SavedPlaced()) {
			const auto here = [&keys](const std::string& key) { return key == "beyond" || std::find(keys.begin(), keys.end(), key) != keys.end(); };
			islands.erase(std::remove_if(islands.begin(), islands.end(), [&here](const std::string& line) {
				auto words = std::istringstream{ line };
				auto land = std::string{}, coast = std::string{};
				return (words >> land >> coast) && (!here(land) || !here(coast));
			}), islands.end());
		}
		// The Beyond and the tower (and the words of a land gone)
		const auto beyond = scripts.compile("./Data/World/beyond.miniska");
		const auto said = [&](const char* name) { return BareScripts::String(scripts.value(*beyond, name), std::string{ "beyond.miniska " } + name); };
		auto lands = std::vector<LandFile>{};
		for (const auto& key : keys) {
			if (std::find(gone.begin(), gone.end(), key) != gone.end()) {
				// (A faction still, so that the numbers after it stay ; nothing of it is placed : borders::IsBlank)
				auto land = LandFile{ key };
				land.faction = true;
				land.blank = true;
				land.season = 0;
				land.like = 0;
				land.place = "land";
				land.outpost = "ways";
				land.edge = "paper";
				land.name = said("BLANK_NAME");
				land.the = said("BLANK_THE");
				land.holds = said("BLANK_HOLDS");
				land.saying = said("BLANK_SAYING");
				land.of = said("BLANK_THE");
				// (No masterpiece : one floor with no name, an empty list has no type in a list)
				land.floors = { "" };
				lands.push_back(std::move(land));
				continue;
			}
			const auto path = "./Data/World/lands/" + key + ".miniska";
			const auto index = scripts.compile(path);
			const auto what = [&key](const char* name) { return "lands/" + key + ".miniska " + name; };
			const auto text = [&](const char* name) {
				if (!scripts.typeOf(*index, name)) {
					throw std::runtime_error{ what(name) + " : missing" };
				}
				return BareScripts::String(scripts.value(*index, name), what(name));
			};
			auto land = LandFile{ key };
			land.faction = BareScripts::Bool(scripts.value(*index, "FACTION"), what("FACTION"));
			land.open = BareScripts::Bool(scripts.value(*index, "OPEN"), what("OPEN"));
			land.season = BareScripts::Int(scripts.value(*index, "SEASON"), what("SEASON"));
			land.like = BareScripts::Int(scripts.value(*index, "LIKE"), what("LIKE"));
			land.place = text("PLACE");
			land.outpost = text("OUTPOST");
			// (EDGE left out : an island's its moat, the others' the paper)
			const auto isle = std::any_of(islands.begin(), islands.end(), [&key](const std::string& line) { return line.substr(0, line.find(' ')) == key; });
			land.edge = scripts.typeOf(*index, "EDGE") ? text("EDGE") : isle ? "moat" : "paper";
			// (A save : a land of its ring has the edge its world was written with, a moat if its plan has its fords, else the paper)
			if (const auto& placed = SavedPlaced(); placed && !isle && std::find(placed->around.begin(), placed->around.end(), key) != placed->around.end()) {
				const auto moat = std::find(placed->moats.begin(), placed->moats.end(), key) != placed->moats.end();
				land.edge = !moat ? "paper" : land.edge.rfind("moat", 0) == 0 ? land.edge : "moat";
			}
			// (PEAK left out : its peak under the eternal snow ; another : a kind of peak, Data/World/peaks/<kind>.ini, borders::PeakKind)
			land.peak = scripts.typeOf(*index, "PEAK") ? text("PEAK") : "snow";
			// (A kind no pack in play brings : the snow, borders::SetLandSetup)
			if (land.peak != "snow" && ska::Assets::exists("./Data/World/peaks/" + land.peak + ".ini")) {
				if (const auto wrong = borders::ParsePeakKind(land.peak).second; !wrong.empty()) {
					throw std::runtime_error{ what("PEAK") + " : " + wrong };
				}
			}
			land.name = text("NAME");
			land.the = text("THE");
			land.holds = text("HOLDS");
			land.saying = text("SAYING");
			if (land.faction) {
				land.of = text("OF");
				land.master = text("MASTER");
				land.banner = text("BANNER");
				land.creed = text("CREED");
				land.masterpiece = text("MASTERPIECE");
				land.floors = BareScripts::Strings(scripts.value(*index, "FLOORS"), what("FLOORS"));
				land.outside = text("OUTSIDE");
				land.peace = text("PEACE");
				land.wakes = text("WAKES");
				land.unfinished = text("UNFINISHED");
			}
			lands.push_back(std::move(land));
		}
		// (The land with no faction, the valley : one at most, last)
		std::stable_partition(lands.begin(), lands.end(), [](const LandFile& land) { return land.faction; });
		const auto factions = static_cast<int>(std::count_if(lands.begin(), lands.end(), [](const LandFile& land) { return land.faction; }));
		if (static_cast<int>(lands.size()) - factions > 1) {
			throw std::runtime_error{ "one land with no faction at most (the valley)" };
		}
		const auto* valley = static_cast<int>(lands.size()) > factions ? &lands.back() : nullptr;
		const auto numberOf = [&lands, factions](const std::string& key) {
			for (auto k = 0; k < factions; k++) {
				if (lands[static_cast<std::size_t>(k)].key == key) {
					return k;
				}
			}
			return -1;
		};
		// Around the valley : those listed there, then the other lands of a faction but the islands, by their RING and their number
		auto ring = std::vector<int>{};
		for (const auto& key : around) {
			if (const auto n = numberOf(key); n >= 0 && std::find(ring.begin(), ring.end(), n) == ring.end()) {
				ring.push_back(n);
			}
		}
		auto byRing = std::vector<int>{};
		for (auto k = 0; k < factions; k++) {
			byRing.push_back(k);
		}
		std::stable_sort(byRing.begin(), byRing.end(), [&](int a, int b) {
			const auto& ka = lands[static_cast<std::size_t>(a)].key;
			const auto& kb = lands[static_cast<std::size_t>(b)].key;
			return (own.count(ka) > 0 ? own[ka].ring : 1 << 20) < (own.count(kb) > 0 ? own[kb].ring : 1 << 20);
		});
		for (const auto k : byRing) {
			if (SavedPlaced()) {
				break;
			}
			const auto& key = lands[static_cast<std::size_t>(k)].key;
			const auto isle = std::any_of(islands.begin(), islands.end(), [&key](const std::string& line) { return line.substr(0, line.find(' ')) == key; });
			if (!isle && std::find(ring.begin(), ring.end(), k) == ring.end()) {
				ring.push_back(k);
			}
		}
		if (std::none_of(lands.begin(), lands.end(), [&start](const LandFile& land) { return land.key == start; })) {
			throw std::runtime_error{ "layout.miniska START : no land \"" + start + "\"" };
		}
		// (The land whose masterpiece stands in the valley no pack in play brings : the first of the ring's instead)
		if (((!home.empty() && numberOf(home) < 0) || (home.empty() && declared.count("HOME") == 0)) && !ring.empty()) {
			home = lands[static_cast<std::size_t>(ring.front())].key;
		}
		// The module, as the scripts and the generator read it
		const auto of = [&lands](auto field, std::size_t count) {
			auto values = std::vector<decltype(field(lands.front()))>{};
			for (std::size_t k = 0; k < count; k++) {
				values.push_back(field(lands[k]));
			}
			return values;
		};
		const auto all = lands.size(), n = static_cast<std::size_t>(factions);
		const auto texts = [](const std::vector<std::string>& values, const char* what) {
			return List(values, [what](const std::string& text) { return Quoted(text, what); }, "string");
		};
		const auto numbers = [](const std::vector<int>& values) { return List(values, [](int v) { return std::to_string(v); }, "int"); };
		const auto bools = [](const std::vector<bool>& values) { return List(values, [](bool v) { return std::string{ v ? "true" : "false" }; }, "bool"); };
		// (The names, by the number of the land : the lands, then the valley (in a world without one, the tower) at borders::ValleyNumber, the
		// Beyond at BeyondNumber ; nothing between)
		const auto named = [&](auto field, const std::string& tower, const std::string& far) {
			auto values = of(field, n);
			values.resize(static_cast<std::size_t>(borders::ValleyNumber));
			values.push_back(valley != nullptr ? field(*valley) : tower);
			values.push_back(far);
			return values;
		};
		const auto keysOf = of([](const LandFile& l) { return l.key; }, all);
		auto text = std::string{};
		text += "# The lands of the world, gathered by the game from their files (Data/World/lands/<key>.miniska, their place Data/World/layout.miniska,\n";
		text += "# the Beyond and the tower Data/World/beyond.miniska ; World/Hooks/ScriptHooks GatheredLands ; SCRIPTING.md \"The lands as files\") : do not\n";
		text += "# change this file, change theirs. This one is the base's (checked : ctest -R sad_lands ; tools/border-lab lands --write) ; with packs,\n";
		text += "# the game reads it gathered from theirs too. The numbers : the lands of a faction 0 .. N - 1 (KEYS to EDGES : then the valley's) ;\n";
		text += "# the names, the texts of the dungeons by the number of the land : the valley (of the dungeons : the tower) 8, the Beyond 9.\n";
		text += "KEYS = " + texts(keysOf, "KEYS") + "\n";
		text += "SEASONS = " + numbers(of([](const LandFile& l) { return l.season; }, all)) + "\n";
		text += "AROUND = " + numbers(ring) + "\n";
		text += "SEA = " + std::to_string(numberOf(sea)) + "\n";
		text += "HOME = " + std::to_string(numberOf(home)) + "\n";
		text += "LIKE = " + numbers(of([](const LandFile& l) { return l.like; }, all)) + "\n";
		text += "FACTION = " + bools(of([](const LandFile& l) { return l.faction; }, all)) + "\n";
		text += "OPEN = " + bools(of([](const LandFile& l) { return l.open; }, all)) + "\n";
		text += "PLACE = " + texts(of([](const LandFile& l) { return l.place; }, all), "PLACE") + "\n";
		text += "OUTPOST = " + texts(of([](const LandFile& l) { return l.outpost; }, all), "OUTPOST") + "\n";
		text += "EDGES = " + texts(of([](const LandFile& l) { return l.edge; }, all), "EDGES") + "\n";
		text += "PEAKS = " + texts(of([](const LandFile& l) { return l.peak; }, all), "PEAKS") + "\n";
		// (Only when a land of the save is gone : the base's file the same)
		if (!gone.empty()) {
			text += "BLANK = " + bools(of([](const LandFile& l) { return l.blank; }, all)) + "\n";
		}
		text += "START = " + Quoted(start, "START") + "\n";
		// (The islands, "<land> <coast>" : the layout's, else those the files of the lands say ; read with the layout, World/Borders)
		text += "ISLANDS = " + texts(islands, "ISLANDS") + "\n";
		text += "\n# Their names : capitalised, in a sentence, after \"des terres\" (the factions) ; what the stones of a crossing say a land holds ; what anyone says of it\n";
		text += "NAMES = " + texts(named([](const LandFile& l) { return l.name; }, said("TOWER_NAME"), said("NAME")), "NAMES") + "\n";
		text += "THE = " + texts(named([](const LandFile& l) { return l.the; }, said("TOWER_THE"), said("THE")), "THE") + "\n";
		text += "OF = " + texts(of([](const LandFile& l) { return l.of; }, n), "OF") + "\n";
		text += "HOLDS = " + texts(named([](const LandFile& l) { return l.holds; }, "", said("HOLDS")), "HOLDS") + "\n";
		text += "SAYINGS = " + texts(named([](const LandFile& l) { return l.saying; }, "", said("SAYING")), "SAYINGS") + "\n";
		text += "\n# The factions : their masters, the banners of their masterpieces, their creeds ; their masterpieces, their floors ; outside, in peace,\n";
		text += "# the master waking (then the tower's) ; not yet opened\n";
		text += "MASTERS = " + texts(of([](const LandFile& l) { return l.master; }, n), "MASTERS") + "\n";
		text += "BANNERS = " + texts(of([](const LandFile& l) { return l.banner; }, n), "BANNERS") + "\n";
		text += "CREEDS = " + texts(of([](const LandFile& l) { return l.creed; }, n), "CREEDS") + "\n";
		text += "MASTERPIECES = " + texts(of([](const LandFile& l) { return l.masterpiece; }, n), "MASTERPIECES") + "\n";
		text += "FLOORS = " + List(of([](const LandFile& l) { return l.floors; }, n), [&texts](const std::vector<std::string>& floors) { return texts(floors, "FLOORS"); }, "string[]") + "\n";
		auto outside = of([](const LandFile& l) { return l.outside; }, n), peace = of([](const LandFile& l) { return l.peace; }, n), wakes = of([](const LandFile& l) { return l.wakes; }, n);
		for (auto* list : { &outside, &peace, &wakes }) {
			list->resize(static_cast<std::size_t>(borders::ValleyNumber));
		}
		outside.push_back(said("TOWER_OUTSIDE"));
		peace.push_back(said("TOWER_PEACE"));
		wakes.push_back(said("TOWER_WAKES"));
		text += "OUTSIDE = " + texts(outside, "OUTSIDE") + "\n";
		text += "PEACE = " + texts(peace, "PEACE") + "\n";
		text += "WAKES = " + texts(wakes, "WAKES") + "\n";
		text += "UNFINISHED = " + texts(of([](const LandFile& l) { return l.unfinished; }, n), "UNFINISHED") + "\n";
		return text;
	} catch (const std::exception& e) {
		errors.push_back(std::string{ "the files of the lands (Data/World/lands) : " } + e.what() + " (Data/World/lands.miniska read as it is)");
		std::fprintf(stderr, "%s\n", errors.back().c_str());
		return {};
	}
}

std::vector<std::string> worldgen::ReadLandSetup() {
	// (Data/World/lands.miniska without KEYS : no land)
	auto errors = std::vector<std::string>{};
	try {
		auto scripts = BareScripts{};
		const auto path = std::string{ "./Data/World/lands.miniska" };
		const auto index = scripts.compile(path);
		if (!index || !scripts.typeOf(*index, "KEYS")) {
			return errors;
		}
		auto setup = borders::LandSetup{};
		setup.keys = BareScripts::Strings(scripts.value(*index, "KEYS"), "KEYS");
		setup.seasons = BareScripts::Ints(scripts.value(*index, "SEASONS"), "SEASONS");
		setup.around = BareScripts::Ints(scripts.value(*index, "AROUND"), "AROUND");
		setup.like = BareScripts::Ints(scripts.value(*index, "LIKE"), "LIKE");
		setup.sea = BareScripts::Int(scripts.value(*index, "SEA"), "SEA");
		setup.home = BareScripts::Int(scripts.value(*index, "HOME"), "HOME");
		// The traits of each land (FACTION, OPEN, PLACE, OUTPOST, START) : the land with no faction, the valley, is last in KEYS and taken out of
		// the lists of the factions (its number stays N, after them). A pack without them : the valley of the base after its lands
		auto startKey = std::string{};
		if (scripts.typeOf(*index, "FACTION")) {
			const auto faction = BareScripts::Bools(scripts.value(*index, "FACTION"), "FACTION");
			const auto open = BareScripts::Bools(scripts.value(*index, "OPEN"), "OPEN");
			const auto place = BareScripts::Strings(scripts.value(*index, "PLACE"), "PLACE");
			const auto outpost = BareScripts::Strings(scripts.value(*index, "OUTPOST"), "OUTPOST");
			// (EDGES : a pack of before them, none : an island's a moat, the others' the paper)
			const auto edges = scripts.typeOf(*index, "EDGES") ? BareScripts::Strings(scripts.value(*index, "EDGES"), "EDGES") : std::vector<std::string>{};
			// (PEAKS : a pack of before them, none : every peak under the snow)
			const auto peaks = scripts.typeOf(*index, "PEAKS") ? BareScripts::Strings(scripts.value(*index, "PEAKS"), "PEAKS") : std::vector<std::string>{};
			const auto blank = scripts.typeOf(*index, "BLANK") ? BareScripts::Bools(scripts.value(*index, "BLANK"), "BLANK") : std::vector<bool>{};
			for (std::size_t k = 0; k < blank.size(); k++) {
				if (blank[k]) {
					setup.blank.push_back(static_cast<int>(k));
				}
			}
			const auto n = setup.keys.size();
			if (faction.size() != n || open.size() != n || place.size() != n || outpost.size() != n || setup.seasons.size() != n || setup.like.size() != n
				|| (!edges.empty() && edges.size() != n) || (!peaks.empty() && peaks.size() != n)) {
				throw std::runtime_error{ "FACTION, OPEN, PLACE, OUTPOST, EDGES, SEASONS, LIKE : one value a land of KEYS (" + std::to_string(n) + ")" };
			}
			setup.valley.clear();
			for (auto k = std::size_t{ 0 }; k < n; k++) {
				const auto& key = setup.keys[k];
				if (faction[k]) {
					// (A land of a faction : closed by its tint ; its place "land" or "valley", its outpost's map its small dungeons or its ways out)
					if (open[k] || (place[k] != "land" && place[k] != "valley") || (outpost[k] != "smalls" && outpost[k] != "ways")) {
						throw std::runtime_error{ "\"" + key + "\" : a land of a faction is OPEN false (for now), PLACE \"land\" or \"valley\", OUTPOST \"smalls\" or \"ways\"" };
					}
					setup.places.push_back(place[k]);
					setup.outposts.push_back(outpost[k]);
					if (!edges.empty()) {
						setup.edges.push_back(edges[k]);
					}
					setup.peaks.push_back(peaks.empty() ? "snow" : peaks[k]);
					if (!setup.valley.empty()) {
						throw std::runtime_error{ "\"" + setup.valley + "\" : the land with no faction is the last of KEYS" };
					}
				} else {
					if (!setup.valley.empty()) {
						throw std::runtime_error{ "\"" + key + "\" : one land with no faction at most (the valley)" };
					}
					if (!open[k] || place[k] != "valley" || outpost[k] != "ways" || setup.seasons[k] != -1 || setup.like[k] != -1 || (!edges.empty() && edges[k] != "paper")) {
						throw std::runtime_error{ "\"" + key + "\" : the land with no faction is OPEN true, PLACE \"valley\", OUTPOST \"ways\", EDGE \"paper\", SEASONS -1, LIKE -1 (for now)" };
					}
					setup.valley = key;
				}
			}
			if (!setup.valley.empty()) {
				setup.keys.pop_back();
				setup.seasons.pop_back();
				setup.like.pop_back();
			}
			startKey = BareScripts::String(scripts.value(*index, "START"), "START");
		} else {
			setup.valley = "vallee";
			startKey = setup.valley;
		}
		// (A land by its key : the valley N, a land its number, -1 : none)
		const auto landOf = [&setup](const std::string& key, const char* what) {
			if (!setup.valley.empty() && key == setup.valley) {
				return borders::ValleyNumber;
			}
			const auto found = std::find(setup.keys.begin(), setup.keys.end(), key);
			if (found == setup.keys.end()) {
				throw std::runtime_error{ std::string{ what } + " : no land \"" + key + "\" in KEYS" };
			}
			return static_cast<int>(found - setup.keys.begin());
		};
		setup.start = landOf(startKey, "START");
		setup.layout.center = setup.valley.empty() ? -1 : borders::ValleyNumber;
		// Where they are (Data/World/layout.miniska : each value left out, the base's)
		if (const auto layout = ska::Assets::exists("./Data/World/layout.miniska") ? scripts.compile("./Data/World/layout.miniska") : std::nullopt) {
			auto& l = setup.layout;
			const auto ints = [&](const char* name, std::vector<int>& to) {
				if (scripts.typeOf(*layout, name)) {
					to = BareScripts::Ints(scripts.value(*layout, name), name);
				}
			};
			const auto integer = [&](const char* name, int& to) {
				if (scripts.typeOf(*layout, name)) {
					to = BareScripts::Int(scripts.value(*layout, name), name);
				}
			};
			const auto real = [&](const char* name, double& to) {
				if (scripts.typeOf(*layout, name)) {
					to = BareScripts::Float(scripts.value(*layout, name), name);
				}
			};
			if (scripts.typeOf(*layout, "CENTER")) {
				const auto center = BareScripts::String(scripts.value(*layout, "CENTER"), "CENTER");
				l.center = center.empty() ? -1 : landOf(center, "CENTER");
			}
			ints("VALLEY", l.valleys);
			real("VALLEY_WAVE", l.valleyWave);
			integer("VALLEY_LEAST", l.valleyLeast);
			ints("RING", l.outers);
			real("RING_WAVE", l.outerWave);
			real("RAY_WAVE", l.rayWave);
			integer("RING_LEAST", l.ringLeast);
			integer("ROTATIONS", l.rotations);
			integer("VALLEY_LAND", l.valleyLand);
			integer("LAND_SHARE", l.landShare);
			integer("SEA_SHARE", l.seaShare);
			integer("COAST_SHARE", l.coastShare);
			// (The islands by the keys of their lands : "<land> <coast>", the coast a land of the ring or "beyond")
			// (The layout's ; left out : those of the lands gathered, their files' ISLAND)
			const auto fromLayout = scripts.typeOf(*layout, "ISLANDS");
			if (SavedPlaced() || fromLayout || scripts.typeOf(*index, "ISLANDS")) {
				const auto keyOf = [&setup](const std::string& key) {
					if (key == "beyond") {
						return borders::BeyondNumber;
					}
					const auto found = std::find(setup.keys.begin(), setup.keys.end(), key);
					if (found == setup.keys.end()) {
						throw std::runtime_error{ "ISLANDS : no land \"" + key + "\" in KEYS" };
					}
					return static_cast<int>(found - setup.keys.begin());
				};
				l.isles.clear();
				// (A save : its own islands, as its plan placed them)
				const auto& placed = SavedPlaced();
				for (const auto& line : placed ? placed->isles : BareScripts::Strings(scripts.value(fromLayout ? *layout : *index, "ISLANDS"), "ISLANDS")) {
					auto words = std::istringstream{ line };
					auto land = std::string{}, coast = std::string{};
					if (!(words >> land >> coast)) {
						throw std::runtime_error{ "ISLANDS : \"" + line + "\" is not \"<land> <coast>\"" };
					}
					// (An island of the layout whose land or coast no pack in play brings : not placed, the land in the ring then ; a save's
					// own are all there, those gone kept blank)
					const auto here = [&setup](const std::string& key) { return key == "beyond" || std::find(setup.keys.begin(), setup.keys.end(), key) != setup.keys.end(); };
					if (!placed && (!here(land) || !here(coast))) {
						continue;
					}
					l.isles.push_back({ keyOf(land), keyOf(coast) });
				}
			}
			ints("ISLAND_RADII", l.isleRadii);
			integer("MOAT", l.moat);
			integer("FORD", l.ford);
			integer("DIP", l.dip);
			integer("DISTANCE", l.distance);
			integer("ISLAND_LAND", l.isleLand);
		}
		// (A save : the lands it placed in neither its ring nor as islands, those of its outer rings or to place there ; their edge the paper, for
		// now : no moat in the outer rings)
		if (SavedPlaced()) {
			for (auto k = 0; k < static_cast<int>(setup.keys.size()); k++) {
				const auto isle = std::any_of(setup.layout.isles.begin(), setup.layout.isles.end(), [k](const borders::LayoutSetup::Isle& i) { return i.land == k; });
				// (A land gone stays where its save placed it : in an outer ring, else nowhere)
				const auto blank = std::find(setup.blank.begin(), setup.blank.end(), k) != setup.blank.end();
				if (!isle && std::find(setup.around.begin(), setup.around.end(), k) == setup.around.end() && !blank) {
					setup.outer.push_back(k);
					if (static_cast<std::size_t>(k) < setup.edges.size()) {
						setup.edges[static_cast<std::size_t>(k)] = "paper";
					}
				}
			}
		}
		errors = borders::SetLandSetup(std::move(setup));
	} catch (const std::exception& e) {
		errors.push_back(e.what());
	}
	for (auto& error : errors) {
		error = "Data/World/lands.miniska : " + error + " (the lands before kept)";
		std::fprintf(stderr, "%s\n", error.c_str());
	}
	return errors;
}

void worldgen::UseLandOrder(const std::vector<std::string>& keys, const std::optional<Placed>& placed) {
	// (The packs laid again for a world, packs::UseWorld : its lands gathered again whatever its order)
	// (Those apart when the lands were gathered last : none at the start, UseScriptHooks)
	static auto away = std::vector<std::string>{};
	if (keys == SavedOrder() && placed == SavedPlaced() && away == packs::Away()) {
		return;
	}
	SavedOrder() = keys;
	SavedPlaced() = placed;
	away = packs::Away();
	auto errors = std::vector<std::string>{};
	packs::Serve("Data/World/lands.miniska", GatheredLands(errors));
	ReadLandSetup();
}

void worldgen::UseWorldLands(const std::vector<std::string>& keys, const std::string& worldFolder) {
	auto placed = std::optional<Placed>{};
	if (!worldFolder.empty()) {
		auto in = ska::Assets::stream(worldFolder + "/" + borders::File);
		if (const auto plan = borders::Load(in); plan && !plan->around.empty()) {
			// (Its numbers its own : by the keys it numbered its lands with ; none, a save of before them : those of now)
			const auto order = keys.empty() ? LandOrder() : keys;
			const auto keyOf = [&order](const int land) { return land >= 0 && land < static_cast<int>(order.size()) ? order[static_cast<std::size_t>(land)] : std::string{}; };
			placed = Placed{};
			for (const auto land : plan->around) {
				placed->around.push_back(keyOf(land));
			}
			for (const auto& ford : plan->fords) {
				const auto key = keyOf(static_cast<int>(ford.b));
				if (std::find(placed->moats.begin(), placed->moats.end(), key) == placed->moats.end()) {
					placed->moats.push_back(key);
				}
			}
			auto known = plan->coasts.size() == plan->isles.size();
			for (auto i = std::size_t{ 0 }; known && i < plan->isles.size(); i++) {
				const auto land = keyOf(static_cast<int>(plan->isles[i].land));
				const auto coast = plan->coasts[i] == borders::BeyondNumber ? std::string{ "beyond" } : keyOf(plan->coasts[i]);
				known = !land.empty() && !coast.empty();
				placed->isles.push_back(land + " " + coast);
			}
			known = known && std::none_of(placed->around.begin(), placed->around.end(), [](const std::string& k) { return k.empty(); });
			if (!known) {
				placed.reset();
			}
		}
	}
	UseLandOrder(keys, placed);
}

int worldgen::LandsPerWorld() {
	try {
		auto scripts = BareScripts{};
		const auto layout = ska::Assets::exists("./Data/World/layout.miniska") ? scripts.compile("./Data/World/layout.miniska") : std::nullopt;
		if (layout && scripts.typeOf(*layout, "PER_WORLD")) {
			return static_cast<int>(BareScripts::Int(scripts.value(*layout, "PER_WORLD"), "layout.miniska PER_WORLD"));
		}
	} catch (const std::exception& e) {
		std::fprintf(stderr, "Data/World/layout.miniska PER_WORLD : %s (every land in the world)\n", e.what());
	}
	return 0;
}

std::vector<std::string> worldgen::LandOrder() {
	return borders::Lands().keys;
}

void worldgen::UseScriptPlans() {
#ifndef __EMSCRIPTEN__
	// (The templates of the game's bindings, world.city : deployed in "std" next to the executables ; a lab has the skalang sources' else)
	if (!std::filesystem::exists(ska::ScriptNameStandardLibraryPath() + "/world.city.miniska")) {
		auto error = std::error_code{};
		const auto here = std::filesystem::read_symlink("/proc/self/exe", error).parent_path() / "std";
		if (!error && std::filesystem::exists(here / "world.city.miniska") && std::filesystem::exists(here / "std.math.miniska")) {
			ska::ScriptNameStandardLibraryPath() = here.generic_string();
		}
	}
#endif
	// The plans of the cities : their scripts, plan(x, y, seed, land) drawing with the verbs of world.city (a VM of their own, asked under
	// the lock of PlanCity)
	worldgen::SetCityPlanner([scripts = std::shared_ptr<BareScripts>{}](const worldgen::CitySite& site, std::string& error) mutable -> std::shared_ptr<const worldgen::CityPlan> {
		try {
			if (scripts == nullptr) {
				scripts = std::make_shared<BareScripts>();
			}
			const auto index = scripts->compile("./" + worldgen::CityScript(site.city));
			if (!index) {
				error = "its script does not compile (said before)";
				return nullptr;
			}
			scripts->city().begin(site.seed);
			scripts->call(*index, "plan", { ska::NodeValue{ static_cast<ska::Integer>(site.x) }, ska::NodeValue{ static_cast<ska::Integer>(site.y) },
				ska::NodeValue{ static_cast<ska::Integer>(site.seed) }, ska::NodeValue{ std::make_shared<std::string>(site.land) } });
			auto plan = scripts->city().take();
			if (plan == nullptr) {
				error = "plan drew nothing (City.start first)";
				return nullptr;
			}
			plan->style = site.city;
			return plan;
		} catch (const std::exception& e) {
			error = e.what();
			return nullptr;
		}
	});
	// The plans of the villages : their scripts, plan(x, y, seed, first, land) growing with the verbs of world.village (as the cities)
	// (A VM a thread : the threads that build the worlds plan their villages at once)
	static const auto threadScripts = []() -> BareScripts& {
		thread_local auto scripts = std::unique_ptr<BareScripts>{};
		if (scripts == nullptr) {
			scripts = std::make_unique<BareScripts>();
		}
		return *scripts;
	};
	worldgen::SetVillageSiter([](const worldgen::VillageSite& site, std::string& error) -> std::optional<int> {
		try {
			auto& scripts = threadScripts();
			const auto index = scripts.compile("./" + worldgen::VillageScript(site.script));
			if (!index || !scripts.typeOf(*index, "site")) {
				return std::nullopt;
			}
			scripts.village().beginSite(site);
			const auto score = scripts.call(*index, "site", { ska::NodeValue{ static_cast<ska::Integer>(site.x) }, ska::NodeValue{ static_cast<ska::Integer>(site.y) },
				ska::NodeValue{ std::make_shared<std::string>(site.land) } });
			scripts.village().take();
			return static_cast<int>(score.nodeval<ska::Integer>());
		} catch (const std::exception& e) {
			error = e.what();
			return std::nullopt;
		}
	});
	worldgen::SetVillagePlanner([](const worldgen::VillageSite& site, std::string& error) -> std::optional<worldgen::Village> {
		try {
			auto* scripts = &threadScripts();
			const auto index = scripts->compile("./" + worldgen::VillageScript(site.script));
			if (!index) {
				error = "its script does not compile (said before)";
				return std::nullopt;
			}
			scripts->village().begin(site);
			scripts->call(*index, "plan", { ska::NodeValue{ static_cast<ska::Integer>(site.x) }, ska::NodeValue{ static_cast<ska::Integer>(site.y) },
				ska::NodeValue{ static_cast<ska::Integer>(site.seed) }, ska::NodeValue{ site.first }, ska::NodeValue{ std::make_shared<std::string>(site.land) } });
			auto village = scripts->village().take();
			if (!village) {
				error = "plan drew nothing (Village.start first)";
			}
			return village;
		} catch (const std::exception& e) {
			error = e.what();
			return std::nullopt;
		}
	});
}

void worldgen::UseScriptHooks() {
	UseScriptPlans();
	// (The lands gathered from their files, read in place of Data/World/lands.miniska by all : the generator, the scripts)
	auto errors = std::vector<std::string>{};
	packs::Serve("Data/World/lands.miniska", GatheredLands(errors));
	ReadLandSetup();
	SetRegionHooks([] { return std::make_unique<ScriptHooks>(); });
	borders::SetEtudeRules([] { return std::make_unique<ScriptEtudes>(); });
	// (A world kept only when each land has room for what stands there : the lands are the packs' now)
	dungeon::UsePlacesCheck();
}

std::string chunks::WorkerStandardLibrary() {
	return ska::ScriptNameStandardLibraryPath();
}
