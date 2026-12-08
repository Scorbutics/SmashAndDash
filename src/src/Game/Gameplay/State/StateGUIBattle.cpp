#include "Game/__internalConfig/LoggerConfig.h"
#include "StateGUIBattle.h"
#include "Core/Draw/DrawableContainer.h"

StateGUIBattle::StateGUIBattle(CustomEntityManager& em, BattleStage& stage, const BattleSystem& battle, ska::CameraSystem& camera, WorldState& worldState) :
	m_gui(em, stage, battle, camera, worldState),
	m_roof(worldState),
	m_tower(worldState) {

}
void StateGUIBattle::onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) {
	// (On the roof of a tower, in its rooms : what is drawn under the fight)
	m_roof.graphicUpdate(drawables);
	m_tower.graphicUpdate(drawables);
	//Affiche l'UI des combats et les attaques (disposé après le dessin de la capture item)
	m_gui.graphicUpdate(ellapsedTime, drawables);
}

void StateGUIBattle::beforeUnload() {
}

void StateGUIBattle::onEventUpdate(unsigned int) {
	//m_gui.eventUpdate(ellapsedTime);
}
