#include "Game/__internalConfig/LoggerConfig.h"
#include "StateGUIMap.h"
#include "Core/Draw/DrawableContainer.h"

StateGUIMap::StateGUIMap(CustomEntityManager& em, PokemonGameEventDispatcher& ged, WorldState& worldState, Settings& settings) :
	m_dialogs(em, ged, worldState),
	m_menu(em, ged, worldState, settings),
	m_debug(ged, worldState),
	m_zone(worldState),
	m_carnet(worldState),
	m_landmarks(worldState),
	m_air(worldState) {
}

void StateGUIMap::onGraphicUpdate(unsigned int, ska::DrawableContainer& drawables) {
	m_dialogs.graphicUpdate(drawables);
	m_menu.graphicUpdate(drawables);
	m_debug.graphicUpdate(drawables);
	m_zone.graphicUpdate(drawables);
	m_carnet.graphicUpdate(drawables);
	m_landmarks.graphicUpdate(drawables);
	m_air.graphicUpdate(drawables);
}

void StateGUIMap::onEventUpdate(unsigned int ellapsedTime) {
	m_dialogs.refresh(ellapsedTime);
	m_menu.refresh(ellapsedTime);
	m_debug.refresh(ellapsedTime);
	m_zone.refresh(ellapsedTime);
	m_carnet.refresh(ellapsedTime);
	m_landmarks.refresh(ellapsedTime);
	m_air.refresh(ellapsedTime);
}
