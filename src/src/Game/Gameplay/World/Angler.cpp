#include "Game/__internalConfig/LoggerConfig.h"
#include "Angler.h"
#include "../../Audio/Sfx.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Graphic/GraphicComponent.h"
#include "WorldState.h"
#include "../CustomEntityManager.h"
#include "../Control/PlayerControls.h"
#include "../Control/GridMovementComponent.h"
#include "../../Graphic/CharsetSheet.h"
#include "../../Script/ScriptConstants.h"

Angler::Angler(CreatureGameEventDispatcher& ged, CustomEntityManager& entities, WorldState& world) :
	SubObserver<ska::InputKeyEvent>(std::bind(&Angler::onKey, this, std::placeholders::_1), ged),
	m_entities(entities),
	m_world(world) {
}

bool Angler::onKey(ska::InputKeyEvent& event) {
	const auto& actions = event.icm.getActions();
	const auto action = actions[ska::DoAction];
	const auto back = actions[ska::Cancel] || actions[ska::DeleteChar];
	if (m_line.has_value()) {
		m_strike = m_strike || (action && !m_actionDown);
		m_cancel = m_cancel || (back && !m_backDown);
	}
	m_actionDown = action;
	m_backDown = back;
	return true;
}

bool Angler::cast(ska::Point<int> block, fishing::Plan plan) {
	const auto* trainer = m_world.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	if (m_line.has_value() || trainer == nullptr || !m_entities.hasComponent<ska::GraphicComponent>(*trainer)
		|| m_entities.getComponent<ska::GraphicComponent>(*trainer).animatedSprites.empty()) {
		return false;
	}
	m_trainer = *trainer;
	m_block = block;
	m_line.emplace(std::move(plan));
	m_outcome = fishing::Outcome::None;
	// (The key that asked for it is still down : a press counts when it comes down again)
	m_actionDown = true;
	m_backDown = true;
	m_strike = false;
	m_cancel = false;
	m_nibbled = false;
	m_logged = fishing::Phase::Cast;
	HoldPlayerControls(m_entities, *m_trainer);
	Sfx::play("fish_cast", 0.8F);
	// Its fishing sheet, its own kept for after
	auto& graphic = m_entities.getComponent<ska::GraphicComponent>(*m_trainer);
	m_sheet = graphic.animatedSprites[0];
	auto& animation = m_entities.getComponent<ska::AnimationComponent>(*m_trainer);
	m_animatedWhenStill = animation.animatedWhenStill;
	Charset::load(graphic.animatedSprites[0], Sheet);
	pose();
	SLOG(ska::LogLevel::Info) << "Fishing : the line cast to block (" << block.x << ", " << block.y << "), " << (m_line->plan().species > 0 ? "a bite at " + std::to_string(m_line->plan().bite) + " ms" : std::string{ "nothing there" });
	return true;
}

void Angler::pose() {
	if (!m_trainer.has_value() || !m_line.has_value() || !m_entities.hasComponent<ska::AnimationComponent>(*m_trainer)) {
		return;
	}
	auto& animation = m_entities.getComponent<ska::AnimationComponent>(*m_trainer);
	animation.pose = static_cast<int>(m_line->pose());
	if (m_entities.hasComponent<GridMovementComponent>(*m_trainer)) {
		animation.state = m_entities.getComponent<GridMovementComponent>(*m_trainer).facing % 4;
	}
}

void Angler::update(const unsigned int ms) {
	if (!m_line.has_value()) {
		return;
	}
	// (The trainer gone : a reload, another map)
	const auto* trainer = m_world.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr || *trainer != *m_trainer) {
		m_line->update(fishing::LeapTime + fishing::ReelTime + m_line->plan().bite, false, true);
		m_outcome = fishing::Outcome::Cancel;
		m_line.reset();
		m_trainer.reset();
		return;
	}
	m_line->update(ms, m_strike, m_cancel);
	m_strike = false;
	m_cancel = false;
	if (m_line->nibbling() != m_nibbled) {
		m_nibbled = m_line->nibbling();
		if (m_nibbled) {
			Sfx::play("fish_nibble", 0.6F);
			SLOG(ska::LogLevel::Info) << "Fishing : a nibble";
		}
	}
	if (m_line->phase() != m_logged) {
		m_logged = m_line->phase();
		switch (m_logged) {
		case fishing::Phase::Wait:
			Sfx::play("fish_plop", 0.7F);
			SLOG(ska::LogLevel::Info) << "Fishing : the float on the water";
			break;
		case fishing::Phase::Bite:
			Sfx::play("fish_bite");
			SLOG(ska::LogLevel::Info) << "Fishing : it bites";
			break;
		case fishing::Phase::Leap:
			Sfx::play("fish_leap");
			SLOG(ska::LogLevel::Info) << "Fishing : struck in time, it leaps out";
			break;
		case fishing::Phase::Reel:
			Sfx::play(m_line->outcome() == fishing::Outcome::Early || m_line->outcome() == fishing::Outcome::Late ? "fish_miss" : "fish_reel", 0.8F);
			SLOG(ska::LogLevel::Info) << "Fishing : the line reeled in (" << fishing::Name(m_line->outcome()) << ")";
			break;
		default: break;
		}
	}
	if (m_line->done()) {
		finish();
		return;
	}
	pose();
}

void Angler::finish() {
	m_outcome = m_line->outcome();
	SLOG(ska::LogLevel::Info) << "Fishing : over, " << fishing::Name(m_outcome);
	if (m_entities.hasComponent<ska::GraphicComponent>(*m_trainer)) {
		auto& graphic = m_entities.getComponent<ska::GraphicComponent>(*m_trainer);
		if (!graphic.animatedSprites.empty()) {
			graphic.animatedSprites[0] = m_sheet;
		}
	}
	if (m_entities.hasComponent<ska::AnimationComponent>(*m_trainer)) {
		auto& animation = m_entities.getComponent<ska::AnimationComponent>(*m_trainer);
		animation.pose = -1;
		animation.animatedWhenStill = m_animatedWhenStill;
	}
	ReleasePlayerControls(m_entities, *m_trainer);
	m_line.reset();
	m_trainer.reset();
}
