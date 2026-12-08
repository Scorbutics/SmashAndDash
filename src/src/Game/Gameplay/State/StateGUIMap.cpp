#include "Game/__internalConfig/LoggerConfig.h"
#include "StateGUIMap.h"
#include "Core/Draw/DrawableContainer.h"

StateGUIMap::StateGUIMap(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	m_dialogs(em, ged, worldState),
	m_screen(em, ged, worldState),
	m_cards(ged, worldState),
	m_prompt(ged, worldState),
	m_debug(ged, worldState),
	m_zone(worldState),
	m_carnet(worldState),
	m_wash(worldState),
	m_landmarks(worldState),
	m_ink(worldState),
	m_palette(worldState),
	m_air(worldState),
	m_storm(worldState),
	m_ambience(worldState) {
}

void StateGUIMap::onGraphicUpdate(unsigned int, ska::DrawableContainer& drawables) {
	m_dialogs.graphicUpdate(drawables);
	m_screen.graphicUpdate(drawables);
	m_cards.graphicUpdate(drawables);
	m_prompt.graphicUpdate(drawables);
	m_debug.graphicUpdate(drawables);
	m_zone.graphicUpdate(drawables);
	m_carnet.graphicUpdate(drawables);
	m_wash.graphicUpdate(drawables);
	m_landmarks.graphicUpdate(drawables);
	m_ink.graphicUpdate(drawables);
	m_palette.graphicUpdate(drawables);
	m_air.graphicUpdate(drawables);
	m_storm.graphicUpdate(drawables);
}

void StateGUIMap::onEventUpdate(unsigned int ellapsedTime) {
	m_dialogs.refresh(ellapsedTime);
	m_screen.refresh(ellapsedTime);
	m_cards.refresh(ellapsedTime);
	m_prompt.refresh(ellapsedTime);
	m_debug.refresh(ellapsedTime);
	m_zone.refresh(ellapsedTime);
	m_carnet.refresh(ellapsedTime);
	m_wash.refresh(ellapsedTime);
	m_landmarks.refresh(ellapsedTime);
	m_ink.refresh(ellapsedTime);
	m_palette.refresh(ellapsedTime);
	m_air.refresh(ellapsedTime);
	m_storm.refresh(ellapsedTime);
	m_ambience.refresh(ellapsedTime);
}
