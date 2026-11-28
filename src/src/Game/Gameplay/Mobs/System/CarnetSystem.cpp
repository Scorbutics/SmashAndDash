#include "Game/__internalConfig/LoggerConfig.h"
#include "CarnetSystem.h"
#include "../../World/WorldState.h"
#include "Graphic/System/CameraSystem.h"

void CarnetSystem::refresh(const unsigned int ellapsedTime) {
	m_elapsed += ellapsedTime;
	if (m_elapsed < Delay || m_worldState.battleStage() != nullptr) {
		return;
	}
	m_elapsed = 0;
	const auto& display = m_worldState.getCamera().getDisplay();
	for (const auto entity : getEntities()) {
		const auto& position = m_componentAccessor.get<ska::PositionComponent>(entity);
		if (position.x < display.x || position.y < display.y || position.x > display.x + display.w || position.y > display.y + display.h) {
			continue;
		}
		const auto& fight = m_componentAccessor.get<FightComponent>(entity);
		const auto species = fight.opponentScriptId;
		if (m_worldState.getCarnet().stage(species) == Carnet::Stage::Unknown) {
			m_worldState.carnetSee(species, static_cast<int>(fight.level));
		}
	}
}
