#pragma once
#include "Core/State/StateBase.h"
#include "../CustomEntityManager.h"
#include "../CreatureGameEventDispatcher.h"
#include "../../Graphic/GUI/DebugPanel.h"
#include "../../Graphic/GUI/DialogBox.h"
#include "../../Graphic/GUI/MapCards.h"
#include "../../Graphic/GUI/PromptBox.h"
#include "../../Graphic/GUI/ScriptScreen.h"
#include "../../Graphic/GUI/ZoneBanner.h"
#include "../../Graphic/GUI/CarnetNotice.h"
#include "../../Graphic/GUI/SeasonWash.h"
#include "../../Graphic/GUI/Landmarks.h"
#include "../../Graphic/GUI/InkMarks.h"
#include "../../Graphic/GUI/PaletteGauge.h"
#include "../../Graphic/GUI/SeasonAir.h"
#include "../../Graphic/GUI/StormAir.h"
#include "../../Audio/Ambience.h"

class WorldState;

// The interface over the map and the battles, drawn with Ui::Canvas : the dialogs (DialogBox), the menu of the trainer
// (a screen of the scripts, opened by its cards : MapCards), the screens of the scripts (ScriptScreen), the choices they ask (PromptBox), the panel of the developers (DebugPanel), the name of the zone the player comes into (ZoneBanner), the new pages of the Carnet (CarnetNotice), the landmarks (Landmarks), the endurance (PaletteGauge)
class StateGUIMap :
	public ska::StateBase {
public:
	StateGUIMap(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState);
    virtual ~StateGUIMap() = default;

protected:
	virtual void onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) override;
	virtual void onEventUpdate(unsigned int ellapsedTime) override;

private:
	DialogBox m_dialogs;
	ScriptScreen m_screen;
	MapCards m_cards;
	PromptBox m_prompt;
	DebugPanel m_debug;
	ZoneBanner m_zone;
	CarnetNotice m_carnet;
	SeasonWash m_wash;
	Landmarks m_landmarks;
	InkMarks m_ink;
	PaletteGauge m_palette;
	SeasonAir m_air;
	StormAir m_storm;
	Ambience m_ambience;
};
