#pragma once
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include <vector>
#include "../CreatureGameEventDispatcher.h"
#include "BattleEffects.h"

namespace ska {
	class EntityManager;
}
class BattleRules;
class BattleStage;
class SkillDescriptor;
class FighterComponent;

// A skill touching a fighter (a projectile, or a contact skill as Charge)
struct BattleHit {
	ska::EntityId attacker = 0;
	ska::EntityId target = 0;
	// The skill (its power, type, effects)
	const SkillDescriptor* skill = nullptr;
	// Normalized direction of the hit (it pushes the target that way), where it touched (world pixels)
	ska::Point<float> direction;
	ska::Point<float> impact;
	// Filled when given : what the effects of the skill did, its effectiveness (percents) (the messages of a clash)
	std::vector<SkillEffect>* effects = nullptr;
	int* effectiveness = nullptr;
};

// A dodge counts as an escape this long after it started (milliseconds)
constexpr unsigned int EscapeTime = 400;
// An attack that would have touched a fighter where its last dodge started, and does not : it got out of it (once a dodge)
bool EscapingDodge(const FighterComponent& fighter);
void Escaped(ska::EntityManager& entities, BattleRules& rules, BattleStage& stage, ska::EntityId attacker, ska::EntityId target);

// Applies a hit : damage (battle rules : statistics and their changes, types), the effects of the skill, and its feel
// (BattleStage) : everything stops a moment (hit stop), the target flashes, is stunned (it blinks), pushed back, the
// camera shakes, the damage appears. Returns the damage, -1 when the target dodged (a projectile goes on).
int ApplyBattleHit(ska::EntityManager& entities, CreatureGameEventDispatcher& ged, BattleRules& rules, BattleStage& stage, const BattleHit& hit);

// A fighter loses hit points by itself (the recoil of its skill, its cost, a fall after a missed jump, its confusion) : shown as a
// damage, its bar ; 0 or less : nothing. Its K.O. is seen as any other (BattleDirectorSystem)
void HurtItself(ska::EntityManager& entities, BattleStage& stage, ska::EntityId fighter, int hp);
// The hit points of a percentage of its maximum (1 at least)
int ShareOfMaxHp(ska::EntityManager& entities, ska::EntityId fighter, int percent);
