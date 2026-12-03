#include "Game/__internalConfig/LoggerConfig.h"
#include "DevHooks.h"
#include <cmath>
#include <chipmunk/chipmunk_structs.h>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include "WorldState.h"
#include "../CustomEntityManager.h"
#include "Core/Dev/DevConsole.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Physic/Space.h"
#include "Scripting/ScriptVM.h"
#include "../../Script/ScriptConstants.h"

namespace {
	void Console(WorldState& worldState) {
		static const auto enabled = std::getenv("SAD_WEB_CONSOLE") != nullptr;
		// (A look at the files : not at each step, it would weigh on what the tools measure)
		static auto steps = 0U;
		if (!enabled || ++steps % 8 != 0) {
			return;
		}
		static constexpr auto In = "/sad-console.in";
		auto file = std::ifstream{ In, std::ios::binary };
		if (!file.good()) {
			return;
		}
		const auto code = std::string{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };
		file.close();
		std::remove(In);
		worldState.getScripts().eval(code, [](ska::DevReply reply) {
			auto out = std::ofstream{ "/sad-console.out", std::ios::binary };
			out << (reply.ok ? "+" : "-") << (reply.ok ? reply.value : reply.error);
		});
	}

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

void DevHooks::update(WorldState& worldState, CustomEntityManager& entities, const unsigned int ellapsedTime) {
	Console(worldState);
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
