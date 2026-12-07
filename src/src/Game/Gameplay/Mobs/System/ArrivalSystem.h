#pragma once
#include <functional>
#include <vector>
#include "Core/ECS/System.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Graphic/GraphicComponent.h"
#include "../ArrivalComponent.h"
#include "../../../Audio/MapSounds.h"

// Moves the wild Pokemon arriving on the map or leaving it (ArrivalComponent) : a glide down from the sky, a hop out of a
// hideout, a flight away ; facing where it goes, its wings beating (its walk frames). Arrived, "arrived" makes it a wild
// Pokemon (WildSpawner::wildArrived) ; the drawing is removed.
class ArrivalSystem : public ska::System<ska::RequiredComponent<ArrivalComponent, ska::PositionComponent, ska::GraphicComponent>, ska::PossibleComponent<>> {
public:
	using Arrived = std::function<void(const ArrivalComponent&)>;
	ArrivalSystem(ska::EntityManager& entityManager, Arrived arrived);
	~ArrivalSystem() override = default;

	// The hideouts that rustle (a Pokemon waits in it before it comes out) : the block, the time it has rustled (ms)
	struct Rustle {
		ska::Point<int> block;
		unsigned int age;
		ArrivalComponent::Effect effect;
	};
	std::vector<Rustle> rustles() const;
	// The silk threads of the Pokemon coming down from the trees : from the leaves to the Pokemon (world pixels : x, the
	// top and the bottom of the thread)
	struct Thread {
		int x;
		int top;
		int bottom;
	};
	std::vector<Thread> threads() const;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	MapSounds m_sounds;
	Arrived m_arrived;
};
