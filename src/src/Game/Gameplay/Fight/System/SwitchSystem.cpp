#include "Game/__internalConfig/LoggerConfig.h"
#include "SwitchSystem.h"
#include <algorithm>
#include "Core/Inputs/InputContextManager.h"
#include "../BattleEffects.h"
#include "../BattleRules.h"
#include "../SkillsHolderComponent.h"
#include "BattleSystem.h"

SwitchSystem::SwitchSystem(ska::EntityManager& em, PokemonGameEventDispatcher& ged, BattleRules& rules, BattleStage& stage, BattleSystem& battle) :
	System(em),
	SubObserver<ska::InputKeyEvent>(std::bind(&SwitchSystem::onKeyInputEvent, this, std::placeholders::_1), ged),
	m_entities(em),
	m_rules(rules),
	m_stage(stage),
	m_battle(battle) {
}

bool SwitchSystem::standing(ska::EntityId entity) const {
	const auto& processed = getEntities();
	if (processed.find(entity) == processed.end()) {
		return false;
	}
	const auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
	return !fighter.knockedOut && !fighter.inBall && m_componentAccessor.get<BattleComponent>(entity).hp > 0;
}

bool SwitchSystem::onKeyInputEvent(ska::InputKeyEvent& event) {
	if (m_stage.phase() != BattlePhase::Fight || m_stage.turn.active() || m_stage.cinematic.active || m_stage.bondCall > 0 || !standing(m_stage.player) ||
		m_componentAccessor.get<FighterComponent>(m_stage.player).controlledByAI) {
		return true;
	}
	const auto& actions = event.icm.getActions();
	m_pressed = m_pressed || actions[ska::SwitchMember];
	if (m_stage.swap.picking > 0) {
		const ska::InputAction skills[] = { ska::InputAction::ShotSkill1, ska::InputAction::ShotSkill2, ska::InputAction::ShotSkill3, ska::InputAction::ShotSkill4 };
		for (auto index = 0; index < Page; index++) {
			if (actions[skills[index]]) {
				m_chosen = index;
			}
		}
	}
	return true;
}

void SwitchSystem::open(bool relay) {
	auto choices = m_stage.bench ? m_stage.bench() : std::vector<BenchMember>{};
	if (choices.empty()) {
		MarkText(m_entities, m_stage, m_stage.player, "Personne d'autre !", 2);
		return;
	}
	m_stage.swap.choices = std::move(choices);
	m_stage.swap.page = 0;
	m_stage.swap.relay = relay;
	m_stage.swap.picking = m_stage.switching.choice;
	m_chosen = -1;
	m_stage.slowMotion(0.2F, m_stage.swap.picking);
	m_stage.sound(BattleSound::ClashCursor);
}

void SwitchSystem::close() {
	m_stage.swap.picking = 0;
	m_stage.swap.choices.clear();
	m_stage.slowMotion(1.F, 0);
}

void SwitchSystem::perform(int teamIndex, bool relay) {
	if (!standing(m_stage.player) || !m_stage.switchTo || !m_stage.switchTo(teamIndex)) {
		return;
	}
	auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
	m_stage.swap.cooldown = m_stage.switching.cooldown;
	if (!relay) {
		// It appears, open to a hit
		fighter.recovery = m_stage.switching.appear;
		fighter.recoveryDuration = m_stage.switching.appear;
		return;
	}
	// The relay : it comes in attacking, its strongest hit, not interrupted
	m_stage.bond = 0;
	m_stage.say("Relais !", 1400);
	const auto& skills = m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills;
	auto best = -1;
	for (auto i = 0; i < static_cast<int>(skills.size()); i++) {
		const auto& skill = skills[static_cast<std::size_t>(i)];
		if (skill.particleNumber > 0 && skill.kind != SkillKind::Self && skill.power > 0 && (best < 0 || skill.power > skills[static_cast<std::size_t>(best)].power)) {
			best = i;
		}
	}
	if (best >= 0) {
		fighter.bondPower = 100;
		fighter.bondTime = 2200;
		fighter.armored = true;
		m_battle.useSkill(static_cast<unsigned int>(best), m_stage.player, true);
	}
	SLOG(ska::LogLevel::Info) << "Battle : the trainer relays";
}

void SwitchSystem::refresh(unsigned int ellapsedTime) {
	const auto pressed = m_pressed;
	m_pressed = false;
	auto& swap = m_stage.swap;
	swap.cooldown = swap.cooldown > m_stage.delta() ? swap.cooldown - m_stage.delta() : 0;
	const auto requested = m_stage.switchRequested;
	m_stage.switchRequested = -1;
	const auto relay = m_stage.relayAsked;
	m_stage.relayAsked = false;
	if (m_stage.phase() != BattlePhase::Fight || m_stage.turn.active() || m_stage.cinematic.active || !standing(m_stage.player)) {
		if (swap.picking > 0) {
			close();
		}
		return;
	}
	if (requested >= 0) {
		perform(requested, false);
		return;
	}
	if (relay) {
		open(true);
		return;
	}
	if (swap.picking > 0) {
		const auto at = swap.page * Page + m_chosen;
		if (m_chosen >= 0 && at < static_cast<int>(swap.choices.size())) {
			const auto index = swap.choices[static_cast<std::size_t>(at)].index;
			const auto relaying = swap.relay;
			close();
			perform(index, relaying);
		} else if (pressed && (swap.page + 1) * Page < static_cast<int>(swap.choices.size())) {
			swap.page++;
		} else if (pressed || swap.picking <= ellapsedTime) {
			close();
		} else {
			swap.picking -= ellapsedTime;
		}
		m_chosen = -1;
		return;
	}
	const auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
	if (pressed) {
		if (swap.cooldown > 0 || fighter.busy()) {
			MarkText(m_entities, m_stage, m_stage.player, "Pas maintenant !", 2);
		} else {
			open(false);
		}
	}
}
