#pragma once
#include "Core/State/StateBase.h"
#include "../CustomEntityManager.h"
#include "../PokemonGameEventDispatcher.h"
#include "../../Graphic/GUI/DebugPanel.h"
#include "../../Graphic/GUI/DialogBox.h"
#include "../../Graphic/GUI/TrainerMenu.h"
#include "../../Graphic/GUI/ZoneBanner.h"
#include "../../Graphic/GUI/CarnetNotice.h"
#include "../../Graphic/GUI/Landmarks.h"
#include "../../Graphic/GUI/SeasonAir.h"

class Settings;
class WorldState;

// The interface over the map and the battles, drawn with Ui::Canvas : the dialogs (DialogBox), the menu of the trainer
// (TrainerMenu), the panel of the developers (DebugPanel), the name of the zone the player comes into (ZoneBanner), the new pages of the Carnet (CarnetNotice), the landmarks (Landmarks)
class StateGUIMap :
	public ska::StateBase {
public:
	StateGUIMap(CustomEntityManager& em, PokemonGameEventDispatcher& ged, WorldState& worldState, Settings& settings);
    virtual ~StateGUIMap() = default;

protected:
	virtual void onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) override;
	virtual void onEventUpdate(unsigned int ellapsedTime) override;

private:
	DialogBox m_dialogs;
	TrainerMenu m_menu;
	DebugPanel m_debug;
	ZoneBanner m_zone;
	CarnetNotice m_carnet;
	Landmarks m_landmarks;
	SeasonAir m_air;
};
