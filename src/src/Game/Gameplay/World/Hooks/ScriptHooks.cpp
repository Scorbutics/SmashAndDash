// The hooks of the regions (Generation/Hooks.h) and the rules of the Etudes (Borders/Etudes.h) run by skalang : a VM of their own, with no
// engine and no native module but the mathematics (std.native.math : a hook, a rule is a pure function ; it imports at most other scripts,
// "wd:"), made for each writer, each thread (a thread natively, the world worker on the web). Used by the game (Packs), the web worker
// (WorldWorkerMain), the labs : UseScriptHooks.
#include <algorithm>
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
#include "std/module/math.h"
#include "../Borders/Etudes.h"
#include "../Borders/Lands.h"
#include "../Dungeon/Places.h"
#include "../Chunks/ChunkGenerator.h"
#include "Service/ScriptNameBuilder.h"
#include "../Generation/Infinite.h"

namespace {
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
			m_math(m_modules) {
		}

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

	// The rules of the Etudes (Borders/Etudes.h) : Data/World/etudes/<name>.miniska, their pairs Data/World/etudes.miniska ETUDES
	class ScriptEtudes : public borders::EtudeRules {
	public:
		std::string cell(const std::string& etude, const int land, const double u, const double t, const borders::EtudeState& state) override {
			// (Asked again and again for the same blocks : the labs walk each state, the chunks are staged again ; a pure function)
			const auto key = std::make_tuple(etude, land, u, t, state.season, state.lever, state.done);
			if (const auto found = m_cells.find(key); found != m_cells.end()) {
				return found->second;
			}
			auto answer = std::string{};
			try {
				if (const auto index = load(etude)) {
					const auto result = m_scripts.call(*index, "cell", { ska::NodeValue{ static_cast<ska::Integer>(land) }, ska::NodeValue{ u }, ska::NodeValue{ t },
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

		std::vector<std::string> pairs() override {
			try {
				if (const auto index = m_scripts.compile("./Data/World/etudes.miniska"); index && m_scripts.typeOf(*index, "ETUDES")) {
					return BareScripts::Strings(m_scripts.value(*index, "ETUDES"), "Data/World/etudes.miniska ETUDES");
				}
			} catch (const std::exception& e) {
				m_errors.push_back(std::string{ "Data/World/etudes.miniska : " } + e.what());
			}
			return {};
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

std::vector<std::string> worldgen::ReadLandSetup() {
	// (Data/World/lands.miniska without KEYS : the base's four)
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
			const auto n = setup.keys.size();
			if (faction.size() != n || open.size() != n || place.size() != n || outpost.size() != n || setup.seasons.size() != n || setup.like.size() != n) {
				throw std::runtime_error{ "FACTION, OPEN, PLACE, OUTPOST, SEASONS, LIKE : one value a land of KEYS (" + std::to_string(n) + ")" };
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
					if (!setup.valley.empty()) {
						throw std::runtime_error{ "\"" + setup.valley + "\" : the land with no faction is the last of KEYS" };
					}
				} else {
					if (!setup.valley.empty()) {
						throw std::runtime_error{ "\"" + key + "\" : one land with no faction at most (the valley)" };
					}
					if (!open[k] || place[k] != "valley" || outpost[k] != "ways" || setup.seasons[k] != -1 || setup.like[k] != -1) {
						throw std::runtime_error{ "\"" + key + "\" : the land with no faction is OPEN true, PLACE \"valley\", OUTPOST \"ways\", SEASONS -1, LIKE -1 (for now)" };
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
				return static_cast<int>(setup.keys.size());
			}
			const auto found = std::find(setup.keys.begin(), setup.keys.end(), key);
			if (found == setup.keys.end()) {
				throw std::runtime_error{ std::string{ what } + " : no land \"" + key + "\" in KEYS" };
			}
			return static_cast<int>(found - setup.keys.begin());
		};
		setup.start = landOf(startKey, "START");
		setup.layout.center = setup.valley.empty() ? -1 : static_cast<int>(setup.keys.size());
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
			if (scripts.typeOf(*layout, "ISLANDS")) {
				const auto keyOf = [&setup](const std::string& key) {
					if (key == "beyond") {
						return static_cast<int>(setup.keys.size()) + 1;
					}
					const auto found = std::find(setup.keys.begin(), setup.keys.end(), key);
					if (found == setup.keys.end()) {
						throw std::runtime_error{ "ISLANDS : no land \"" + key + "\" in KEYS" };
					}
					return static_cast<int>(found - setup.keys.begin());
				};
				l.isles.clear();
				for (const auto& line : BareScripts::Strings(scripts.value(*layout, "ISLANDS"), "ISLANDS")) {
					auto words = std::istringstream{ line };
					auto land = std::string{}, coast = std::string{};
					if (!(words >> land >> coast)) {
						throw std::runtime_error{ "ISLANDS : \"" + line + "\" is not \"<land> <coast>\"" };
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
		errors = borders::SetLandSetup(std::move(setup));
	} catch (const std::exception& e) {
		errors.push_back(e.what());
	}
	for (auto& error : errors) {
		error = "Data/World/lands.miniska : " + error + " (the base's four lands kept)";
		std::fprintf(stderr, "%s\n", error.c_str());
	}
	return errors;
}

void worldgen::UseScriptHooks() {
	ReadLandSetup();
	SetRegionHooks([] { return std::make_unique<ScriptHooks>(); });
	borders::SetEtudeRules([] { return std::make_unique<ScriptEtudes>(); });
	// (A world kept only when each land has room for what stands there : the lands are the packs' now)
	dungeon::UsePlacesCheck();
}

std::string chunks::WorkerStandardLibrary() {
	return ska::ScriptNameStandardLibraryPath();
}
