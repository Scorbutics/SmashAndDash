#pragma once
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/DrawableFixedPriority.h"
#include "Graphic/Texture.h"

class WorldState;
namespace ska {
	class Renderer;
}

// The rooms of the tower of the storms : the light that runs in the channels of their floor (Menu/tower_glow.png, as the design of the floor :
// Tile::TowerRoom), it pulses ; sparks that run to the middle. Over the floor, under what stands on it
class TowerLight : public ska::DrawableFixedPriority {
public:
	explicit TowerLight(WorldState& worldState);
	void graphicUpdate(ska::DrawableContainer& drawables);
	void render(ska::Renderer& renderer) const override;

private:
	WorldState& m_worldState;
	mutable ska::Texture m_glow;
	mutable bool m_loaded = false;
};
