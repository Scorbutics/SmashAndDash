#pragma once
#include "Canvas.h"

namespace ska {
	class DrawableContainer;
}
class WorldState;

// What floats in the air outdoors, by the season of the region : petals (spring), leaves (autumn), snow (winter) ; nothing in
// summer. Over the world, under the interface ; a season comes and goes smoothly
class SeasonAir {
public:
	explicit SeasonAir(WorldState& worldState);
	SeasonAir(const SeasonAir&) = delete;
	SeasonAir& operator=(const SeasonAir&) = delete;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	unsigned int m_time = 0;
	int m_season = -1;
	float m_amount = 0.F;
};
