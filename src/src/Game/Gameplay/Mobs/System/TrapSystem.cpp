#include "Game/__internalConfig/LoggerConfig.h"
#include "TrapSystem.h"
#include "../../../Audio/Sfx.h"
#include <algorithm>
#include <cmath>
#include "Core/ECS/Basics/Physic/CollidableComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Graphic/HasShadowComponent.h"
#include "Graphic/GraphicComponent.h"
#include "../../../Script/ScriptConstants.h"
#include "../../CustomEntityManager.h"
#include "../../World/WorldState.h"
#include "Scripting/ScriptVM.h"

TrapSystem::TrapSystem(CustomEntityManager& entityManager, WorldState& worldState) :
	System(entityManager),
	m_cem(entityManager),
	m_worldState(worldState) {
}

bool TrapSystem::dangerous(ska::EntityManager& entities, const ska::Point<int> block, const unsigned int time) {
	constexpr auto Step = 50U;
	const auto at = ska::Point<float>{ static_cast<float>(block.x), static_cast<float>(block.y) };
	for (const auto entity : entities.entities()) {
		if (!entities.hasComponent<TrapComponent>(entity)) {
			continue;
		}
		const auto& trap = entities.getComponent<TrapComponent>(entity);
		for (auto t = 0U; t <= time; t += Step) {
			if (trap.touches(at, t)) {
				return true;
			}
		}
	}
	return false;
}

void TrapSystem::place(CustomEntityManager& entities, const int sprite, const std::string& name, TrapComponent trap, const unsigned int blockSize) {
	const auto entity = entities.createCharacter(trap.from, sprite, blockSize, name);
	// A drawing only : it blocks nothing
	entities.removeComponent<ska::CollidableComponent>(entity);
	if (entities.hasComponent<ska::HasShadowComponent>(entity)) {
		entities.removeComponent<ska::HasShadowComponent>(entity);
	}
	auto& hitbox = entities.getComponent<ska::HitboxComponent>(entity);
	hitbox.yOffset -= hitbox.height;
	entities.getComponent<ska::GraphicComponent>(entity).sortStep = 0;
	entities.addComponent<TrapComponent>(entity, std::move(trap));
}

void TrapSystem::refresh(const unsigned int ellapsedTime) {
	m_hurt = std::min(m_hurt + ellapsedTime, SafeTime);
	const auto size = static_cast<float>(m_worldState.getWorld().getBlockSize());
	const auto* trainer = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	const auto player = m_worldState.playerPosition();
	const auto there = trainer != nullptr && player.has_value() && size > 0.F;
	const auto who = there ? ska::Point<float>{ player->x / size, player->y / size } : ska::Point<float>{};
	const auto block = ska::Point<int>{ static_cast<int>(std::lround(who.x)), static_cast<int>(std::lround(who.y)) };
	auto touched = false, hurt = false;
	auto covered = false;
	for (const auto entity : getEntities()) {
		auto& trap = m_componentAccessor.get<TrapComponent>(entity);
		trap.age += ellapsedTime;
		const auto at = trap.positionIn(0);
		auto& position = m_componentAccessor.get<ska::PositionComponent>(entity);
		position.x = std::lround(at.x * size);
		// (Just behind who stands on its block)
		position.y = std::lround(at.y * size) - 2;
		auto& animation = m_componentAccessor.get<ska::AnimationComponent>(entity);
		// (The rows of a sheet are its directions : up, right, down)
		static const int rows[] = { 2, 1, 0 };
		animation.state = rows[static_cast<int>(trap.shownIn(0))];
		const auto touches = there && trap.touches(who, 0);
		touched = touched || touches;
		hurt = hurt || (touches && trap.hurts);
		covered = covered || (there && trap.covers(block));
	}
	// (A map just changed : a blink going on stays in the drawing)
	if (m_first && trainer != nullptr && m_cem.hasComponent<ska::GraphicComponent>(*trainer)) {
		m_first = false;
		m_cem.getComponent<ska::GraphicComponent>(*trainer).effect.flash = 0;
	}
	if (!there || getEntities().empty()) {
		return;
	}
	if (!covered) {
		m_safe = block;
	}
	auto& effect = m_cem.getComponent<ska::GraphicComponent>(*trainer).effect;
	// It blinks while it is safe
	effect.flash = m_hurt < SafeTime && (m_hurt / 90) % 2 == 0 ? 150 : 0;
	// (The safe time is for what hurts : a gap of bare paper puts back each time, else who holds a key walks across while it blinks)
	if (touched && (m_hurt >= SafeTime || !hurt) && m_worldState.trainerControlled()) {
		// (Its sound once : a gap of bare paper puts back again and again in a row)
		if (hurt || m_hurt >= SafeTime) {
			Sfx::play(hurt ? "trap_spring" : "pit_fall", 0.8F);
		}
		m_hurt = 0;
		m_worldState.getCamera().shake(180, 5);
		if (m_safe.has_value()) {
			CustomEntityManager::place(m_cem, m_worldState.getSpace(), *trainer, { static_cast<float>(m_safe->x) * size, static_cast<float>(m_safe->y) * size });
		}
		SLOG(ska::LogLevel::Info) << "Trap : the player is touched on " << block.x << " " << block.y << (hurt ? "" : " (put back only)");
		if (hurt) {
			auto context = ska::scripting::ScriptContext{};
			context.name = File;
			m_worldState.getScripts().start(File, { "hurt" }, context);
		}
	}
}
