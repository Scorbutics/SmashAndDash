#pragma once
#include <vector>
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/Data/Events/InputMouseEvent.h"
#include "Core/Rectangle.h"
#include "Graphic/Texture.h"
#include "Canvas.h"
#include "../../Gameplay/PokemonGameEventDispatcher.h"

class WorldState;

namespace ska {
	class DrawableContainer;
}

// The cards at the bottom of the map (the team, the bag, the Carnet, the options) : a click on one, or Tab or M (Menu), opens
// the menu of the trainer, a screen of the scripts (Data/Ui/menu.miniska)
class MapCards :
	public ska::SubObserver<ska::InputKeyEvent>,
	public ska::SubObserver<ska::InputMouseEvent>,
	public ska::SubObserver<InterfaceEvent> {
public:
	MapCards(PokemonGameEventDispatcher& ged, WorldState& worldState);
	MapCards(const MapCards&) = delete;
	MapCards& operator=(const MapCards&) = delete;
	~MapCards() override = default;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	bool onKey(ska::InputKeyEvent& event);
	bool onMouse(ska::InputMouseEvent& event);
	bool onInterface(InterfaceEvent& event);
	bool available() const;
	void open(const char* tab);
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	bool m_hidden = false;
	bool m_lastMenu = true;
	bool m_lastClick = true;
	unsigned int m_time = 0;
	// The first Pokemon of the team (the card of the team), read from time to time
	int m_leadId = -1;
	unsigned int m_leadCheck = 1500;
	mutable std::vector<ska::Rectangle> m_boxes;
	mutable std::optional<ska::Texture> m_lead;
	mutable int m_leadShown = -1;
	ska::Texture m_ball;
};
