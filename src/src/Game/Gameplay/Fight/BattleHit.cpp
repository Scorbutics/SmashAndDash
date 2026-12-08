#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleHit.h"
#include <algorithm>
#include "Core/ECS/EntityManager.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "BattleComponent.h"
#include "BattleRules.h"
#include "BattleStage.h"
#include "FighterComponent.h"
#include "BattleEffects.h"
#include "SkillDescriptor.h"
#include "StatisticsChangeEvent.h"
#include "System/FighterSystem.h"
#include "../Mobs/Grade.h"
#include "Base/Values/Numbers/NumberUtils.h"

bool EscapingDodge(const FighterComponent& fighter) {
	return !fighter.slipped && fighter.dashAge <= EscapeTime;
}

void Escaped(ska::EntityManager& entities, BattleRules& rules, BattleStage& stage, ska::EntityId attacker, ska::EntityId target) {
	auto& fighter = entities.getComponent<FighterComponent>(target);
	fighter.slipped = true;
	fighter.slips++;
	stage.passed.push_back({ attacker, target, fighter.dashAge });
	MarkText(entities, stage, target, rules.mark("dodge"), 1);
	stage.sound(BattleSound::Dodge);
	SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " gets out of an attack, " << fighter.dashAge << " ms after its dodge";
}

void HurtItself(ska::EntityManager& entities, BattleStage& stage, ska::EntityId fighter, int hp) {
	if (hp <= 0 || !entities.hasComponent<BattleComponent>(fighter) || !entities.hasComponent<FighterComponent>(fighter)) {
		return;
	}
	auto& bc = entities.getComponent<BattleComponent>(fighter);
	auto& state = entities.getComponent<FighterComponent>(fighter);
	if (state.knockedOut || bc.hp <= 0) {
		return;
	}
	bc.hp -= hp;
	state.hpDelay = 400;
	state.barShake = 240;
	state.flash = FighterSystem::FlashDuration;
	const auto& hitbox = entities.getComponent<ska::HitboxComponent>(fighter);
	const auto center = ska::PositionComponent::getCenterPosition(entities.getComponent<ska::PositionComponent>(fighter), hitbox);
	auto mark = BattleMark{};
	mark.kind = BattleMark::Kind::Damage;
	mark.position = ska::Point<float>{ center.x, center.y - static_cast<float>(hitbox.height) };
	mark.value = hp;
	mark.onPlayer = state.player;
	stage.mark(mark);
	SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << (state.player ? "the chromis of the player" : "a wild chromis") << " hurts itself, " << hp << " damage, " << bc.hp << " / " << bc.maxHp << " hit points left";
}

int ShareOfMaxHp(ska::EntityManager& entities, ska::EntityId fighter, int percent) {
	if (percent <= 0 || !entities.hasComponent<BattleComponent>(fighter)) {
		return 0;
	}
	return std::max(1, entities.getComponent<BattleComponent>(fighter).maxHp * percent / 100);
}

int ApplyBattleHit(ska::EntityManager& entities, CreatureGameEventDispatcher& ged, BattleRules& rules, BattleStage& stage, const BattleHit& hit) {
	if (hit.skill == nullptr || !entities.hasComponent<BattleComponent>(hit.target) || !entities.hasComponent<FighterComponent>(hit.target)) {
		return 0;
	}
	const auto& skill = *hit.skill;
	auto& fighter = entities.getComponent<FighterComponent>(hit.target);
	// Dodging (the start of its dash) : nothing touches it
	if (fighter.invulnerable > 0) {
		// (A dodge : the attack went through it, ClashSystem tells an opening)
		if (fighter.dash > 0) {
			stage.passed.push_back({ hit.attacker, hit.target, stage.dodge.duration > fighter.dash ? stage.dodge.duration - fighter.dash : 0U });
		}
		MarkText(entities, stage, hit.target, rules.mark("dodge"), 1);
		stage.sound(BattleSound::Dodge);
		return -1;
	}
	// Its evasion raised (Lilliput) : a chance that the hit misses it (Data/Battle/stages.miniska evades)
	if (fighter.stages[StatEvasion] > 0 && rules.evades(fighter.stages[StatEvasion], ska::NumberUtils::random(0, 99))) {
		SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << skill.name << " misses, the evasion of its target raised (" << fighter.stages[StatEvasion] << ")";
		MarkText(entities, stage, hit.target, rules.mark("evaded"), 1);
		return -1;
	}
	// Protected : the hit does nothing (but a feint : [Effects] pierce_guard)
	if (fighter.guard > 0 && !skill.pierceGuard) {
		MarkText(entities, stage, hit.target, rules.mark("blocked"), 1);
		stage.hitStop(40);
		stage.sound(BattleSound::Guard);
		return 0;
	}

	auto& defender = entities.getComponent<BattleComponent>(hit.target);
	const auto* attacker = entities.hasComponent<BattleComponent>(hit.attacker) ? &entities.getComponent<BattleComponent>(hit.attacker) : nullptr;
	const auto* attackerFighter = entities.hasComponent<FighterComponent>(hit.attacker) ? &entities.getComponent<FighterComponent>(hit.attacker) : nullptr;
	// The statistics with their changes in the battle ; a burn halves the physical attack
	auto attack = attacker == nullptr ? 1.F : static_cast<float>(skill.special ? attacker->speAttack : attacker->attack);
	if (attackerFighter != nullptr) {
		attack *= attackerFighter->stageMultipliers[skill.special ? StatSpeAttack : StatAttack];
		// Its status changes its attack (a burn : the physical attacks, Data/Battle/status.miniska)
		if (attackerFighter->status != FighterStatus::None) {
			const auto percent = rules.statusAttackPercent(StatusKey(attackerFighter->status), skill.special);
			if (percent != 100) {
				attack *= static_cast<float>(percent) / 100.F;
			}
		}
	}
	const auto defense = static_cast<float>(skill.special ? defender.speDefense : defender.defense) * fighter.stageMultipliers[skill.special ? StatSpeDefense : StatDefense];
	const auto effectiveness = rules.effectiveness(skill.type, defender.type1, defender.type2);
	if (hit.effectiveness != nullptr) {
		*hit.effectiveness = effectiveness;
	}
	const auto stab = attacker != nullptr && (skill.type == attacker->type1 || skill.type == attacker->type2);
	// The power of a skill is shared by its particles (Bulles d'O : 3 bubbles, each a third of it)
	const auto particles = std::max(std::max(1, skill.particleNumber), skill.hits);
	const auto power = skill.power > 0 ? std::max(1, (skill.power + particles - 1) / particles) : skill.power;
	auto damage = skill.fixedDamage > 0 ? (effectiveness > 0 ? skill.fixedDamage : 0) :
		rules.damage(power, std::max(1, static_cast<int>(attack)), std::max(1, static_cast<int>(defense)), attacker == nullptr ? 1 : attacker->level, effectiveness, stab);
	// A damage by a quantity ([Effects] damage_by : the level of its user, its target brought down to its hit points ; a K.O. at once by a
	// chance, never on a higher level nor a champion, a boss : rules.miniska damageBy, knocksOut) ; its type only says whether it touches
	if (!skill.damageBy.empty()) {
		damage = 0;
		if (effectiveness > 0 && attacker != nullptr) {
			if (skill.damageBy == "ohko") {
				if (rules.knocksOut(attacker->level, defender.level, GradeName(static_cast<Grade>(defender.grade)), ska::NumberUtils::random(0, 99))) {
					damage = std::max(1, defender.hp);
					MarkText(entities, stage, hit.target, rules.mark("ohko"), 2);
				} else {
					MarkText(entities, stage, hit.target, rules.mark("ohkoFails"), 1);
				}
				SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << skill.name << " level " << attacker->level << " on level " << defender.level << " : " << (damage > 0 ? "a K.O." : "it fails");
			} else {
				damage = rules.damageBy(skill.damageBy, attacker->level, attacker->hp, defender.hp);
			}
		}
	}
	// The moment makes it stronger ([Effects] boost, chain : rules.miniska powerPercent ; the damage follows the power)
	auto* user = entities.hasComponent<FighterComponent>(hit.attacker) ? &entities.getComponent<FighterComponent>(hit.attacker) : nullptr;
	if (damage > 0 && skill.fixedDamage <= 0 && skill.damageBy.empty() && user != nullptr) {
		auto percent = 100;
		if (!skill.boost.empty()) {
			auto a = 0;
			auto b = 0;
			if (skill.boost == "hurt") {
				a = static_cast<int>(user->sinceHurt);
			} else if (skill.boost == "target_hurt") {
				a = static_cast<int>(fighter.sinceHurt);
			} else if (skill.boost == "fleeing") {
				a = user->chasing ? 1 : 0;
			} else if (skill.boost == "holding") {
				a = defender.grade != 0 && !fighter.snatched ? 1 : 0;
			} else if (skill.boost == "low_hp" && attacker != nullptr) {
				// (Gigotage, Contre : its hit points left, in 48ths)
				a = attacker->hp * 48 / std::max(1, attacker->maxHp);
			} else if (skill.boost == "magnitude") {
				// (Ampleur : a die)
				a = ska::NumberUtils::random(0, 99);
			} else if (skill.boost == "weight") {
				// (Balayage : the weight of its target, tenths of kilograms)
				a = defender.weight;
			} else if (skill.boost == "stockpile") {
				// (Relâche : the force stocked, spent)
				a = user->stockpile;
				user->stockpile = 0;
			} else if (skill.boost == "speed" && attacker != nullptr) {
				const auto speedOf = [](const BattleComponent& stats, const FighterComponent& state) {
					return static_cast<int>(static_cast<float>(stats.speed) * state.stageMultipliers[StatSpeed] * static_cast<float>(state.statusSpeed) / 100.F);
				};
				a = speedOf(*attacker, *user);
				b = speedOf(defender, fighter);
			}
			percent = rules.powerPercent(skill.boost, a, b);
			SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << skill.name << " " << skill.boost << " " << a << " " << b << " : " << percent << "%";
			if (percent > 100) {
				MarkText(entities, stage, hit.attacker, rules.mark("boosted", percent), 1);
			}
		}
		if (skill.chain > 0) {
			const auto chained = rules.powerPercent("chain", user->chain, skill.chain);
			SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << skill.name << " in a row " << user->chain << " : " << chained << "%";
			user->chainLanded = true;
			if (chained > 100) {
				MarkText(entities, stage, hit.attacker, rules.mark("chain", chained / 100), 1);
			}
			percent = percent * chained / 100;
		}
		if (percent != 100) {
			// (0 : it fails, Relâche with nothing stocked)
			damage = percent <= 0 ? 0 : std::max(1, damage * percent / 100);
		}
	}
	// A wild chromis hits softer (the rules)
	if (attackerFighter != nullptr && attackerFighter->team != 0 && damage > 0 && skill.damageBy != "ohko") {
		damage = rules.wildDamage(damage);
	}
	// It touched : no miss
	if (auto* shooter = entities.hasComponent<FighterComponent>(hit.attacker) ? &entities.getComponent<FighterComponent>(hit.attacker) : nullptr) {
		shooter->landed = true;
	}
	// A counter : on a chromis that prepares an attack or recovers (not in a turn : its own rules)
	const auto counter = damage > 0 && !stage.turn.active() && (fighter.windUp > 0 || fighter.lunge > 0 || fighter.recovery > 0 || fighter.dashRecovery > 0 || fighter.dashAttack.active());
	if (counter) {
		damage = std::max(damage + 1, damage * stage.reading.counterDamage / 100);
		MarkText(entities, stage, hit.target, rules.mark("counter"), 2);
		SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : a counter on " << (fighter.player ? "the chromis of the player" : "the wild chromis");
	}
	// A skill unleashed by the bond with its trainer (BondSystem)
	const auto bonded = attackerFighter != nullptr && attackerFighter->bondTime > 0 && damage > 0;
	if (bonded) {
		damage = std::max(1, damage * attackerFighter->bondPower / 100);
	}
	// It spares its target ([Effects] spare : Faux-Chage) : one hit point left at least
	if (skill.spare && damage > 0 && defender.hp - damage < 1) {
		damage = std::max(0, defender.hp - 1);
	}
	// It endures (Ténacité) : one hit point left at least
	if (fighter.endure > 0 && damage > 0 && defender.hp > 1 && defender.hp - damage < 1) {
		damage = defender.hp - 1;
		MarkText(entities, stage, hit.target, rules.mark("endured"), 2);
		SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << (fighter.player ? "the chromis of the player" : "the wild chromis") << " endures the hit";
	}
	defender.hp -= damage;
	SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << (fighter.player ? "the chromis of the player" : "the wild chromis") << " is hit, "
		<< damage << " damage, " << defender.hp << " / " << defender.maxHp << " hit points left (effectiveness " << effectiveness << "%)";
	if (skill.hurts()) {
		if (effectiveness == 0) {
			MarkText(entities, stage, hit.target, rules.mark("noEffect"), 0);
		} else if (!skill.damageBy.empty()) {
			// (A damage by a quantity : its type says only whether it touches)
		} else if (effectiveness > 100) {
			MarkText(entities, stage, hit.target, rules.mark("super"), 2);
		} else if (effectiveness < 100) {
			MarkText(entities, stage, hit.target, rules.mark("weak"), 1);
		}
	}
	// The trainer of the player comments it
	if (damage > 0 && fighter.team == 0) {
		stage.cue(BattleCue{ "hurt", "" });
	} else if (damage > 0 && attackerFighter != nullptr && attackerFighter->team == 0) {
		stage.cue(BattleCue{ effectiveness > 100 ? "super" : (effectiveness < 100 ? "weak" : "hit"), "" });
	}
	if (damage > 0) {
		fighter.sinceHurt = 0;
		// Frénésie : each hit taken raises its attack
		if (fighter.rage > 0 && fighter.rageRises > 0 && defender.hp > 0) {
			fighter.rageRises--;
			RageRises(entities, stage, rules, hit.target);
		}
	}
	// The chromis of the player scatters coins (Jackpot), takes an item, once (Implore) : picked up after the battle (the outro)
	if (damage > 0 && user != nullptr && user->team == 0 && fighter.team != 0) {
		if (skill.coins && attacker != nullptr) {
			const auto coins = rules.scatteredCoins(attacker->level);
			stage.coins += coins;
			SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : the chromis of the player scatters " << coins << " coins";
			if (coins > 0) {
				MarkText(entities, stage, hit.target, rules.mark("coins", coins), 1);
			}
		}
		if (skill.steal && !fighter.snatched && stage.stolen < 0) {
			fighter.snatched = true;
			stage.stolen = rules.snatch(GradeName(static_cast<Grade>(defender.grade)), ska::NumberUtils::random(0, 99));
			SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : the chromis of the player takes the item " << stage.stolen;
			if (stage.stolen >= 0) {
				MarkText(entities, stage, hit.target, rules.mark("snatched"), 1);
			}
		}
	}
	// A hit wakes it up (Data/Battle/status.miniska)
	if (fighter.status != FighterStatus::None && rules.statusWakes(StatusKey(fighter.status), damage)) {
		fighter.clearStatus();
	}

	// The bond grows from reading : a hit while the other prepares, or while it recovers
	if (damage > 0 && attackerFighter != nullptr && attackerFighter->team == 0) {
		if (fighter.windUp > 0 || fighter.dashAttack.active()) {
			stage.cue(BattleCue{ "interrupt", "" });
		} else if (fighter.recovery > 0 || fighter.dashRecovery > 0 || fighter.lunge > 0) {
			stage.cue(BattleCue{ "punish", "" });
		}
	}
	// An unleashed hit being prepared cannot be interrupted : the damage only
	const auto armored = fighter.armored && fighter.bondTime > 0 && (fighter.windUp > 0 || fighter.lunge > 0);
	// A hit during the startup of an attack cancels it (its cooldown is lost)
	// (The skill unleashed by the bond : the strongest feedback)
	const auto strong = bonded ? 12 : std::min(damage, 12);
	fighter.flash = FighterSystem::FlashDuration;
	fighter.hpDelay = 500;
	if (!armored) {
		fighter.windUp = 0;
		fighter.pendingSkill = -1;
		fighter.dashAttack = {};
	}
	if (armored) {
		stage.sound(BattleSound::Guard);
		stage.hitStop(40);
	} else if (damage > 0) {
		stage.sound(strong >= 6 || effectiveness > 100 ? BattleSound::StrongHit : BattleSound::Hit);
		if (effectiveness > 100) {
			stage.sound(BattleSound::Super);
		} else if (effectiveness > 0 && effectiveness < 100) {
			stage.sound(BattleSound::Weak);
		}
		fighter.stun = rules.hitStun(strong) + (counter ? stage.reading.counterStun : 0);
		fighter.barShake = 320;
		// (Several hits : each pushes less, the next ones still reach)
		const auto push = static_cast<float>(rules.knockback(skill.knockback, strong)) / static_cast<float>(std::max(1, skill.hits));
		fighter.knockback = ska::Point<float>{ hit.direction.x * push, hit.direction.y * push };
		stage.hitStop(static_cast<unsigned int>(60 + strong * 6));
		stage.shake(180 + static_cast<unsigned int>(strong) * 10, std::max(2, std::min(9, 2 + strong / 2)));
	} else {
		// A skill without damage only touches
		fighter.stun = rules.touchStun();
		const auto push = static_cast<float>(rules.touchPush());
		fighter.knockback = ska::Point<float>{ hit.direction.x * push, hit.direction.y * push };
		stage.hitStop(25);
	}

	auto impactMark = BattleMark{};
	impactMark.kind = BattleMark::Kind::Impact;
	impactMark.position = hit.impact;
	impactMark.value = strong;
	stage.mark(impactMark);

	const auto& targetPosition = entities.getComponent<ska::PositionComponent>(hit.target);
	const auto& targetHitbox = entities.getComponent<ska::HitboxComponent>(hit.target);
	const auto targetCenter = ska::PositionComponent::getCenterPosition(targetPosition, targetHitbox);
	auto damageMark = BattleMark{};
	damageMark.kind = BattleMark::Kind::Damage;
	damageMark.position = ska::Point<float>{ targetCenter.x, targetCenter.y - static_cast<float>(targetHitbox.height) };
	damageMark.value = damage;
	damageMark.onPlayer = fighter.player;
	stage.mark(damageMark);

	// The effects of the skill (statistics, status) when it touched
	if (effectiveness > 0) {
		ApplySkillEffects(entities, stage, rules, skill, hit.attacker, hit.target, hit.effects);
	}
	// Its stance (Riposte, Voile Miroir) : a hit of its class sends it back, more (rules.miniska riposte), once
	if (damage > 0 && fighter.riposte > 0 && fighter.riposteSpecial == skill.special && defender.hp > 0 && attackerFighter != nullptr && !attackerFighter->knockedOut) {
		fighter.riposte = 0;
		const auto back = rules.riposte(damage);
		SLOG_STATIC(ska::LogLevel::Debug, BattleHit) << "Battle : " << (fighter.player ? "the chromis of the player" : "the wild chromis") << " sends the hit back, " << back << " damage";
		MarkText(entities, stage, hit.attacker, rules.mark("riposte"), 2);
		HurtItself(entities, stage, hit.attacker, back);
	}
	// It drains : a share of the damage heals its attacker ([Effects] drain, percents) ; its recoil : a share hurts it ([Effects] recoil)
	if (damage > 0 && attacker != nullptr && attackerFighter != nullptr && !attackerFighter->knockedOut && attacker->hp > 0) {
		if (skill.drain > 0) {
			auto& healed = entities.getComponent<BattleComponent>(hit.attacker);
			const auto gain = std::max(1, damage * skill.drain / 100);
			healed.hp = std::min(healed.maxHp, healed.hp + gain);
			MarkText(entities, stage, hit.attacker, rules.mark("heal", gain), 1);
		}
		if (skill.recoil > 0) {
			MarkText(entities, stage, hit.attacker, rules.mark("recoil"), 2);
			HurtItself(entities, stage, hit.attacker, std::max(1, damage * skill.recoil / 100));
		}
	}

	StatisticsChangeEvent event(hit.target, defender, hit.attacker);
	ged.ska::Observable<StatisticsChangeEvent>::notifyObservers(event);
	return damage;
}
