#pragma once
#include <memory>
#include "Core/ECS/ISystem.h"

class WorldState;
class CustomEntityManager;

// What the tools of the agents need from the world, off unless the environment asks for it (AGENTS.md) :
//   SAD_WEB_CONSOLE=1     skalang in the page (tools/web/sad-web skalang) : a request in /sad-console.in, the answer in
//                         /sad-console.out (the file system of the page : no socket there)
//   SAD_DEV_LOSE=<what>   <what> becomes not a number 3 s after the map starts, once : "body" (the body of the trainer),
//                         "control" (its control body), "both" : what the game does of a position lost by the physics
namespace DevHooks {
	// At each update of the world, before its systems
	void update(WorldState& worldState, CustomEntityManager& entities, unsigned int ellapsedTime);
	// SAD_DEV_LOSE, where the physics would lose it : right after its step
	std::unique_ptr<ska::ISystem> lose(WorldState& worldState, CustomEntityManager& entities);
}
