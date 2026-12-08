#pragma once
#include "Core/State/StateBase.h"
#include "../CustomEntityManager.h"
#include "../CreatureGameEventDispatcher.h"
#include "../../Graphic/GUI/GUIBattle.h"
#include "../../Graphic/RoofView.h"
#include "../../Graphic/TowerLight.h"

class Settings;

class StateGUIBattle : public ska::StateBase {
public:
	StateGUIBattle(CustomEntityManager& em, BattleStage& stage, const BattleSystem& battle, ska::CameraSystem& camera, WorldState& worldState);
    //void bindGUI(Settings& s);
    virtual ~StateGUIBattle() = default;

protected:
	
	virtual void onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) override;
	virtual void beforeUnload() override;
	virtual void onEventUpdate(unsigned int ellapsedTime) override;

private:
	GUIBattle m_gui;
	RoofView m_roof;
	TowerLight m_tower;
};
