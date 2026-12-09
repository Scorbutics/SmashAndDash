// The hooks of the regions run by skalang (Generation/Hooks.h) : a VM of their own, with no engine and no native module (a hook is a pure
// function of its region : it imports at most other scripts, "wd:"), made for each writer (a thread natively, the world worker on the web).
// Used by the game (Packs), the web worker (WorldWorkerMain), tools/biome-lab : UseScriptHooks.
#include <algorithm>
#include <memory>
#include <optional>
#include <map>
#include <set>
#include <sstream>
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
#include "../Generation/Infinite.h"

namespace {
	// The function a hook exports : place(rx, ry, seed, land, kinds) : string[]
	constexpr const char* Function = "place";

	class ScriptHooks : public worldgen::RegionHooks {
	public:
		ScriptHooks() :
			m_parser(m_reservedKeywords),
			m_typeBuilder(m_parser, m_typeCrosser),
			m_typeChecker(m_parser, m_typeCrosser),
			m_generator(m_reservedKeywords),
			m_interpreter(m_parser, m_generator, m_reservedKeywords) {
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
					auto function = m_interpreter.exported(m_executor, *index, m_scriptCache, Function);
					auto coroutine = m_interpreter.start(m_executor, m_scriptCache, function, std::move(arguments));
					if (coroutine.suspended()) {
						throw std::runtime_error{ "it cannot wait" };
					}
					const auto& result = coroutine.result();
					if (!result.is<ska::NodeValueArray>()) {
						throw std::runtime_error{ "place returned no list" };
					}
					auto places = std::vector<worldgen::HookPlace>{};
					for (const auto& item : *result.nodeval<ska::NodeValueArray>()) {
						if (!item.is<ska::StringShared>()) {
							throw std::runtime_error{ "place returns a string[]" };
						}
						places.push_back(worldgen::ParseHookPlace(name, *item.nodeval<ska::StringShared>(), worldgen::Region));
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
		std::optional<std::size_t> compile(const std::string& name) {
			if (const auto found = m_compiled.find(name); found != m_compiled.end()) {
				return found->second;
			}
			if (m_failed.count(name) > 0) {
				return std::nullopt;
			}
			const auto path = m_folder + "/" + name + ".miniska";
			try {
				if (!ska::Assets::exists(path)) {
					throw std::runtime_error{ "no file " + path };
				}
				auto file = ska::Assets::stream(path);
				auto ast = m_parser.subParse(m_scriptCache.astCache, ska::FileUtils::getCanonicalPath(path), file);
				const auto& generated = m_generator.generate(m_scriptCache, ska::bytecode::ScriptGenerationHelper{ m_scriptCache, *ast });
				const auto index = generated.id();
				check(index);
				m_compiled.emplace(name, index);
				return index;
			} catch (const std::exception& e) {
				m_failed.insert(name);
				m_errors.push_back("hook " + name + " : " + e.what());
				return std::nullopt;
			}
		}

		// place(rx : int, ry : int, seed : int, land : string, kinds : string[]) : string[]
		void check(const std::size_t index) {
			for (const auto& exported : m_scriptCache.getExportedSymbols(index)) {
				if (!exported.has_value() || exported->symbol == nullptr || exported->symbol->name() != Function) {
					continue;
				}
				const auto& type = exported->symbol->type();
				const auto wanted = std::vector<ska::ExpressionType>{ ska::ExpressionType::INT, ska::ExpressionType::INT, ska::ExpressionType::INT, ska::ExpressionType::STRING,
					ska::ExpressionType::ARRAY, ska::ExpressionType::ARRAY };
				auto fits = type == ska::ExpressionType::FUNCTION && type.size() == wanted.size();
				for (auto i = std::size_t{ 0 }; fits && i < wanted.size(); i++) {
					fits = type[i].type() == wanted[i];
				}
				if (!fits) {
					auto signature = std::stringstream{};
					signature << type;
					throw std::runtime_error{ "place is " + signature.str() + ", not function(rx: int, ry: int, seed: int, land: string, kinds: string[]): string[]" };
				}
				return;
			}
			throw std::runtime_error{ "no function place(rx: int, ry: int, seed: int, land: string, kinds: string[]): string[]" };
		}

		ska::ReservedKeywordsPool m_reservedKeywords;
		ska::TypeCrosser m_typeCrosser;
		ska::StatementParser m_parser;
		ska::TypeBuilder m_typeBuilder;
		ska::SemanticTypeChecker m_typeChecker;
		ska::bytecode::ScriptCache m_scriptCache;
		ska::bytecode::Generator m_generator;
		ska::bytecode::Interpreter m_interpreter;
		ska::bytecode::Executor m_executor;
		std::string m_folder;
		std::vector<std::string> m_names;
		std::map<std::string, std::size_t> m_compiled;
		std::set<std::string> m_failed;
		std::vector<std::string> m_errors;
	};

}

void worldgen::UseScriptHooks() {
	SetRegionHooks([] { return std::make_unique<ScriptHooks>(); });
}
