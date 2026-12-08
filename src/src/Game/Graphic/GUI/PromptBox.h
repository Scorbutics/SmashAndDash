#pragma once
#include <optional>
#include <vector>
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/Data/Events/InputMouseEvent.h"
#include "Core/Rectangle.h"
#include "Canvas.h"
#include "ScreenOverlay.h"
#include "../../Gameplay/CreatureGameEventDispatcher.h"

class WorldState;

namespace ska {
	class DrawableContainer;
}

// A choice asked by a script (GameDialog.select : WorldState::prompt), on the map, over a screen and in the battles : W S and
// Return (or the mouse), Escape or Backspace cancels
class PromptBox :
	public ska::SubObserver<ska::InputKeyEvent>,
	public ska::SubObserver<ska::InputMouseEvent> {
public:
	PromptBox(CreatureGameEventDispatcher& ged, WorldState& worldState);
	PromptBox(const PromptBox&) = delete;
	PromptBox& operator=(const PromptBox&) = delete;
	~PromptBox() override = default;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	bool onKey(ska::InputKeyEvent& event);
	bool onMouse(ska::InputMouseEvent& event);
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	Ui::ChoiceList m_choice;
	bool m_shown = false;
	// The trainer whose controls are held while the choice is asked
	std::optional<ska::EntityId> m_heldTrainer;
	bool m_lastBack = true;
	unsigned int m_time = 0;
	ScreenOverlay m_piece;
};
