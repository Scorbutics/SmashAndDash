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
#include "../../Gameplay/PokemonGameEventDispatcher.h"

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
	ScriptScreen(CustomEntityManager& em, PokemonGameEventDispatcher& ged, WorldState& worldState);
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
	void sprite(Ui::Canvas& canvas, int monster, int x, int y, float scale) const;
	// Its frame of the map, facing, still : x y the top left of the frame, bigger around its centre
	void sheet(Ui::Canvas& canvas, int monster, int x, int y, float scale, unsigned char alpha) const;
	const ska::Texture* charset(int monster) const;
	const ska::Texture* picture(const std::string& file) const;

	CustomEntityManager& m_entities;
	WorldState& m_worldState;
	Ui::Layer m_layer;
	std::optional<ska::EntityId> m_heldTrainer;
	bool m_shown = false;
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
	mutable std::map<int, std::optional<ska::Texture>> m_charsets;
	mutable std::map<std::string, std::optional<ska::Texture>> m_pictures;
	// By their names : the bars on their way to their value (and the part lost), the texts being written
	struct Shown {
		float value = 0.F;
		float trail = 0.F;
		unsigned int hold = 0;
		std::string text;
		unsigned int age = 0;
		bool seen = false;
	};
	std::map<std::string, Shown> m_tracked;
	void track(unsigned int ellapsedTime);
};
