#pragma once
#include <optional>
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "Graphic/AnimatedTexture.h"
#include "Fishing.h"
#include "../CreatureGameEventDispatcher.h"

class CustomEntityManager;
class WorldState;

// The trainer fishing (Map.fish, Levels/fishing.miniska ; the line : World/Fishing.h, drawn by Graphic/GUI/FishingView) : its
// controls held, its sheet the fishing one (Sprites/Charsets/1002.png) in the pose of the line, the action key strikes and the
// back key gives up ; the line over, its sheet and its controls back. The game logs "Fishing : ..." at each moment of it
// (tools/until)
class Angler : public ska::SubObserver<ska::InputKeyEvent> {
public:
	static constexpr int Sheet = 1002;

	Angler(CreatureGameEventDispatcher& ged, CustomEntityManager& entities, WorldState& world);
	~Angler() override = default;

	// The line cast to a block of water (the float lands in its middle) ; false : a line is already in the water, no trainer
	bool cast(ska::Point<int> block, fishing::Plan plan);
	void update(unsigned int ms);

	bool fishing() const { return m_line.has_value(); }
	const std::optional<fishing::Line>& line() const { return m_line; }
	ska::Point<int> block() const { return m_block; }
	std::optional<ska::EntityId> trainer() const { return m_trainer; }
	// How the last line ended
	fishing::Outcome outcome() const { return m_outcome; }
	// The trainer shows a pose of its fishing sheet (the animations : WorldState)
	bool posing(ska::EntityId entity) const { return m_line.has_value() && m_trainer == entity; }

private:
	bool onKey(ska::InputKeyEvent& event);
	void pose();
	void finish();

	CustomEntityManager& m_entities;
	WorldState& m_world;
	std::optional<fishing::Line> m_line;
	std::optional<ska::EntityId> m_trainer;
	ska::Point<int> m_block;
	fishing::Outcome m_outcome = fishing::Outcome::None;
	// Its sheet before
	ska::AnimatedTexture m_sheet;
	bool m_animatedWhenStill = false;
	// The keys : held (a press is counted when it comes down), pressed since the last step
	bool m_actionDown = true;
	bool m_backDown = true;
	bool m_strike = false;
	bool m_cancel = false;
	fishing::Phase m_logged = fishing::Phase::Done;
	bool m_nibbled = false;
};
