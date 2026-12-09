#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleEffects.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "Core/ECS/EntityManager.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "BattleStage.h"
#include "SkillDescriptor.h"
#include "BattleRules.h"
#include "BattleComponent.h"

namespace {
	FighterStatus StatusFromName(const std::string& name) {
		if (name == "poison") return FighterStatus::Poison;
		if (name == "burn") return FighterStatus::Burn;
		if (name == "paralysis") return FighterStatus::Paralysis;
		if (name == "sleep") return FighterStatus::Sleep;
		if (name == "leech") return FighterStatus::Leech;
		if (name == "freeze") return FighterStatus::Freeze;
		if (name == "confusion") return FighterStatus::Confusion;
		if (name == "bind") return FighterStatus::Bind;
		return FighterStatus::None;
	}

	void ChangeStages(ska::EntityManager& entities, BattleStage& stage, BattleRules& rules, ska::EntityId entity, const Stages& changes, unsigned int duration,
		std::vector<SkillEffect>* report) {
		auto& fighter = entities.getComponent<FighterComponent>(entity);
		auto rose = false;
		auto fell = false;
		for (auto stat = 0; stat < StatCount; stat++) {
			const auto change = changes[static_cast<std::size_t>(stat)];
			if (change == 0) {
				continue;
			}
			auto& value = fighter.stages[static_cast<std::size_t>(stat)];
			const auto before = value;
			value = rules.stage(value, change);
			fighter.stageMultipliers[static_cast<std::size_t>(stat)] = rules.stageMultiplier(value);
			fighter.stageTime[static_cast<std::size_t>(stat)] = rules.stageDuration(duration);
			const auto up = change > 0;
			MarkText(entities, stage, entity, rules.statMark(stat, up), up ? 1 : 2);
			if (value != before) {
				rose = rose || up;
				fell = fell || !up;
			}
			if (report != nullptr) {
				auto effect = SkillEffect{};
				effect.kind = SkillEffect::Kind::Stat;
				effect.fighter = entity;
				effect.stat = stat;
				effect.change = change;
				effect.changed = value != before;
				report->push_back(effect);
			}
		}
		// The arrows over it, its tint, the sound of the first games (a fall shown over a rise : it is the news)
		if (rose || fell) {
			fighter.statChange = FighterComponent::StatChangeDuration;
			fighter.statChangeUp = !fell;
			stage.sound(fell ? BattleSound::StatDown : BattleSound::StatUp);
		}
	}

}

std::string SkillEffectMessage(BattleRules& rules, const SkillEffect& effect, const std::string& name) {
	switch (effect.kind) {
	case SkillEffect::Kind::Stat:
		return rules.statChangeMessage(name, effect.stat, effect.change, effect.changed);
	case SkillEffect::Kind::Status:
		return rules.statusMessage(name, StatusKey(effect.status));
	case SkillEffect::Kind::Flinch:
		return rules.flinchMessage(name);
	case SkillEffect::Kind::Guard:
		return rules.guardMessage(name);
	}
	return "";
}

std::string StatusShortName(FighterStatus status) {
	switch (status) {
	case FighterStatus::Poison: return "PSN";
	case FighterStatus::Burn: return "BRL";
	case FighterStatus::Paralysis: return "PAR";
	case FighterStatus::Sleep: return "SOM";
	case FighterStatus::Leech: return "VMP";
	case FighterStatus::Freeze: return "GEL";
	case FighterStatus::Confusion: return "CNF";
	case FighterStatus::Bind: return "LIG";
	default: return "";
	}
}

void MarkText(ska::EntityManager& entities, BattleStage& stage, ska::EntityId fighter, std::string text, int tone) {
	if (text.empty() || !entities.hasComponent<ska::PositionComponent>(fighter) || !entities.hasComponent<ska::HitboxComponent>(fighter)) {
		return;
	}
	const auto& hitbox = entities.getComponent<ska::HitboxComponent>(fighter);
	const auto center = ska::PositionComponent::getCenterPosition(entities.getComponent<ska::PositionComponent>(fighter), hitbox);
	// The words of a fighter are stacked a little (several at once)
	auto above = 0.F;
	for (const auto& mark : stage.marks()) {
		if (mark.kind == BattleMark::Kind::Text && mark.age < 300 && std::abs(mark.position.x - center.x) < 1.F) {
			above += 16.F;
		}
	}
	auto mark = BattleMark{};
	mark.kind = BattleMark::Kind::Text;
	mark.position = ska::Point<float>{ center.x, center.y - static_cast<float>(hitbox.height) - 18.F - above };
	mark.value = tone;
	mark.text = std::move(text);
	stage.mark(std::move(mark));
}

const char* StatusKey(FighterStatus status) {
	switch (status) {
	case FighterStatus::Poison: return "poison";
	case FighterStatus::Burn: return "burn";
	case FighterStatus::Paralysis: return "paralysis";
	case FighterStatus::Sleep: return "sleep";
	case FighterStatus::Leech: return "leech";
	case FighterStatus::Freeze: return "freeze";
	case FighterStatus::Confusion: return "confusion";
	case FighterStatus::Bind: return "bind";
	default: return "none";
	}
}

void ApplySkillEffects(ska::EntityManager& entities, BattleStage& stage, BattleRules& rules, const SkillDescriptor& skill, ska::EntityId user, ska::EntityId target,
		std::vector<SkillEffect>* report) {
	const auto reported = [report](SkillEffect::Kind kind, ska::EntityId fighter, FighterStatus status) {
		if (report != nullptr) {
			auto effect = SkillEffect{};
			effect.kind = kind;
			effect.fighter = fighter;
			effect.status = status;
			report->push_back(effect);
		}
	};
	// The changes of the statistics : at each hit, or by a chance of their own (the dice rolled only then : the others' unchanged)
	const auto stages = skill.stageChance >= 100 || ska::NumberUtils::random(0, 99) < skill.stageChance;
	const auto none = Stages{};
	const auto targetFights = target != 0 && entities.hasComponent<FighterComponent>(target) && !entities.getComponent<FighterComponent>(target).knockedOut &&
		!entities.getComponent<FighterComponent>(target).inVessel;
	if (targetFights) {
		// (Its mist : nothing lowers its statistics, Brume)
		auto changes = stages ? skill.targetStages : none;
		if (entities.getComponent<FighterComponent>(target).mist > 0 && std::any_of(changes.begin(), changes.end(), [](int c) { return c < 0; })) {
			for (auto& change : changes) {
				change = std::max(0, change);
			}
			MarkText(entities, stage, target, rules.mark("mist"), 1);
			SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : the mist keeps the statistics of " << (entities.getComponent<FighterComponent>(target).player ? "the chromis of the player" : "a wild chromis");
		}
		ChangeStages(entities, stage, rules, target, changes, skill.effectDuration, report);
		auto& fighter = entities.getComponent<FighterComponent>(target);
		// Blown back (Hurlement) : away from its user
		if (skill.push > 0 && user != 0 && entities.hasComponent<ska::PositionComponent>(user) && entities.hasComponent<ska::PositionComponent>(target)) {
			const auto& from = entities.getComponent<ska::PositionComponent>(user);
			const auto& to = entities.getComponent<ska::PositionComponent>(target);
			auto dx = static_cast<float>(to.x - from.x);
			auto dy = static_cast<float>(to.y - from.y);
			const auto length = std::sqrt(dx * dx + dy * dy);
			if (length < 0.001F) {
				dx = 1.F;
				dy = 0.F;
			} else {
				dx /= length;
				dy /= length;
			}
			fighter.knockback = ska::Point<float>{ dx * static_cast<float>(skill.push), dy * static_cast<float>(skill.push) };
			fighter.windUp = 0;
			fighter.pendingSkill = -1;
			SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " is blown back " << skill.push << " px";
		}
		// The dice are rolled here, the rules decide (Data/Battle/status.miniska). One of several ("burn|paralysis|freeze") : by a die
		auto given = skill.status;
		if (given.find('|') != std::string::npos) {
			auto choices = std::vector<std::string>{};
			for (auto start = std::size_t{ 0 };;) {
				const auto bar = given.find('|', start);
				choices.push_back(given.substr(start, bar == std::string::npos ? std::string::npos : bar - start));
				if (bar == std::string::npos) {
					break;
				}
				start = bar + 1;
			}
			given = choices[static_cast<std::size_t>(ska::NumberUtils::random(0, static_cast<int>(choices.size()) - 1))];
		}
		// (Its safeguard : no status, Rune gardienne ; flinching all the same)
		if (!given.empty() && given != "guard" && given != "flinch" && fighter.safeguard > 0) {
			MarkText(entities, stage, target, rules.mark("safeguard"), 1);
			SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : the safeguard keeps " << given << " away";
			given.clear();
		}
		if (!given.empty() && given != "guard"
				&& rules.statusLands(given, skill.statusChance, ska::NumberUtils::random(0, 99), StatusKey(fighter.status))) {
			if (given == "flinch") {
				// Flinched : it stops a moment (its attack in preparation is lost) ; not again before a while (no chain of
				// flinches : Data/Battle/status.miniska "immunity")
				if (fighter.flinchGuard == 0) {
					fighter.stun = std::max(fighter.stun, rules.statusStun("flinch"));
					fighter.flinchGuard = rules.statusImmunity("flinch");
					fighter.windUp = 0;
					fighter.pendingSkill = -1;
					MarkText(entities, stage, target, rules.mark("flinch"), 2);
					reported(SkillEffect::Kind::Flinch, target, FighterStatus::None);
				}
			} else {
				const auto status = StatusFromName(given);
				// One status at a time
				if (status != FighterStatus::None && fighter.status == FighterStatus::None) {
					const auto maxHp = entities.hasComponent<BattleComponent>(target) ? entities.getComponent<BattleComponent>(target).maxHp : 1;
					fighter.status = status;
					fighter.statusTime = rules.statusDuration(given, skill.effectDuration);
					fighter.statusTickPeriod = rules.statusTickPeriod(given);
					fighter.statusTick = fighter.statusTickPeriod;
					fighter.statusDamage = rules.statusTickDamage(given, maxHp,
						entities.hasComponent<BattleComponent>(user) ? entities.getComponent<BattleComponent>(user).maxHp : maxHp);
					fighter.statusLeech = rules.statusLeech(given);
					fighter.statusSpeed = rules.statusSpeedPercent(given);
					fighter.statusSource = user;
					if (fighter.stopped()) {
						fighter.windUp = 0;
						fighter.pendingSkill = -1;
					}
					fighter.statusBurst = FighterComponent::StatusBurstDuration;
					SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " gets " << given;
					MarkText(entities, stage, target, rules.statusMark(StatusKey(status)), 2);
					stage.sound(StatusSound(StatusKey(status)));
					reported(SkillEffect::Kind::Status, target, status);
				}
			}
		}
	}

	// Sand in its eyes ([Effects] blind) : its aim wavers (not a status : it can have one too)
	if (targetFights && skill.blind > 0) {
		auto& fighter = entities.getComponent<FighterComponent>(target);
		fighter.blind = std::max(fighter.blind, skill.blind);
		SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " gets sand in its eyes";
		MarkText(entities, stage, target, rules.mark("blinded"), 2);
	}

	if (user != 0 && entities.hasComponent<FighterComponent>(user)) {
		ChangeStages(entities, stage, rules, user, stages ? skill.selfStages : none, skill.effectDuration, report);
		auto& self = entities.getComponent<FighterComponent>(user);
		// A stance (Riposte ; special : Voile reflet) : the next hit of its class taken is sent back
		if (skill.riposte > 0) {
			self.riposte = skill.riposte;
			self.riposteSpecial = skill.special;
			MarkText(entities, stage, user, rules.mark("stance"), 1);
		}
		// Stockage : its force stocked, up to the most (rules.miniska stockpileMost) ; Avale : spent, it heals
		if (skill.stockpile) {
			self.stockpile = std::min(self.stockpile + 1, rules.stockpileMost());
			MarkText(entities, stage, user, rules.mark("stockpile", self.stockpile), 1);
		}
		if (skill.swallow && entities.hasComponent<BattleComponent>(user)) {
			auto& healed = entities.getComponent<BattleComponent>(user);
			const auto gain = self.stockpile <= 0 ? 0 : std::max(1, healed.maxHp * rules.swallowPercent(self.stockpile) / 100);
			self.stockpile = 0;
			if (gain > 0 && healed.hp > 0) {
				healed.hp = std::min(healed.maxHp, healed.hp + gain);
				MarkText(entities, stage, user, rules.mark("heal", gain), 1);
				stage.sound(BattleSound::Heal);
			} else {
				MarkText(entities, stage, user, rules.mark("fails"), 1);
			}
		}
		// It heals, cures its status, sleeps (Repos), roots (Racines)
		if (skill.mends() && entities.hasComponent<BattleComponent>(user)) {
			auto& healed = entities.getComponent<BattleComponent>(user);
			auto mended = false;
			if ((skill.cure || skill.rest) && self.status != FighterStatus::None) {
				SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : " << (self.player ? "the chromis of the player" : "a wild chromis") << " is cured of " << StatusKey(self.status);
				self.clearStatus();
				MarkText(entities, stage, user, rules.mark("cured"), 1);
				stage.sound(BattleSound::Heal);
				mended = true;
			}
			const auto percent = skill.rest ? 100 : (skill.heal > 0 ? skill.heal : (skill.healBy.empty() ? 0 : rules.healBy(skill.healBy, stage.season)));
			const auto gain = std::min(healed.maxHp - healed.hp, std::max(1, healed.maxHp * percent / 100));
			if (percent > 0 && gain > 0 && healed.hp > 0) {
				healed.hp += gain;
				SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : " << (self.player ? "the chromis of the player" : "a wild chromis") << " heals " << gain << " (" << percent << "%)";
				MarkText(entities, stage, user, rules.mark("heal", gain), 1);
				stage.sound(BattleSound::Heal);
				mended = true;
			}
			if (skill.root > 0) {
				self.root = skill.root;
				self.rootTick = FighterComponent::RootPeriod;
				MarkText(entities, stage, user, rules.mark("rooted"), 1);
				mended = true;
			}
			// Repos : asleep its duration, whatever it had (a status at a time : the one cured)
			if (skill.rest && mended && self.status == FighterStatus::None) {
				self.status = FighterStatus::Sleep;
				self.statusTime = rules.statusDuration("sleep", skill.effectDuration);
				self.statusTickPeriod = 0;
				self.statusDamage = 0;
				self.statusSpeed = rules.statusSpeedPercent("sleep");
				self.statusSource = user;
				self.windUp = 0;
				self.pendingSkill = -1;
				self.statusBurst = FighterComponent::StatusBurstDuration;
				MarkText(entities, stage, user, rules.statusMark("sleep"), 2);
			}
			if (!mended) {
				MarkText(entities, stage, user, rules.mark("fails"), 1);
			}
		}
		// Its protections (Ténacité, Brume, Rune gardienne)
		const auto protect = [&](unsigned int duration, unsigned int& timer, const char* mark) {
			if (duration > 0) {
				timer = duration;
				MarkText(entities, stage, user, rules.mark(mark), 1);
			}
		};
		protect(skill.endure, self.endure, "endure");
		protect(skill.mist, self.mist, "mist");
		protect(skill.safeguard, self.safeguard, "safeguard");
		// Buée Noire : every fighter's statistics as they were
		if (skill.haze) {
			for (const auto fighter : stage.fighters) {
				if (!entities.hasComponent<FighterComponent>(fighter)) {
					continue;
				}
				auto& reset = entities.getComponent<FighterComponent>(fighter);
				reset.stages = {};
				reset.stageTime = {};
				reset.stageMultipliers.fill(1.F);
			}
			SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : the statistics of every fighter reset";
			MarkText(entities, stage, user, rules.mark("haze"), 1);
		}
		// Téléport : it leaves the battle, if it can (BattleDirectorSystem)
		if (skill.teleport) {
			stage.teleported = user;
		}
		if (skill.status == "guard") {
			auto& fighter = self;
			fighter.guard = std::min(skill.effectDuration, 1500u);
			MarkText(entities, stage, user, rules.mark("guard"), 1);
			reported(SkillEffect::Kind::Guard, user, FighterStatus::None);
		}
	}
}

void RageRises(ska::EntityManager& entities, BattleStage& stage, BattleRules& rules, ska::EntityId fighter) {
	SLOG_STATIC(ska::LogLevel::Debug, FighterComponent) << "Battle : a hit raises the attack of a raging creature";
	ChangeStages(entities, stage, rules, fighter, Stages{ 1, 0, 0, 0, 0, 0 }, entities.getComponent<FighterComponent>(fighter).rage + 4000, nullptr);
	MarkText(entities, stage, fighter, rules.mark("rage"), 1);
}

void Enrage(ska::EntityManager& entities, BattleStage& stage, BattleRules& rules, ska::EntityId fighter) {
	// For the rest of the battle (a long duration : the rules clamp it) : its attacks, both of them, and its speed
	ChangeStages(entities, stage, rules, fighter, Stages{ 1, 0, 1, 1, 0, 0 }, 600000, nullptr);
	MarkText(entities, stage, fighter, rules.mark("enraged"), 1);
}
