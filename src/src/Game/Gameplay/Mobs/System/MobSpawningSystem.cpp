#include "Game/__internalConfig/LoggerConfig.h"
#include "MobSpawningSystem.h"
#include "../MobDraw.h"
#include "../../../Utils/IDs.h"
#include "../../World/WorldImpl.h"
#include "Core/Utils/TimeUtils.h"
#include "../MobSpawner.h"
#include "../../World/Chunks/DespawnRules.h"
#include <cmath>
#include "../../World/Sizes.h"

MobSpawningSystem::MobSpawningSystem(ska::EntityManager& entityManager, MobSpawner& ms, const unsigned int delay) :
	System(entityManager),
	m_entities(entityManager),
	m_wild(entityManager),
	m_arriving(entityManager),
	m_mobSpawner(ms) {

	m_duration = delay;
	m_rmin = 8 * units::BlockPixels;
	m_rmax = m_rmin + 5 * units::BlockPixels;
	m_spawnNum = 1;
}

void MobSpawningSystem::refresh(unsigned int ellapsedTime) {
	if (m_mobSpawner.spawnsHeld()) {
		return;
	}
	// How far each area went since the last arrival (the trainer : it carries one), straight : its zigzags around what stands in its way do not
	// count ; its way from there, its speed
	auto walked = 0.F;
	auto heading = std::optional<float>{};
	auto running = false;
	for (const auto entityId : getEntities()) {
		const auto& pc = m_componentAccessor.get<ska::PositionComponent>(entityId);
		auto& way = m_ways[entityId];
		const auto now = ska::Point<float>{ static_cast<float>(pc.x) / units::BlockPixels, static_cast<float>(pc.y) / units::BlockPixels };
		if (!way.known) {
			way.from = now;
			way.last = now;
			way.known = true;
		}
		const auto step = std::hypot(now.x - way.last.x, now.y - way.last.y);
		// (A warp, a teleport : it starts from there)
		if (step > 3.F) {
			way.from = now;
		} else if (ellapsedTime > 0) {
			way.speed = way.speed * 0.95F + step * 1000.F / static_cast<float>(ellapsedTime) * 0.05F;
		}
		way.last = now;
		const auto dx = now.x - way.from.x, dy = now.y - way.from.y;
		way.walked = std::hypot(dx, dy);
		walked = std::max(walked, way.walked);
		if (way.walked > 4.F && way.speed > 1.F) {
			heading = std::atan2(dy, dx);
			running = way.speed > Running;
		}
	}
	// (The time of the game, not of the clock : the same arrivals whatever the speed of the machine, a game slowed or sped up)
	m_waited += ellapsedTime;
	const auto due = m_waited >= m_duration || walked >= Every;
	if (due && around() < chunks::SpawnCap) {
		ska::IniReader* reader = GetRandomMobSettings(m_mobSpawner);
		if (reader != nullptr) {
			const auto& processed = getEntities();
			for (ska::EntityId entityId : processed) {
				ska::PositionComponent& pc = m_componentAccessor.get<ska::PositionComponent>(entityId);
				const auto rmin = running ? m_rmin + 4 * units::BlockPixels : m_rmin + units::BlockPixels;
				const auto rmax = running ? m_rmax + 5 * units::BlockPixels : m_rmax + units::BlockPixels;
				m_mobSpawner.spawnMob(ska::Rectangle{static_cast<int>(pc.x), static_cast<int>(pc.y), 0, 0}, rmin, rmax, m_spawnNum, reader, heading);
			}
		}
		m_waited = 0;
		for (auto& [entity, way] : m_ways) {
			way.from = way.last;
			way.walked = 0.F;
		}
	} else if (due) {
		m_waited = 0;
	}
}

MobSpawningSystem::~MobSpawningSystem() {
}

int MobSpawningSystem::around() {
	auto count = static_cast<int>(m_arriving.getEntities().size());
	const auto radius = chunks::SpawnRadius * units::BlockPixels;
	for (const auto area : getEntities()) {
		const auto& center = m_componentAccessor.get<ska::PositionComponent>(area);
		for (const auto wild : m_wild.getEntities()) {
			if (!m_entities.hasComponent<ska::PositionComponent>(wild)) {
				continue;
			}
			const auto& position = m_entities.getComponent<ska::PositionComponent>(wild);
			if (std::hypot(static_cast<float>(position.x - center.x), static_cast<float>(position.y - center.y)) <= radius) {
				count++;
			}
		}
	}
	return count;
}
