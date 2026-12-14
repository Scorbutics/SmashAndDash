#include "Game/__internalConfig/LoggerConfig.h"
#include "DevHooks.h"
#include <cmath>
#include <cstdlib>
#include <chipmunk/chipmunk_structs.h>
#include <iostream>
#include "WorldState.h"
#include "../CustomEntityManager.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Physic/Space.h"
#include "../../Script/ScriptConstants.h"

namespace {
	void Lose(WorldState& worldState, CustomEntityManager& entities, const unsigned int ellapsedTime) {
		static const auto* what = std::getenv("SAD_DEV_LOSE");
		static auto elapsed = 0U;
		static auto done = false;
		if (what == nullptr || done) {
			return;
		}
		elapsed += ellapsedTime;
		const auto* trainer = worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
		if (elapsed < 3000 || trainer == nullptr) {
			return;
		}
		done = true;
		const auto name = std::string{ what };
		const auto& hitbox = entities.getComponent<ska::cp::HitboxComponent>(*trainer);
		auto& space = worldState.getSpace();
		// (Not cpBodySetPosition : it checks it in Debug ; its transform, which its position is read from, too)
		const auto lose = [](cpBody& body) {
			body.p = cpVect{ NAN, NAN };
			body.transform.tx = body.transform.ty = NAN;
		};
		if (name == "body" || name == "both") {
			lose(space.getBody(hitbox.bodyIndex).body());
		}
		if (name == "control" || name == "both") {
			lose(space.getBody(hitbox.controlBodyIndex).body());
		}
		std::cout << "Dev : the position of the trainer is lost (" << name << ")" << std::endl;
	}
}

namespace {
	class LoseSystem : public ska::ISystem {
	public:
		LoseSystem(WorldState& worldState, CustomEntityManager& entities) : m_worldState(worldState), m_entities(entities) {}
		~LoseSystem() override = default;
		void update(unsigned int ellapsedTime) override { Lose(m_worldState, m_entities, ellapsedTime); }
	private:
		WorldState& m_worldState;
		CustomEntityManager& m_entities;
	};
}

std::unique_ptr<ska::ISystem> DevHooks::lose(WorldState& worldState, CustomEntityManager& entities) {
	return std::make_unique<LoseSystem>(worldState, entities);
}
