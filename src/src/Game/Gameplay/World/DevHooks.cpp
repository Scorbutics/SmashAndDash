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
		if (!enabled) {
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
		const auto lost = cpVect{ NAN, NAN };
		// (Not cpBodySetPosition : it checks it in Debug)
		if (name == "body" || name == "both") {
			space.getBody(hitbox.bodyIndex).body().p = lost;
		}
		if (name == "control" || name == "both") {
			space.getBody(hitbox.controlBodyIndex).body().p = lost;
		}
		std::cout << "Dev : the position of the trainer is lost (" << name << ")" << std::endl;
	}
}

void DevHooks::update(WorldState& worldState, CustomEntityManager& entities, const unsigned int ellapsedTime) {
	Console(worldState);
	Lose(worldState, entities, ellapsedTime);
}
