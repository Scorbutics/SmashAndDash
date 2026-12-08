#pragma once
#include <array>
#include <map>
#include <optional>
#include <string>
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/Data/Events/InputMouseEvent.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Inputs/InputToggle.h"
#include "Core/Point.h"
#include "Graphic/Texture.h"
#include "Canvas.h"
#include "LargeText.h"
#include "ScreenPainter.h"
#include "../../Gameplay/CreatureGameEventDispatcher.h"

class WorldState;
class CustomEntityManager;

namespace ska {
	class DrawableContainer;
}

// The screens described by the scripts (game.screen, Ui::ScreenModel) : drawn each frame, the keys (W S A D, Return, Escape or
// Backspace ; Tab or M closes) and the mouse given to them. While one is open the controls of the trainer are held. It closes
// with its script, when a battle starts, when the interface is hidden.
class ScriptScreen :
	public ska::SubObserver<ska::InputKeyEvent>,
	public ska::SubObserver<ska::InputMouseEvent>,
	public ska::SubObserver<InterfaceEvent> {
public:
	ScriptScreen(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState);
	ScriptScreen(const ScriptScreen&) = delete;
	ScriptScreen& operator=(const ScriptScreen&) = delete;
	~ScriptScreen() override = default;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	bool onKey(ska::InputKeyEvent& event);
	bool onMouse(ska::InputMouseEvent& event);
	bool onInterface(InterfaceEvent& event);
	// It takes the keys : not under a message, nor a choice
	bool listens() const;
	void render(Ui::Canvas& canvas) const;

	CustomEntityManager& m_entities;
	WorldState& m_worldState;
	Ui::Layer m_layer;
	std::optional<ska::EntityId> m_heldTrainer;
	bool m_shown = false;
	// (The page starts with the one of a menu : the title)
	Ui::Pad m_toldPad = Ui::Pad::Menu;
	bool m_hidden = false;
	bool m_closing = false;
	unsigned int m_time = 0;
	ska::InputToggleContainer m_lastToggles;
	bool m_lastConfirm = true;
	bool m_lastBack = true;
	bool m_lastMenu = true;
	std::array<bool, 4> m_lastHotkeys{ true, true, true, true };
	bool m_lastClick = true;
	ska::Point<int> m_mouse{};
	Ui::ScreenPainter m_painter;
	// By their names : the bars on their way to their value (and the part lost), the texts being written
	std::map<std::string, Ui::ScreenPainter::Tracked> m_tracked;
	void track(unsigned int ellapsedTime);
};
