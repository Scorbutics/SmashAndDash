#pragma once
#include "Core/ECS/System.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "../WildCreatureComponent.h"
#include "../../Fight/FightComponent.h"

class WorldState;

// The Carnet (Data/Carnet.h) : the wild chromis on the screen are seen (an ink sketch of their species in the Carnet)
class CarnetSystem : public ska::System<ska::RequiredComponent<ska::PositionComponent, WildCreatureComponent, FightComponent>, ska::PossibleComponent<>> {
public:
	// Checked this often (ms)
	static constexpr unsigned int Delay = 500;

	CarnetSystem(ska::EntityManager& entityManager, WorldState& worldState) : System(entityManager), m_worldState(worldState) {}
	~CarnetSystem() override = default;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	WorldState& m_worldState;
	unsigned int m_elapsed = 0;
};
