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

namespace {
	int Number(const ska::NodeValue& value) {
		return static_cast<int>(value.nodeval<ska::Integer>());
	}
	ska::NodeValue Value(ska::Integer value) {
		return ska::NodeValue{ value };
	}
	ska::NodeValue Value(const std::string& value) {
		return ska::NodeValue{ std::make_shared<std::string>(value) };
	}
	template <class T, class F>
	ska::NodeValue List(const std::vector<T>& list, F&& value) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& item : list) {
			values->push_back(value(item));
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	}
}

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
		const auto entity = Number(side) == 0 ? current->player : current->opponent;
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

	m_builder.bindField("active", [turn](std::vector<ska::NodeValue>) { return ska::NodeValue{ turn() != nullptr }; });
	m_builder.bindField("pace", [turn](std::vector<ska::NodeValue> params) {
		if (turn() != nullptr) {
			turn()->speed = static_cast<float>(std::clamp(Number(params[0]), 10, 500)) / 100.F;
		}
		return ska::NodeValue{};
	});
	m_builder.bindField("autoplay", [fighter, &entityManager](std::vector<ska::NodeValue>) {
		const auto player = fighter(Value(ska::Integer{ 0 }));
		return ska::NodeValue{ player && entityManager.getComponent<FighterComponent>(*player).controlledByAI };
	});
	m_builder.bindField("name", [turn](std::vector<ska::NodeValue> params) {
		return Value(turn() == nullptr ? std::string{} : (Number(params[0]) == 0 ? turn()->pokemon : turn()->opponentName));
	});
	m_builder.bindField("escaped", [turn](std::vector<ska::NodeValue>) {
		const auto* current = turn();
		return ska::NodeValue{ current != nullptr && current->escaped };
	});
	m_builder.bindField("standing", [fighter, &entityManager](std::vector<ska::NodeValue> params) {
		const auto entity = fighter(params[0]);
		if (!entity) {
			return ska::NodeValue{ false };
		}
		const auto& state = entityManager.getComponent<FighterComponent>(*entity);
		return ska::NodeValue{ !state.knockedOut && !state.inBall && entityManager.getComponent<BattleComponent>(*entity).hp > 0 };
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
	m_builder.bindField("status", [fighter, &entityManager](std::vector<ska::NodeValue> params) {
		const auto entity = fighter(params[0]);
		return Value(std::string{ entity ? StatusKey(entityManager.getComponent<FighterComponent>(*entity).status) : "none" });
	});
	m_builder.bindField("stage", [fighter, &entityManager](std::vector<ska::NodeValue> params) {
		const auto entity = fighter(params[0]);
		const auto stat = Number(params[1]);
		return Value(entity && stat >= 0 && stat < 3 ? static_cast<ska::Integer>(entityManager.getComponent<FighterComponent>(*entity).stages[static_cast<std::size_t>(stat)]) : ska::Integer{ 0 });
	});
	m_builder.bindField("protected", [fighter, &entityManager](std::vector<ska::NodeValue> params) {
		const auto entity = fighter(params[0]);
		return ska::NodeValue{ entity && entityManager.getComponent<FighterComponent>(*entity).guard > 0 };
	});
	m_builder.bindField("hurts", [fighter, &entityManager](std::vector<ska::NodeValue> params) {
		const auto entity = fighter(params[0]);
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
	m_builder.bindField("skills", [skills](std::vector<ska::NodeValue> params) {
		return List(skills(params[0]), [](const SkillDescriptor& s) { return Value(s.name); });
	});
	m_builder.bindField("types", [skills](std::vector<ska::NodeValue> params) {
		return List(skills(params[0]), [](const SkillDescriptor& s) { return Value(s.type); });
	});
	// What a skill hits with, 0 : none, or one that does not hit
	m_builder.bindField("powers", [skills](std::vector<ska::NodeValue> params) {
		return List(skills(params[0]), [](const SkillDescriptor& s) {
			return Value(static_cast<ska::Integer>(!s.name.empty() && s.particleNumber > 0 ? std::max({ s.power, s.fixedDamage, 1 }) : 0));
		});
	});
	m_builder.bindField("hits", [skills](std::vector<ska::NodeValue> params) {
		const auto list = skills(params[0]);
		const auto index = Number(params[1]);
		return ska::NodeValue{ index >= 0 && index < static_cast<int>(list.size()) && list[static_cast<std::size_t>(index)].kind != SkillKind::Self
			&& (list[static_cast<std::size_t>(index)].power > 0 || list[static_cast<std::size_t>(index)].fixedDamage > 0) };
	});
	m_builder.bindField("guards", [skills](std::vector<ska::NodeValue> params) {
		return List(skills(params[0]), [](const SkillDescriptor& s) { return ska::NodeValue{ s.status == "guard" }; });
	});
	m_builder.bindField("carry", [fighter, &entityManager, &worldState](std::vector<ska::NodeValue> params) {
		const auto side = Number(params[0]);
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
	m_builder.bindField("bench", [turn, &worldState](std::vector<ska::NodeValue>) {
		const auto others = turn() != nullptr && worldState.battleStage()->bench ? worldState.battleStage()->bench() : std::vector<BenchMember>{};
		return List(others, [](const BenchMember& m) { return Value(static_cast<ska::Integer>(m.index)); });
	});
	m_builder.bindField("benchName", [turn, &worldState](std::vector<ska::NodeValue> params) {
		const auto others = turn() != nullptr && worldState.battleStage()->bench ? worldState.battleStage()->bench() : std::vector<BenchMember>{};
		for (const auto& member : others) {
			if (member.index == Number(params[0])) {
				return Value(member.name);
			}
		}
		return Value(std::string{});
	});
	m_builder.bindField("benchSkills", [turn, &worldState](std::vector<ska::NodeValue> params) {
		auto names = std::vector<std::string>{};
		const auto place = Number(params[0]);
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
	m_builder.bindField("relay", [turn, &worldState](std::vector<ska::NodeValue> params) {
		auto* current = turn();
		auto* stage = worldState.battleStage();
		if (current == nullptr || !stage->switchTo) {
			return ska::NodeValue{ false };
		}
		const auto others = stage->bench();
		const auto place = Number(params[0]);
		for (const auto& member : others) {
			if (member.index == place && stage->switchTo(place)) {
				current->pokemon = member.name;
				return ska::NodeValue{ true };
			}
		}
		return ska::NodeValue{ false };
	});
	m_builder.bindField("bondFull", [turn, &worldState](std::vector<ska::NodeValue>) { return ska::NodeValue{ turn() != nullptr && worldState.battleStage()->bond >= BattleStage::BondFull }; });
	m_builder.bindField("spendBond", [turn, &worldState](std::vector<ska::NodeValue>) {
		if (turn() != nullptr) {
			worldState.battleStage()->bond = 0;
		}
		return ska::NodeValue{};
	});
	// (The dice of the battle : the replays of a battle stay the same)
	m_builder.bindField("roll", [](std::vector<ska::NodeValue> params) {
		const auto most = std::max(1, Number(params[0]));
		return Value(static_cast<ska::Integer>(ska::NumberUtils::random(0, most - 1)));
	});
	m_builder.bindField("room", [&worldState](std::vector<ska::NodeValue>) { return ska::NodeValue{ RoomForAnother(worldState) }; });
	m_builder.bindField("stumble", [fighter, &entityManager, &worldState](std::vector<ska::NodeValue> params) {
		if (const auto entity = fighter(params[0])) {
			entityManager.getComponent<FighterComponent>(*entity).statusBurst = FighterComponent::StatusBurstDuration;
			worldState.battleStage()->sound(BattleSound::Status);
		}
		return ska::NodeValue{};
	});
	m_builder.bindField("sound", [turn, &worldState](std::vector<ska::NodeValue> params) {
		const auto& name = *params[0].nodeval<ska::StringShared>();
		if (name != "cursor" && name != "select") {
			throw std::runtime_error("unknown sound of a turn \"" + name + "\" (cursor, select)");
		}
		if (turn() != nullptr) {
			worldState.battleStage()->sound(name == "cursor" ? BattleSound::ClashCursor : BattleSound::ClashSelect);
		}
		return ska::NodeValue{};
	});

	// Where the turn is, what is behind its battleground
	m_builder.bindField("biome", [&worldState](std::vector<ska::NodeValue>) { return Value(static_cast<ska::Integer>(worldState.biome())); });
	m_builder.bindField("season", [&worldState](std::vector<ska::NodeValue>) { return Value(static_cast<ska::Integer>(worldState.season())); });
	m_builder.bindField("place", [&worldState](std::vector<ska::NodeValue>) {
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
	backdrop("sky", [colour](TurnBackdrop& b, const std::vector<ska::NodeValue>& p) {
		b.skyTop = colour(p[0]);
		b.skyHorizon = colour(p[1]);
	});
	backdrop("sun", [colour](TurnBackdrop& b, const std::vector<ska::NodeValue>& p) {
		b.sun = colour(p[0]);
		b.sunSize = static_cast<float>(std::clamp(Number(p[1]), 0, 40)) / 100.F;
		b.sunHeight = static_cast<float>(std::clamp(Number(p[2]), -10, 60)) / 100.F;
	});
	backdrop("land", [colour](TurnBackdrop& b, const std::vector<ska::NodeValue>& p) {
		const auto& kind = *p[0].nodeval<ska::StringShared>();
		if (kind != "" && kind != "hills" && kind != "forest" && kind != "peaks" && kind != "dunes" && kind != "sea" && kind != "cave" && kind != "room" && kind != "hollow" &&
			kind != "forge" && kind != "workshop") {
			throw std::runtime_error("unknown land \"" + kind + "\" (hills, forest, peaks, dunes, sea, cave, room, hollow, forge, workshop)");
		}
		b.land = kind;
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

	m_builder.bindField("intro", [order, command](std::vector<ska::NodeValue>) { return order(command(BattleTurn::Order::Intro)); });
	m_builder.bindField("round", [order, command](std::vector<ska::NodeValue> params) {
		return order(command(BattleTurn::Order::Round, 0, Number(params[0]), Number(params[1])));
	});
	m_builder.bindField("menu", [order, command](std::vector<ska::NodeValue>) { return order(command(BattleTurn::Order::Menu)); });
	m_builder.bindField("act", [order, command](std::vector<ska::NodeValue> params) {
		return order(command(BattleTurn::Order::Act, Number(params[0]), Number(params[1]), std::clamp(Number(params[2]), 10, 400)));
	});
	m_builder.bindField("settle", [order, command](std::vector<ska::NodeValue>) { return order(command(BattleTurn::Order::Settle)); });
	m_builder.bindField("hurt", [order, command](std::vector<ska::NodeValue> params) {
		return order(command(BattleTurn::Order::Hurt, Number(params[0])), [](const BattleTurn* now) { return Value(static_cast<ska::Integer>(now != nullptr ? now->damage : 0)); });
	});
	m_builder.bindField("useItem", [order, command](std::vector<ska::NodeValue> params) {
		return order(command(BattleTurn::Order::Item, 0, Number(params[0])), [](const BattleTurn* now) { return Value(now != nullptr ? now->result : std::string{ "none" }); });
	});
	m_builder.bindField("wear", [order, command](std::vector<ska::NodeValue> params) {
		return order(command(BattleTurn::Order::Wear, 0, Number(params[0])));
	});
	m_builder.bindField("knockOut", [order, command](std::vector<ska::NodeValue> params) {
		return order(command(BattleTurn::Order::KnockOut, Number(params[0]), 0, 0, *params[1].nodeval<ska::StringShared>()));
	});
	m_builder.bindField("leave", [order, command](std::vector<ska::NodeValue>) { return order(command(BattleTurn::Order::Leave)); });

	m_builder.bindField("worn", [turn](std::vector<ska::NodeValue> params) {
		const auto list = turn() == nullptr ? std::vector<std::string>{} : turn()->worn[Number(params[0]) == 0 ? 0 : 1];
		return List(list, [](const std::string& s) { return Value(s); });
	});
	m_builder.bindField("effectiveness", [turn](std::vector<ska::NodeValue>) { return Value(static_cast<ska::Integer>(turn() != nullptr ? turn()->effectiveness : 100)); });
	m_builder.bindField("blocked", [turn](std::vector<ska::NodeValue>) { return ska::NodeValue{ turn() != nullptr && turn()->guarded }; });
	m_builder.bindField("damaging", [turn](std::vector<ska::NodeValue>) { return ska::NodeValue{ turn() != nullptr && turn()->damaging }; });
	m_builder.bindField("effects", [turn](std::vector<ska::NodeValue>) { return Value(static_cast<ska::Integer>(turn() != nullptr ? turn()->effects.size() : 0)); });
	const auto effect = [this, turn](const std::string& field, std::function<ska::NodeValue(const TurnEffect&)> read) {
		m_builder.bindField(field, [turn, read, field](std::vector<ska::NodeValue> params) {
			const auto index = Number(params[0]);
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
