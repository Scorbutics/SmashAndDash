#include "Game/__internalConfig/LoggerConfig.h"
#include "BondSystem.h"
#include <cstdlib>
#include "Base/IO/Readers/IniReader.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "Core/Inputs/InputContextManager.h"
#include "../BattleEffects.h"
#include <algorithm>
#include "../BattleRules.h"
#include "../SkillsHolderComponent.h"
#include "../../World/WorldState.h"
#include "BattleSystem.h"

BondSystem::BondSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState, BattleStage& stage, BattleSystem& battle) :
	OfFighters(em),
	SubObserver<ska::InputKeyEvent>(std::bind(&BondSystem::onKeyInputEvent, this, std::placeholders::_1), ged),
	m_entities(em),
	m_worldState(worldState),
	m_stage(stage),
	m_battle(battle) {
}

int BondSystem::bestSkill() const {
	if (!m_entities.hasComponent<SkillsHolderComponent>(m_stage.player)) {
		return -1;
	}
	const auto opponent = m_componentAccessor.get<FighterComponent>(m_stage.player).opponent;
	if (!standing(opponent)) {
		return -1;
	}
	const auto& against = m_componentAccessor.get<BattleComponent>(opponent);
	const auto& skills = m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills;
	auto best = -1;
	auto most = 0;
	for (auto i = 0; i < static_cast<int>(skills.size()); i++) {
		const auto& skill = skills[static_cast<std::size_t>(i)];
		if (skill.kind == SkillKind::Self || !skill.hurts()) {
			continue;
		}
		const auto worth = (skill.damageBy.empty() ? std::max(skill.power, skill.fixedDamage) : 50) * m_worldState.getBattleRules().effectiveness(skill.type, against.type1, against.type2);
		if (worth > most) {
			best = i;
			most = worth;
		}
	}
	return best;
}

bool BondSystem::callable() const {
	return m_stage.phase() == BattlePhase::Fight && !m_stage.cinematic.active && m_stage.swap.picking == 0 && !m_stage.turn.active() && m_stage.bond >= BattleStage::BondFull && standing(m_stage.player);
}

bool BondSystem::free() const {
	const auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
	return !fighter.busy() && standing(fighter.opponent);
}

bool BondSystem::onKeyInputEvent(ska::InputKeyEvent& event) {
	if (!standing(m_stage.player) || m_componentAccessor.get<FighterComponent>(m_stage.player).controlledByAI) {
		return true;
	}
	const auto& actions = event.icm.getActions();
	auto& cinematic = m_stage.cinematic;
	if (m_stage.bondCall > 0) {
		const ska::InputAction skills[] = { ska::InputAction::ShotSkill1, ska::InputAction::ShotSkill2, ska::InputAction::ShotSkill3, ska::InputAction::ShotSkill4 };
		for (auto index = 0; index < 4; index++) {
			if (actions[skills[index]]) {
				m_chosen = index;
			}
		}
		m_rescue = m_rescue || actions[ska::Jump];
		m_silent = m_silent || actions[ska::Special];
		m_relay = m_relay || actions[ska::SwitchMember];
		return true;
	}
	if (!actions[ska::Special]) {
		return true;
	}
	if (!cinematic.active) {
		m_requested = true;
	} else if (!cinematic.pressed && cinematic.time >= BondCinematic::RingStart) {
		const auto gap = static_cast<int>(cinematic.time) - static_cast<int>(BondCinematic::RingClose);
		press(std::abs(gap) <= static_cast<int>(BondCinematic::PerfectWindow));
	}
	return true;
}

void BondSystem::open() {
	m_chosen = -1;
	m_rescue = false;
	m_silent = false;
	m_relay = false;
	m_stage.bondCall = m_worldState.getBattleRules().bondCallTime();
	m_stage.duelOpen = preparing();
	m_stage.slowMotion(0.15F, m_stage.bondCall);
	m_stage.sound(BattleSound::BondCharge);
}

void BondSystem::close() {
	m_stage.bondCall = 0;
	m_stage.duelOpen = false;
	m_stage.slowMotion(1.F, 0);
}

bool BondSystem::preparing() const {
	const auto opponent = m_componentAccessor.get<FighterComponent>(m_stage.player).opponent;
	if (!standing(opponent)) {
		return false;
	}
	const auto& enemy = m_componentAccessor.get<FighterComponent>(opponent);
	return (enemy.windUp > 0 && enemy.pendingSkill >= 0) || enemy.dashAttack.active();
}

void BondSystem::duel() {
	m_stage.bond = 0;
	m_stage.duelAsked = true;
	MarkText(m_entities, m_stage, m_stage.player, m_worldState.getBattleRules().mark("duel"), 1);
	m_stage.sound(BattleSound::BondRelease);
	SLOG(ska::LogLevel::Info) << "Battle : the trainer calls, Duel";
}

bool BondSystem::holds(bool stunned, int health) {
	if (m_holdsHealth != health || m_holdsStunned != stunned) {
		m_holdsStunned = stunned;
		m_holdsHealth = health;
		m_holds = m_worldState.getBattleRules().bondHolds(stunned, health);
	}
	return m_holds;
}

void BondSystem::rescue() {
	auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
	fighter.stun = 0;
	fighter.knockback = {};
	fighter.spentPips = 0;
	fighter.pipRefill = 0;
	fighter.invulnerable = std::max(fighter.invulnerable, 600U);
	if (fighter.stopped() || fighter.status == FighterStatus::Paralysis || fighter.status == FighterStatus::Bind || fighter.status == FighterStatus::Confusion) {
		fighter.clearStatus();
	}
	m_stage.bond = 0;
	const auto words = m_worldState.getBattleRules().mark("hold");
	MarkText(m_entities, m_stage, m_stage.player, words, 1);
	m_stage.say(words, 1400);
	m_stage.shake(140, 4);
	m_stage.sound(BattleSound::BondRelease);
	SLOG(ska::LogLevel::Info) << "Battle : the trainer calls, Tiens bon";
}

void BondSystem::start(int skillIndex) {
	m_skill = skillIndex;
	// (Blessed : its first call of the battle unleashes the skill of its faction, in that slot for the call)
	if (m_stage.blessing.has_value() && m_lent < 0) {
		auto& slot = m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills[static_cast<std::size_t>(m_skill)];
		m_lent = m_skill;
		m_lentSkill = slot;
		slot = *m_stage.blessing;
		m_stage.blessing.reset();
		SLOG(ska::LogLevel::Info) << "Battle : the blessing of its faction answers the call : " << slot.name;
	}
	const auto& skill = m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills[static_cast<std::size_t>(m_skill)];
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(m_componentAccessor.get<BattleComponent>(m_stage.player).monster) + ".ini" };
	auto& cinematic = m_stage.cinematic;
	cinematic = BondCinematic{};
	cinematic.active = true;
	cinematic.user = m_stage.player;
	cinematic.creature = data.exists("Description name") ? data.get<std::string>("Description name") : "?";
	cinematic.skill = skill.name;
	cinematic.line = m_worldState.getBattleRules().line("bond", cinematic.creature, cinematic.skill, 0, ska::NumberUtils::random(0, 999));
	m_stage.bond = 0;
	m_stage.hitStop(BondCinematic::Release);
	m_stage.sound(BattleSound::BondStart);
	SLOG(ska::LogLevel::Info) << "Battle : the bond unleashes " << cinematic.skill << " (\"" << cinematic.line << "\")";
}

void BondSystem::press(bool perfect) {
	auto& cinematic = m_stage.cinematic;
	cinematic.pressed = true;
	cinematic.pressedAt = cinematic.time;
	cinematic.perfect = perfect;
	cinematic.verdict = m_worldState.getBattleRules().bondVerdict(perfect);
	m_stage.sound(perfect ? BattleSound::BondPerfect : BattleSound::Guard);
}

void BondSystem::release() {
	auto& cinematic = m_stage.cinematic;
	cinematic.released = true;
	auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
	fighter.bondPower = m_worldState.getBattleRules().bondPower(cinematic.perfect);
	fighter.bondTime = BondTime;
	const auto kind = m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills[static_cast<std::size_t>(m_skill)].kind;
	fighter.armored = kind == SkillKind::Contact || kind == SkillKind::Dash;
	if (!m_battle.useSkill(static_cast<unsigned int>(m_skill), m_stage.player, true)) {
		fighter.bondTime = 0;
		SLOG(ska::LogLevel::Info) << "Battle : the skill of the bond could not go";
		return;
	}
	if (cinematic.perfect) {
		MarkText(m_entities, m_stage, m_stage.player, m_worldState.getBattleRules().mark("perfect"), 1);
	}
	m_stage.shake(260, 6);
	m_stage.sound(BattleSound::BondRelease);
	SLOG(ska::LogLevel::Info) << "Battle : the bond skill goes, " << fighter.bondPower << "% damage" << (cinematic.perfect ? " (perfect)" : "");
}

void BondSystem::refresh(unsigned int ellapsedTime) {
	auto& cinematic = m_stage.cinematic;
	// (The slot the blessing took : given back once its call is over and the skill gone)
	if (m_lent >= 0 && !cinematic.active && m_entities.hasComponent<SkillsHolderComponent>(m_stage.player)
		&& (!standing(m_stage.player) || !m_componentAccessor.get<FighterComponent>(m_stage.player).busy())) {
		m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills[static_cast<std::size_t>(m_lent)] = m_lentSkill;
		m_lent = -1;
	}
	if (!cinematic.active) {
		const auto requested = m_requested;
		m_requested = false;
		if (m_stage.bondCall > 0) {
			if (!callable()) {
				close();
				return;
			}
			const auto& skills = m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills;
			// (Seen preparing once during the call : it stays asked, its attack may go in the meantime)
			m_stage.duelOpen = m_stage.duelOpen || preparing();
			if (m_relay) {
				// (The gauge is spent once one comes in : SwitchSystem)
				close();
				m_relay = false;
				m_stage.relayAsked = true;
			} else if (m_rescue) {
				close();
				rescue();
			} else if (m_chosen >= 0 && skills[static_cast<std::size_t>(m_chosen)].particleNumber > 0 && free()) {
				close();
				start(m_chosen);
			} else if (m_silent && m_stage.duelOpen) {
				close();
				duel();
			} else if (m_silent || m_stage.bondCall <= ellapsedTime) {
				close();
			} else {
				// (A skill asked while the chromis cannot : told, the call goes on)
				if (m_chosen >= 0) {
					MarkText(m_entities, m_stage, m_stage.player, m_worldState.getBattleRules().mark("notNow"), 2);
				}
				m_stage.bondCall -= ellapsedTime;
			}
			m_chosen = -1;
			return;
		}
		if (!callable() || !m_entities.hasComponent<SkillsHolderComponent>(m_stage.player)) {
			return;
		}
		const auto& fighter = m_componentAccessor.get<FighterComponent>(m_stage.player);
		if (!fighter.controlledByAI) {
			if (requested) {
				open();
			}
			return;
		}
		const auto& bc = m_componentAccessor.get<BattleComponent>(m_stage.player);
		if (holds(fighter.stun > 0, bc.hp * 100 / std::max(1, bc.maxHp))) {
			rescue();
		} else if (const auto skill = bestSkill(); skill >= 0 && free()) {
			start(skill);
		}
		return;
	}
	// The cut-in slides in (GUIBattle::renderCinematic), then the ring closes on the chromis
	const auto before = cinematic.time;
	cinematic.time += ellapsedTime;
	const auto reached = [&](unsigned int time) { return before < time && cinematic.time >= time; };
	if (reached(120)) {
		m_stage.sound(BattleSound::ClashSwoosh);
	}
	if (reached(BondCinematic::RingStart) && !cinematic.pressed) {
		m_stage.sound(BattleSound::BondCharge);
	}
	if (m_stage.phase() != BattlePhase::Fight || !standing(cinematic.user)) {
		cinematic.active = false;
		return;
	}
	if (!cinematic.released) {
		// The battle stays stopped until the skill goes
		if (cinematic.time < BondCinematic::Release) {
			m_stage.hitStop(BondCinematic::Release - cinematic.time);
		}
		// The AI presses when the ring closes, perfect 1 time in 2
		if (!cinematic.pressed && m_componentAccessor.get<FighterComponent>(cinematic.user).controlledByAI && cinematic.time >= BondCinematic::RingClose - 40) {
			press(ska::NumberUtils::random(0, 1) == 0);
		}
		if (cinematic.time >= BondCinematic::Release && !m_stage.frozen()) {
			release();
		}
	}
	if (cinematic.time >= BondCinematic::Duration && cinematic.released) {
		cinematic.active = false;
	}
}
