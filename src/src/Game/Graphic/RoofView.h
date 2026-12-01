#pragma once
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/DrawableFixedPriority.h"
#include "Graphic/Texture.h"

class WorldState;
namespace ska {
	class Renderer;
}

// The land seen from the roof of a tower (World/Roof), behind the map : far below, it slides a little as the player walks, clouds pass over it
class RoofView : public ska::DrawableFixedPriority {
public:
	explicit RoofView(WorldState& worldState);
	void graphicUpdate(ska::DrawableContainer& drawables);
	void render(ska::Renderer& renderer) const override;

private:
	WorldState& m_worldState;
	mutable ska::Texture m_land, m_cloud;
	mutable int m_shown = 0;
	mutable bool m_loaded = false;
};
