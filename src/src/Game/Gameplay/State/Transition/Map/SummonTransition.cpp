#include "Game/__internalConfig/LoggerConfig.h"
#include "SummonTransition.h"
#include "../../../CustomEntityManager.h"
#include "../../../VesselComponent.h"
#include "../../../System/VesselSystem.h"
#include "Core/Utils/TimeUtils.h"

SummonTransition::SummonTransition(CustomEntityManager& em, Path path, ska::Point<float>& landing) :
	ska::Task(std::bind(&SummonTransition::run, this, std::placeholders::_1)),
	m_entityManager(em),
	m_path(std::move(path)),
	m_landing(landing) {
}

bool SummonTransition::run(ska::Task&) {
	const auto now = ska::TimeUtils::getTicks();
	if (!m_thrown) {
		m_thrown = true;
		const auto [from, to] = m_path();
		m_landing = to;
		m_vessel = VesselSystem::Throw(m_entityManager, from, to, false);
		m_thrownAt = now;
		return true;
	}
	// Until it opened, and the chromis comes out
	if (!m_entityManager.hasComponent<VesselComponent>(m_vessel) || now - m_thrownAt >= MaxDuration) {
		return false;
	}
	if (!m_entityManager.getComponent<VesselComponent>(m_vessel).opened()) {
		return true;
	}
	if (m_openedAt == 0) {
		m_openedAt = now;
	}
	return now - m_openedAt < AppearDelay;
}
