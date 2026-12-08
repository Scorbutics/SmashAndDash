#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleItems.h"
#include <algorithm>
#include "Base/IO/Readers/IniReader.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "Core/ECS/EntityManager.h"
#include "BattleComponent.h"
#include "BattleEffects.h"
#include "BattleRules.h"
#include "BattleStage.h"
#include "FighterComponent.h"
#include "../Data/Bag.h"
#include "../Data/Team.h"
#include "../World/WorldState.h"

namespace {
	class BattleItemsLog {};
}

std::vector<int> BattleItems(const Bag& bag, BattleRules& rules) {
	auto usable = std::vector<int>{};
	for (const auto item : bag.items()) {
		if (bag.count(item) > 0 && !rules.itemKind(item).empty()) {
			usable.push_back(item);
		}
	}
	return usable;
}

int HealFighter(ska::EntityManager& entities, BattleStage& stage, BattleRules& rules, Bag& bag, int item, ska::EntityId fighter) {
	if (!entities.hasComponent<BattleComponent>(fighter)) {
		return 0;
	}
	auto& bc = entities.getComponent<BattleComponent>(fighter);
	const auto healed = std::min(rules.itemHeal(item, bc.hp, bc.maxHp), bc.maxHp - bc.hp);
	if (healed <= 0 || bc.hp <= 0) {
		MarkText(entities, stage, fighter, rules.mark("noEffect"), 0);
		return 0;
	}
	bc.hp += healed;
	bag.remove(item, 1);
	MarkText(entities, stage, fighter, rules.mark("heal", healed), 1);
	stage.sound(BattleSound::Heal);
	return healed;
}

CaptureRoll RollCapture(ska::EntityManager& entities, WorldState& worldState, ska::EntityId target, const int item) {
	const auto& bc = entities.getComponent<BattleComponent>(target);
	const auto& fighter = entities.getComponent<FighterComponent>(target);
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(bc.monster) + ".ini" };
	const auto rate = data.exists("Description capture_rate") ? data.get<int>("Description capture_rate") : 45;
	auto result = CaptureRoll{};
	result.chance = worldState.getBattleRules().captureChance(rate, bc.hp, bc.maxHp, StatusKey(fighter.status));
	// (A better vessel)
	const auto type = [&data](const std::string& key) { return data.exists(key) ? data.get<std::string>(key) : std::string{}; };
	result.chance = std::min(100, result.chance * worldState.getBattleRules().itemCapture(item, type("Description type1"), type("Description type2")) / 100 * worldState.getBattleRules().itemMaster(item, bc.monster) / 100);
	result.roll = ska::NumberUtils::random(0, 99);
	result.caught = result.roll < result.chance;
	result.shakes = result.caught ? 3 : (result.roll - result.chance < 15 ? 2 : (result.roll - result.chance < 40 ? 1 : 0));
	SLOG_STATIC(ska::LogLevel::Info, BattleItemsLog) << "Battle : a capture item at the wild chromis " << bc.monster << " (chance " << result.chance << "%, roll " << result.roll << ")";
	return result;
}

bool RoomForAnother(WorldState& worldState) {
	const auto save = worldState.getSaveGame().getPathName();
	return Team{ save }.size() < Team::MaxSize || Team::Box(save).size() < Team::BoxSize;
}

void CaptureFighter(ska::EntityManager& entities, CreatureGameEventDispatcher& ged, WorldState& worldState, BattleStage& stage, ska::EntityId target) {
	auto& fighter = entities.getComponent<FighterComponent>(target);
	const auto& bc = entities.getComponent<BattleComponent>(target);
	fighter.captured = true;
	fighter.knockedOut = true;
	fighter.knockedOutTime = 0;
	stage.knockedOut(target, false);

	// It joins the team : its level (its experience at the start of the level) and its hit points left
	auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(bc.monster) + ".ini" };
	const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
	auto member = TeamMember{};
	member.id = bc.monster;
	member.experience = worldState.getBattleRules().levelExperience(bc.level, needed);
	member.hp = std::max(1, bc.hp);
	auto team = Team{ worldState.getSaveGame().getPathName() };
	worldState.setBoxed(false);
	if (!team.add(member).has_value() && Team::Box(worldState.getSaveGame().getPathName()).add(member).has_value()) {
		worldState.setBoxed(true);
	}
	stage.captured = true;
	stage.capturedName = data.exists("Description name") ? data.get<std::string>("Description name") : std::string{ "?" };
	stage.sound(BattleSound::Status);
	SLOG_STATIC(ska::LogLevel::Info, BattleItemsLog) << "Battle : the wild chromis " << bc.monster << " is captured, level " << bc.level << ", " << member.hp << " hit points";
}
