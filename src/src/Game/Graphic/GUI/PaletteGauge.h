#pragma once
#include <array>
#include "Graphic/Texture.h"
#include "Canvas.h"
#include "../../Gameplay/Control/Endurance.h"

namespace ska {
	class DrawableContainer;
}
class WorldState;

// The endurance of the trainer (Gameplay/Control/Endurance) : its palette, in the corner of its left hand (the bottom left ; the top left when
// the pad of a phone lies over the picture). A ball of paint a dab in its socket (Menu/palette : tools/assets/palette3d.sh), shrinking into
// it as it is used ; hidden while full, sliding in as soon as it is not ; a climb refused : it shakes, the dab missing blinks.
class PaletteGauge {
public:
	explicit PaletteGauge(WorldState& worldState);
	PaletteGauge(const PaletteGauge&) = delete;
	PaletteGauge& operator=(const PaletteGauge&) = delete;

	// The pictures (tools/render3d/scenes/palette.js) : the board, 200 x 140 design units from (16, 24) in its picture ; its size on the screen
	static constexpr int BoardWidth = 232, BoardHeight = 180, BallSize = 48;
	static constexpr float Scale = 0.72F;
	// The socket i of n (design units of the board) : its middle and radius, as scenes/palette.js
	static std::array<float, 3> Socket(int n, int i);

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	mutable std::array<ska::Texture, Endurance::MostDabs - 2> m_boards;
	mutable std::array<ska::Texture, Endurance::MostDabs> m_balls;
	mutable bool m_loaded = false;
	Ui::Layer m_layer;
	unsigned int m_time = 0;
	// 0 hidden .. 1 in place
	float m_shown = 0.F;
	// What the palette was (its sounds) ; -1 : not seen yet
	float m_level = -1.F;
	bool m_winded = false;
	unsigned int m_refused = 0;
};
