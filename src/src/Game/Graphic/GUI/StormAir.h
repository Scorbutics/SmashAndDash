#pragma once
#include <memory>
#include "Audio/SDLSound.h"
#include "Canvas.h"
#include "Graphic/Texture.h"

namespace ska {
	class DrawableContainer;
}
class WorldState;

// What a storm shows over the world (World/Storm ; its fog is Shaders/paper) : its rain, a ring where the lightning will fall, the bolt, its
// thunder ; far from it, a dark cloud on the edge of the screen, its way
class StormAir {
public:
	explicit StormAir(WorldState& worldState);
	StormAir(const StormAir&) = delete;
	StormAir& operator=(const StormAir&) = delete;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	void render(Ui::Canvas& canvas) const;
	void cloud(Ui::Canvas& canvas, float zoom) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	mutable ska::Texture m_ring, m_cloud;
	mutable bool m_loaded = false;
	std::unique_ptr<ska::SDLSound> m_thunder;
	unsigned int m_time = 0;
	unsigned int m_rumble = 0;
	bool m_fallen = false;
};
