#include "Game/__internalConfig/LoggerConfig.h"
#include "TrainerItemSystem.h"
#include <algorithm>
#include <cstdlib>
#include "Base/IO/Readers/IniReader.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Core/Inputs/InputContextManager.h"
#include "../BattleEffects.h"
#include "../BattleItems.h"
#include "../BattleRules.h"
#include "../../Data/Bag.h"
#include "../../Data/Team.h"
#include "../../VesselComponent.h"
#include "../../System/VesselSystem.h"
#include "../../World/WorldState.h"

TrainerItemSystem::TrainerItemSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState, BattleStage& stage) :
	OfFighters(em),
	SubObserver<ska::InputKeyEvent>(std::bind(&TrainerItemSystem::onKeyInputEvent, this, std::placeholders::_1), ged),
	m_entities(em),
	m_ged(ged),
	m_worldState(worldState),
	m_stage(stage) {
	updateSlot();
}

void TrainerItemSystem::updateSlot() {
	auto& bag = m_worldState.getBag();
	const auto usable = BattleItems(bag, m_worldState.getBattleRules());
	if (std::find(usable.begin(), usable.end(), m_item) == usable.end()) {
		// The item chosen ran out : the first one usable (in the order of the bag)
		m_item = usable.empty() ? -1 : usable.front();
	}
	auto& slot = m_stage.itemSlot;
	slot.item = m_item;
	slot.amount = m_item >= 0 ? bag.count(m_item) : 0;
	const auto data = m_item >= 0 ? Bag::data(m_item) : std::optional<ItemData>{};
	slot.name = data.has_value() ? data->name : "";
	slot.cooldown = m_vessel.has_value() ? 1.F : static_cast<float>(m_cooldown) / static_cast<float>(Cooldown);
}
void TrainerItemSystem::next() {
	const auto usable = BattleItems(m_worldState.getBag(), m_worldState.getBattleRules());
	if (usable.empty()) {
		return;
	}
	const auto current = std::find(usable.begin(), usable.end(), m_item);
	m_item = current == usable.end() || current + 1 == usable.end() ? usable.front() : *(current + 1);
	updateSlot();
}
bool TrainerItemSystem::onKeyInputEvent(ska::InputKeyEvent& event) {
	const auto& actions = event.icm.getActions();
	if (m_stage.phase() != BattlePhase::Fight || m_stage.turn.active() || m_stage.cinematic.active) {
		return true;
	}
	// The chromis of the player played by the AI (SAD_BATTLE_AUTOPLAY) : the keys do nothing
	const auto& processed = getEntities();
	if (processed.find(m_stage.player) == processed.end() || m_componentAccessor.get<FighterComponent>(m_stage.player).controlledByAI) {
		return true;
	}
	if (actions[ska::NextItem]) {
		next();
	}
	if (actions[ska::UseItem]) {
		use();
	}
	return true;
}

void TrainerItemSystem::use() {
	if (m_item < 0 || m_cooldown > 0 || m_vessel.has_value()) {
		return;
	}
	const auto data = Bag::data(m_item);
	if (!data.has_value() || m_worldState.getBag().count(m_item) <= 0) {
		return;
	}
	const auto vessel = m_worldState.getBattleRules().itemKind(m_item) == "capture";
	const auto used = vessel ? throwVessel(m_item) : heal(m_item);
	if (used) {
		m_cooldown = Cooldown;
		m_stage.cue(BattleCue{ vessel ? "capture" : "potion", data->name });
		SLOG(ska::LogLevel::Info) << "Battle : the trainer uses the item " << m_item << " (" << data->name << ")";
	}
	updateSlot();
}

bool TrainerItemSystem::heal(int item) {
	return standing(m_stage.player) && HealFighter(m_entities, m_stage, m_worldState.getBattleRules(), m_worldState.getBag(), item, m_stage.player) > 0;
}
bool TrainerItemSystem::throwVessel(int item) {
	// At the opponent of the chromis of the player (else the first wild chromis standing)
	auto target = ska::EntityId{ 0 };
	const auto& processed = getEntities();
	if (processed.find(m_stage.player) != processed.end() && standing(m_componentAccessor.get<FighterComponent>(m_stage.player).opponent)) {
		target = m_componentAccessor.get<FighterComponent>(m_stage.player).opponent;
	}
	for (const auto entity : m_stage.fighters) {
		if (target == 0 && standing(entity) && m_componentAccessor.get<FighterComponent>(entity).team != 0) {
			target = entity;
		}
	}
	if (target == 0 || m_componentAccessor.get<FighterComponent>(target).team == 0) {
		return false;
	}
	if (!RoomForAnother(m_worldState)) {
		MarkText(m_entities, m_stage, m_stage.player, m_worldState.getBattleRules().mark("boxFull"), 2);
		return false;
	}
	const auto trainer = m_stage.trainer;
	if (!trainer.has_value() || !m_entities.hasComponent<ska::PositionComponent>(*trainer) || !m_entities.hasComponent<ska::HitboxComponent>(*trainer)) {
		return false;
	}
	m_worldState.getBag().remove(item, 1);

	// The dice : the battle rolls them, the rules give the chance. Caught : 3 shakes ; else fewer the further it was
	const auto dice = RollCapture(m_entities, m_worldState, target, item);
	m_caught = dice.caught;
	const auto from = center(*trainer);
	const auto to = center(target);
	const auto vessel = VesselSystem::Throw(m_entities, from, to, false);
	auto& component = m_entities.getComponent<VesselComponent>(vessel);
	component.capture = true;
	component.caught = m_caught;
	component.shakes = dice.shakes;
	m_vessel = vessel;
	m_target = target;
	// The trainer faces where it throws (0 : down, 1 : right, 2 : up, 3 : left)
	if (m_entities.hasComponent<ska::AnimationComponent>(*trainer)) {
		const auto dx = to.x - from.x;
		const auto dy = to.y - from.y;
		m_entities.getComponent<ska::AnimationComponent>(*trainer).state = std::abs(dx) > std::abs(dy) ? (dx > 0.F ? 1 : 3) : (dy > 0.F ? 0 : 2);
	}
	m_stage.sound(BattleSound::Cast);
	return true;
}

void TrainerItemSystem::release(ska::EntityId target) {
	if (!m_entities.hasComponent<FighterComponent>(target)) {
		return;
	}
	auto& fighter = m_entities.getComponent<FighterComponent>(target);
	if (!fighter.inVessel) {
		return;
	}
	fighter.inVessel = false;
	fighter.recall = -1;
	fighter.appear = 0;
	MarkText(m_entities, m_stage, target, m_worldState.getBattleRules().mark("released"), 1);
	SLOG(ska::LogLevel::Info) << "Battle : the wild chromis breaks free";
}

void TrainerItemSystem::capture(ska::EntityId target) {
	CaptureFighter(m_entities, m_ged, m_worldState, m_stage, target);
}
void TrainerItemSystem::updateVessel() {
	if (!m_vessel.has_value()) {
		return;
	}
	const auto& processed = getEntities();
	const auto targetHere = processed.find(m_target) != processed.end();
	if (!m_entities.hasComponent<VesselComponent>(*m_vessel)) {
		// The vessel is gone (its course is over)
		if (targetHere && !m_caught) {
			release(m_target);
		}
		m_vessel.reset();
		return;
	}
	auto& vessel = m_entities.getComponent<VesselComponent>(*m_vessel);
	if (!targetHere) {
		vessel.capture = false;
		return;
	}
	auto& fighter = m_componentAccessor.get<FighterComponent>(m_target);
	switch (vessel.state) {
	case VesselComponent::State::Flying:
		// It follows the wild chromis (it moves during the flight) ; K.O. meanwhile : the vessel only opens
		if (standing(m_target)) {
			vessel.to = center(m_target);
		} else {
			vessel.capture = false;
		}
		break;
	case VesselComponent::State::Bouncing:
	case VesselComponent::State::Shaking:
		// It goes in the vessel : it shrinks into the light (FighterSystem), it does not fight anymore
		if (vessel.capture && !fighter.inVessel && !fighter.knockedOut) {
			fighter.inVessel = true;
			fighter.recall = 0;
			fighter.windUp = 0;
			fighter.lunge = 0;
			fighter.recovery = 0;
			fighter.pendingSkill = -1;
			fighter.dash = 0;
			fighter.dashAttack = {};
		}
		break;
	case VesselComponent::State::Caught:
		if (fighter.inVessel && !fighter.captured) {
			capture(m_target);
		}
		break;
	case VesselComponent::State::Open:
	case VesselComponent::State::Gone:
		if (!m_caught) {
			release(m_target);
		}
		break;
	}
}

void TrainerItemSystem::refresh(unsigned int) {
	const auto delta = m_stage.delta();
	m_cooldown = m_cooldown > delta ? m_cooldown - delta : 0;
	if (m_stage.itemRequested >= 0) {
		const auto usable = BattleItems(m_worldState.getBag(), m_worldState.getBattleRules());
		if (m_stage.phase() == BattlePhase::Fight && !m_stage.turn.active() && !m_stage.cinematic.active && std::find(usable.begin(), usable.end(), m_stage.itemRequested) != usable.end()) {
			m_item = m_stage.itemRequested;
			use();
		}
		m_stage.itemRequested = -1;
	}
	updateVessel();
	// The battle ends during a capture (the chromis of the player K.O., or it fled) : the wild chromis comes out
	if (m_stage.phase() != BattlePhase::Fight && m_stage.phase() != BattlePhase::KnockOut && m_vessel.has_value() && !m_caught) {
		const auto& processed = getEntities();
		if (processed.find(m_target) != processed.end()) {
			release(m_target);
		}
		if (m_entities.hasComponent<VesselComponent>(*m_vessel)) {
			m_entities.getComponent<VesselComponent>(*m_vessel).capture = false;
		}
		m_vessel.reset();
	}
	updateSlot();
}
