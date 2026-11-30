#pragma once
#include <optional>
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/System.h"
#include "../TrapComponent.h"

class CustomEntityManager;
class WorldState;

// The traps of the rooms : their turns, their drawing (the rows of their sheet : asleep, soon, out), who they touch. Who is touched
// is back on the last safe block it stood on, safe a while ; what it costs is the script (Levels/trap.miniska, hurt).
class TrapSystem :
	public ska::System<ska::RequiredComponent<TrapComponent, ska::PositionComponent, ska::AnimationComponent>, ska::PossibleComponent<>> {
public:
	TrapSystem(CustomEntityManager& entityManager, WorldState& worldState);
	~TrapSystem() override = default;

	static constexpr auto File = "./Levels/trap.miniska";
	// Nothing hurts again before (ms)
	static constexpr unsigned int SafeTime = 900;

	// Something hurts who would stand on this block between now and then, "time" ms
	static bool dangerous(ska::EntityManager& entities, ska::Point<int> block, unsigned int time);
	// A trap (drawn : the sheet "sprite" of the charsets) ; nothing when there is one of this name
	static void place(CustomEntityManager& entities, int sprite, const std::string& name, TrapComponent trap, unsigned int blockSize);

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	CustomEntityManager& m_cem;
	WorldState& m_worldState;
	std::optional<ska::Point<int>> m_safe;
	unsigned int m_hurt = SafeTime;
	bool m_first = true;
};
