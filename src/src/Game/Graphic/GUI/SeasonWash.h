#pragma once
#include <optional>
#include "Canvas.h"
#include "../../Gameplay/World/WorldState.h"

namespace ska {
	class DrawableContainer;
}

// A season washing over the screen (a Croquis finished, the colour it teaches : Map.wash, Levels/croquis.miniska) : a blot of
// watercolour of its colour (the theme : bloom, season.<name>) spreads from the canvas until it covers the screen, then dries away.
// Over the world, under the dialogs
class SeasonWash {
public:
	explicit SeasonWash(WorldState& worldState);
	SeasonWash(const SeasonWash&) = delete;
	SeasonWash& operator=(const SeasonWash&) = delete;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

	// How long it spreads, how long it stays, how long it dries (ms)
	static constexpr unsigned int Spread = 1400;
	static constexpr unsigned int Stay = 1600;
	static constexpr unsigned int Dry = 1500;

private:
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	std::optional<WorldState::Wash> m_wash;
	unsigned int m_age = 0;
};
