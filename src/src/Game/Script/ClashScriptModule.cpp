#include "Scripting/Values.h"
#include "Game/__internalConfig/LoggerConfig.h"
#include "GameScriptModule.h"
#include <algorithm>
#include <cstdlib>
#include "Base/Values/Numbers/NumberUtils.h"
#include "Scripting/ScriptVM.h"
#include "../Gameplay/CustomEntityManager.h"
#include "../Gameplay/Fight/BattleComponent.h"
#include "../Gameplay/Fight/BattleEffects.h"
#include "../Gameplay/Fight/BattleItems.h"
#include "../Gameplay/Fight/BattleStage.h"
#include "../Gameplay/Data/ScreenModel.h"
#include "../Gameplay/Fight/FighterComponent.h"
#include "../Gameplay/Fight/SkillsHolderComponent.h"
#include "../Gameplay/World/WorldState.h"
#include "Base/IO/Readers/IniReader.h"
#include "../Gameplay/Data/Team.h"
#include "../Gameplay/Fight/Moveset.h"
#include "../Gameplay/World/Borders/Lands.h"

using ska::scripting::Bind;
using ska::scripting::List;
using ska::scripting::ToInt;
using ska::scripting::ToString;
using ska::scripting::Value;

ClashScriptModule::ClashScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, WorldState& worldState) :
	GameScriptModule(vm, "clash") {
	// The turn going on, nullptr : none (the script is told nothing more)
	const auto turn = [&worldState]() -> BattleTurn* {
		auto* stage = worldState.battleStage();
		return stage != nullptr && stage->turn.active() ? &stage->turn : nullptr;
	};
	// A fighter of a side of the turn (0 the player, 1 the opponent)
	const auto fighter = [turn, &entityManager](const ska::NodeValue& side) -> std::optional<ska::EntityId> {
		const auto* current = turn();
		if (current == nullptr) {
			return {};
		}
		const auto entity = ToInt(side) == 0 ? current->player : current->opponent;
		return entityManager.hasComponent<BattleComponent>(entity) && entityManager.hasComponent<FighterComponent>(entity) ? std::optional<ska::EntityId>{ entity } : std::nullopt;
	};
	// An order : the script waits until the part of it that it needs is played (or the turn is over), then has its value
	const auto order = [&vm, turn](BattleTurn::Command command, std::function<ska::NodeValue(const BattleTurn*)> value = {}) {
		auto* current = turn();
		if (current == nullptr) {
			return value ? value(nullptr) : ska::NodeValue{};
		}
		current->command = std::move(command);
		current->busy = true;
		const auto serial = ++current->serial;
		const auto id = current->id;
		const auto ready = [turn, serial, id]() {
			const auto* now = turn();
			return now == nullptr || now->id != id || now->serial != serial || (now->taken == serial && !now->busy);
		};
		if (value) {
			vm.suspendUntil(ready, [turn, value]() { return value(turn()); });
		} else {
			vm.suspendUntil(ready);
		}
		return ska::NodeValue{};
	};
	const auto command = [](BattleTurn::Order what, int side = 0, int value = 0, int other = 0, std::string text = {}) {
		return BattleTurn::Command{ what, side, value, other, std::move(text) };
	};

	Bind(m_builder, "active", [turn]() { return ska::NodeValue{ turn() != nullptr }; });
	Bind(m_builder, "pace", [turn](int percent) {
		if (turn() != nullptr) {
			turn()->speed = static_cast<float>(std::clamp(percent, 10, 500)) / 100.F;
		}
		return ska::NodeValue{};
	});
	Bind(m_builder, "autoplay", [fighter, &entityManager]() {
		const auto player = fighter(Value(ska::Integer{ 0 }));
		return ska::NodeValue{ player && entityManager.getComponent<FighterComponent>(*player).controlledByAI };
	});
	Bind(m_builder, "name", [turn](int side) {
		return Value(turn() == nullptr ? std::string{} : (side == 0 ? turn()->creature : turn()->opponentName));
	});
	// Who teleported out of the clash (Téléport : its side, -1 : none)
	Bind(m_builder, "teleported", [turn, &worldState]() {
		const auto* stage = worldState.battleStage();
		const auto* current = turn();
		if (stage == nullptr || current == nullptr || stage->teleported == 0) {
			return Value(static_cast<ska::Integer>(-1));
		}
		return Value(static_cast<ska::Integer>(stage->teleported == current->player ? 0 : 1));
	});
	Bind(m_builder, "escaped", [turn]() {
		const auto* current = turn();
		return ska::NodeValue{ current != nullptr && current->escaped };
	});
	Bind(m_builder, "standing", [fighter, &entityManager](const ska::NodeValue& side) {
		const auto entity = fighter(side);
		if (!entity) {
			return ska::NodeValue{ false };
		}
		const auto& state = entityManager.getComponent<FighterComponent>(*entity);
		return ska::NodeValue{ !state.knockedOut && !state.inVessel && entityManager.getComponent<BattleComponent>(*entity).hp > 0 };
	});
	const auto battle = [this, fighter, &entityManager](const std::string& field, std::function<ska::Integer(const BattleComponent&)> read) {
		m_builder.bindField(field, [fighter, &entityManager, read](std::vector<ska::NodeValue> params) {
			const auto entity = fighter(params[0]);
			return Value(entity ? read(entityManager.getComponent<BattleComponent>(*entity)) : ska::Integer{ 0 });
		});
	};
	battle("monster", [](const BattleComponent& b) { return static_cast<ska::Integer>(b.monster); });
	battle("level", [](const BattleComponent& b) { return static_cast<ska::Integer>(b.level); });
	battle("hp", [](const BattleComponent& b) { return static_cast<ska::Integer>(std::max(0, b.hp)); });
	battle("maxHp", [](const BattleComponent& b) { return static_cast<ska::Integer>(b.maxHp); });
	battle("attack", [](const BattleComponent& b) { return static_cast<ska::Integer>(b.attack); });
	battle("defense", [](const BattleComponent& b) { return static_cast<ska::Integer>(b.defense); });
	battle("speed", [](const BattleComponent& b) { return static_cast<ska::Integer>(b.speed); });
	Bind(m_builder, "status", [fighter, &entityManager](const ska::NodeValue& side) {
		const auto entity = fighter(side);
		return Value(std::string{ entity ? StatusKey(entityManager.getComponent<FighterComponent>(*entity).status) : "none" });
	});
	Bind(m_builder, "stage", [fighter, &entityManager](const ska::NodeValue& side, int stat) {
		const auto entity = fighter(side);
		return Value(entity && stat >= 0 && stat < StatCount ? static_cast<ska::Integer>(entityManager.getComponent<FighterComponent>(*entity).stages[static_cast<std::size_t>(stat)]) : ska::Integer{ 0 });
	});
	Bind(m_builder, "protected", [fighter, &entityManager](const ska::NodeValue& side) {
		const auto entity = fighter(side);
		return ska::NodeValue{ entity && entityManager.getComponent<FighterComponent>(*entity).guard > 0 };
	});
	Bind(m_builder, "hurts", [fighter, &entityManager](const ska::NodeValue& side) {
		const auto entity = fighter(side);
		if (!entity) {
			return ska::NodeValue{ false };
		}
		const auto& state = entityManager.getComponent<FighterComponent>(*entity);
		return ska::NodeValue{ state.status != FighterStatus::None && state.statusDamage > 0 };
	});
	const auto skills = [fighter, &entityManager](const ska::NodeValue& side) {
		const auto entity = fighter(side);
		auto list = std::vector<SkillDescriptor>{};
		if (entity && entityManager.hasComponent<SkillsHolderComponent>(*entity)) {
			// (The ones it knows : the others of its places have no name)
			for (const auto& skill : entityManager.getComponent<SkillsHolderComponent>(*entity).skills) {
				if (skill.name.empty()) {
					break;
				}
				list.push_back(skill);
			}
		}
		return list;
	};
	Bind(m_builder, "skills", [skills](const ska::NodeValue& side) {
		return List(skills(side), [](const SkillDescriptor& s) { return Value(s.name); });
	});
	Bind(m_builder, "types", [skills](const ska::NodeValue& side) {
		return List(skills(side), [](const SkillDescriptor& s) { return Value(s.type); });
	});
	// What a skill hits with, 0 : none, or one that does not hit
	Bind(m_builder, "powers", [skills](const ska::NodeValue& side) {
		return List(skills(side), [](const SkillDescriptor& s) {
			return Value(static_cast<ska::Integer>(!s.name.empty() && s.particleNumber > 0 ? std::max({ s.power, s.fixedDamage, s.damageBy.empty() ? 1 : 50 }) : 0));
		});
	});
	Bind(m_builder, "hits", [skills](const ska::NodeValue& side, int index) {
		const auto list = skills(side);
		return ska::NodeValue{ index >= 0 && index < static_cast<int>(list.size()) && list[static_cast<std::size_t>(index)].kind != SkillKind::Self
			&& list[static_cast<std::size_t>(index)].hurts() };
	});
	Bind(m_builder, "guards", [skills](const ska::NodeValue& side) {
		return List(skills(side), [](const SkillDescriptor& s) { return ska::NodeValue{ s.status == "guard" }; });
	});
	Bind(m_builder, "carry", [fighter, &entityManager, &worldState](int side) {
		for (auto k = 0; k < 2 && (side == 0 || side == 1); k++) {
			if (const auto entity = fighter(Value(static_cast<ska::Integer>(k)))) {
				auto& state = entityManager.getComponent<FighterComponent>(*entity);
				const auto& dodge = worldState.battleStage()->dodge;
				state.spentPips = k == side ? 0 : std::max(0, dodge.pips - dodge.beaten);
				state.pipRefill = 0;
			}
		}
		return ska::NodeValue{};
	});
	Bind(m_builder, "bench", [turn, &worldState]() {
		const auto others = turn() != nullptr && worldState.battleStage()->bench ? worldState.battleStage()->bench() : std::vector<BenchMember>{};
		return List(others, [](const BenchMember& m) { return Value(static_cast<ska::Integer>(m.index)); });
	});
	Bind(m_builder, "benchName", [turn, &worldState](int place) {
		const auto others = turn() != nullptr && worldState.battleStage()->bench ? worldState.battleStage()->bench() : std::vector<BenchMember>{};
		for (const auto& member : others) {
			if (member.index == place) {
				return Value(member.name);
			}
		}
		return Value(std::string{});
	});
	Bind(m_builder, "benchSkills", [turn, &worldState](int place) {
		auto names = std::vector<std::string>{};
		if (turn() != nullptr) {
			const auto member = Team{ worldState.getSaveGame().getPathName() }.member(place);
			if (member) {
				const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(member->id) + ".ini" };
				const auto learnable = LearnableSkills(data);
				for (const auto index : TeamMoveset(worldState, place)) {
					for (const auto& skill : learnable) {
						if (skill.index == index) {
							names.push_back(skill.name);
						}
					}
				}
			}
		}
		return List(names, [](const std::string& s) { return Value(s); });
	});
	Bind(m_builder, "relay", [turn, &worldState](int place) {
		auto* current = turn();
		auto* stage = worldState.battleStage();
		if (current == nullptr || !stage->switchTo) {
			return ska::NodeValue{ false };
		}
		const auto others = stage->bench();
		for (const auto& member : others) {
			if (member.index == place && stage->switchTo(place)) {
				current->creature = member.name;
				return ska::NodeValue{ true };
			}
		}
		return ska::NodeValue{ false };
	});
	Bind(m_builder, "bondFull", [turn, &worldState]() { return ska::NodeValue{ turn() != nullptr && worldState.battleStage()->bond >= BattleStage::BondFull }; });
	Bind(m_builder, "spendBond", [turn, &worldState]() {
		if (turn() != nullptr) {
			worldState.battleStage()->bond = 0;
		}
		return ska::NodeValue{};
	});
	// (The dice of the battle : the replays of a battle stay the same)
	Bind(m_builder, "roll", [](int max) {
		const auto most = std::max(1, max);
		return Value(static_cast<ska::Integer>(ska::NumberUtils::random(0, most - 1)));
	});
	Bind(m_builder, "room", [&worldState]() { return ska::NodeValue{ RoomForAnother(worldState) }; });
	Bind(m_builder, "stumble", [fighter, &entityManager, &worldState](const ska::NodeValue& side) {
		if (const auto entity = fighter(side)) {
			entityManager.getComponent<FighterComponent>(*entity).statusBurst = FighterComponent::StatusBurstDuration;
			worldState.battleStage()->sound(BattleSound::Status);
		}
		return ska::NodeValue{};
	});
	Bind(m_builder, "sound", [turn, &worldState](const ska::NodeValue& nameValue) {
		const auto& name = *nameValue.nodeval<ska::StringShared>();
		if (name != "cursor" && name != "select") {
			throw std::runtime_error("unknown sound of a turn \"" + name + "\" (cursor, select)");
		}
		if (turn() != nullptr) {
			worldState.battleStage()->sound(name == "cursor" ? BattleSound::ClashCursor : BattleSound::ClashSelect);
		}
		return ska::NodeValue{};
	});

	// Where the turn is, what is behind its battleground
	Bind(m_builder, "biome", [&worldState]() { return Value(static_cast<ska::Integer>(worldState.biome())); });
	Bind(m_builder, "season", [&worldState]() { return Value(static_cast<ska::Integer>(worldState.season())); });
	Bind(m_builder, "place", [&worldState]() {
		const auto dungeon = worldState.dungeonKind();
		return Value(!dungeon.empty() ? dungeon : std::string{ worldState.outdoors() ? "outdoors" : "indoors" });
	});
	const auto colour = [](const ska::NodeValue& value) {
		const auto c = Ui::ParseColor(*value.nodeval<ska::StringShared>());
		return std::array<std::uint8_t, 4>{ c.r, c.g, c.b, c.a };
	};
	const auto backdrop = [this, turn](const std::string& field, std::function<void(TurnBackdrop&, const std::vector<ska::NodeValue>&)> set) {
		m_builder.bindField(field, [turn, set](std::vector<ska::NodeValue> params) {
			if (auto* current = turn()) {
				set(current->backdrop, params);
			}
			return ska::NodeValue{};
		});
	};
	// The backdrop of a kind of dungeon, as its faction says it (Data/World/factions backdrop_<part>=)
	Bind(m_builder, "look", [](const std::string& place, const std::string& part) {
		auto out = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* faction = borders::FactionOfKind(place)) {
			for (const auto& [name, values] : faction->backdrop) {
				for (const auto& value : values) {
					if (name == part) {
						out->push_back(ska::NodeValue{ std::make_shared<std::string>(value) });
					}
				}
			}
		}
		return ska::NodeValue{ std::move(out) };
	});
	backdrop("sky", [colour](TurnBackdrop& b, const std::vector<ska::NodeValue>& p) {
		b.skyTop = colour(p[0]);
		b.skyHorizon = colour(p[1]);
	});
	backdrop("sun", [colour](TurnBackdrop& b, const std::vector<ska::NodeValue>& p) {
		b.sun = colour(p[0]);
		b.sunSize = static_cast<float>(std::clamp(ToInt(p[1]), 0, 40)) / 100.F;
		b.sunHeight = static_cast<float>(std::clamp(ToInt(p[2]), -10, 60)) / 100.F;
	});
	backdrop("land", [colour](TurnBackdrop& b, const std::vector<ska::NodeValue>& p) {
		const auto& kind = *p[0].nodeval<ska::StringShared>();
		const auto found = std::find(FarLandNames.begin(), FarLandNames.end(), kind);
		if (found == FarLandNames.end()) {
			auto known = std::string{};
			for (const auto* name : FarLandNames) {
				known += *name == '\0' ? "" : (known.empty() ? "" : ", ") + std::string{ name };
			}
			throw std::runtime_error("unknown land \"" + kind + "\" (" + known + ")");
		}
		b.land = static_cast<FarLand>(found - FarLandNames.begin());
		b.far = colour(p[1]);
		b.near = colour(p[2]);
		b.crest = colour(p[3]);
	});
	backdrop("air", [colour](TurnBackdrop& b, const std::vector<ska::NodeValue>& p) {
		const auto& kind = *p[0].nodeval<ska::StringShared>();
		if (kind != "" && kind != "petals" && kind != "leaves" && kind != "snow" && kind != "motes" && kind != "clouds" && kind != "embers" && kind != "drops") {
			throw std::runtime_error("unknown air \"" + kind + "\" (petals, leaves, snow, motes, clouds, embers, drops)");
		}
		b.air = kind;
		b.airColor = colour(p[1]);
	});

	Bind(m_builder, "intro", [order, command]() { return order(command(BattleTurn::Order::Intro)); });
	Bind(m_builder, "round", [order, command](int number, int total) {
		return order(command(BattleTurn::Order::Round, 0, number, total));
	});
	Bind(m_builder, "menu", [order, command]() { return order(command(BattleTurn::Order::Menu)); });
	Bind(m_builder, "act", [order, command](int side, int skill, int percent) {
		return order(command(BattleTurn::Order::Act, side, skill, std::clamp(percent, 10, 400)));
	});
	Bind(m_builder, "settle", [order, command]() { return order(command(BattleTurn::Order::Settle)); });
	Bind(m_builder, "hurt", [order, command](int side) {
		return order(command(BattleTurn::Order::Hurt, side), [](const BattleTurn* now) { return Value(static_cast<ska::Integer>(now != nullptr ? now->damage : 0)); });
	});
	Bind(m_builder, "useItem", [order, command](int item) {
		return order(command(BattleTurn::Order::Item, 0, item), [](const BattleTurn* now) { return Value(now != nullptr ? now->result : std::string{ "none" }); });
	});
	Bind(m_builder, "wear", [order, command](int time) {
		return order(command(BattleTurn::Order::Wear, 0, time));
	});
	Bind(m_builder, "knockOut", [order, command](int side, const ska::NodeValue& line) {
		return order(command(BattleTurn::Order::KnockOut, side, 0, 0, *line.nodeval<ska::StringShared>()));
	});
	Bind(m_builder, "leave", [order, command]() { return order(command(BattleTurn::Order::Leave)); });

	Bind(m_builder, "worn", [turn](int side) {
		const auto list = turn() == nullptr ? std::vector<std::string>{} : turn()->worn[side == 0 ? 0 : 1];
		return List(list, [](const std::string& s) { return Value(s); });
	});
	Bind(m_builder, "effectiveness", [turn]() { return Value(static_cast<ska::Integer>(turn() != nullptr ? turn()->effectiveness : 100)); });
	Bind(m_builder, "blocked", [turn]() { return ska::NodeValue{ turn() != nullptr && turn()->guarded }; });
	Bind(m_builder, "damaging", [turn]() { return ska::NodeValue{ turn() != nullptr && turn()->damaging }; });
	Bind(m_builder, "effects", [turn]() { return Value(static_cast<ska::Integer>(turn() != nullptr ? turn()->effects.size() : 0)); });
	const auto effect = [this, turn](const std::string& field, std::function<ska::NodeValue(const TurnEffect&)> read) {
		m_builder.bindField(field, [turn, read, field](std::vector<ska::NodeValue> params) {
			const auto index = ToInt(params[0]);
			const auto* current = turn();
			if (current == nullptr || index < 0 || index >= static_cast<int>(current->effects.size())) {
				return read(TurnEffect{});
			}
			return read(current->effects[static_cast<std::size_t>(index)]);
		});
	};
	effect("effectKind", [](const TurnEffect& e) { return Value(e.kind); });
	effect("effectSide", [](const TurnEffect& e) { return Value(static_cast<ska::Integer>(e.side)); });
	effect("effectStat", [](const TurnEffect& e) { return Value(static_cast<ska::Integer>(e.stat)); });
	effect("effectChange", [](const TurnEffect& e) { return Value(static_cast<ska::Integer>(e.change)); });
	effect("effectChanged", [](const TurnEffect& e) { return ska::NodeValue{ e.changed }; });
	effect("effectStatus", [](const TurnEffect& e) { return Value(e.status); });
	m_builder.generate();
}
