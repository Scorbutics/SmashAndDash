#pragma once
#include "Graphic/System/CameraStrategy.h"
#include "Core/ECS/EntityManager.h"
#include <optional>
#include "Core/Point.h"

class WorldState;

// The camera of the map : it follows the player (CameraFocusedComponent), a little ahead of where it walks
// In a dungeon it holds on the room the player is in, and slides to the next one (RoomSmoothing ms).
// (GridMovementComponent::velocity : LeadTime of its walk, Lead pixels at most), the lead moving smoothly (LeadSmoothing ms)
class ExploreCameraStrategy : public ska::CameraStrategy {
public:
	ExploreCameraStrategy(ska::EntityManager& entityManager, WorldState& worldState);
	~ExploreCameraStrategy() override = default;

	static constexpr float LeadTime = 0.22F;
	static constexpr float Lead = 56.F;
	static constexpr float LeadSmoothing = 320.F;
	static constexpr float RoomSmoothing = 110.F;

	std::pair<ska::Rectangle, const ska::EntityId*> focus(const std::unordered_set<ska::EntityId>& processed) override;

private:
	// (In a dungeon : the rooms on the edge of the floor are in the middle of the screen as the others)
	bool bounded() const override;

	ska::EntityManager& m_entityManager;
	WorldState& m_worldState;
	std::optional<ska::Point<float>> m_room;
	ska::Point<float> m_lead;
	unsigned int m_last = 0;
};
