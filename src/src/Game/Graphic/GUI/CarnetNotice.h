#pragma once
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include "Canvas.h"
#include "Graphic/Texture.h"
#include "../../Gameplay/Data/Carnet.h"

namespace ska {
	class DrawableContainer;
}
class WorldState;

// A new stage of a species in the Carnet (WorldState::takeCarnetNews) : a card at the top right of the screen, its picture
// (sketched, painted) and its name, a moment ; one after the other (not during a battle : they wait)
class CarnetNotice {
public:
	explicit CarnetNotice(WorldState& worldState);
	CarnetNotice(const CarnetNotice&) = delete;
	CarnetNotice& operator=(const CarnetNotice&) = delete;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

	static constexpr unsigned int Shown = 2800;
	static constexpr unsigned int Fade = 350;

private:
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	std::deque<std::pair<int, Carnet::Stage>> m_waiting;
	std::optional<std::pair<int, Carnet::Stage>> m_shown;
	std::string m_name;
	std::optional<ska::Texture> m_picture;
	unsigned int m_age = 0;
};
