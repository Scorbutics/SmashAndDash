#pragma once
#include <map>
#include <string>
#include <vector>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/DrawableFixedPriority.h"
#include "Graphic/Texture.h"
#include "World/GroundPictures.h"

class WorldState;
namespace ska {
	class Renderer;
}

// The rooms of the tower of the storms : the light that runs in the channels of their floor (Menu/tower_glow_<k>.png, the one of the
// picture Menu/tower_floor_<k>.png : ground.txt of the map), it pulses. On the floor, under the walls and what stands
class TowerLight : public ska::DrawableFixedPriority {
public:
	explicit TowerLight(WorldState& worldState);
	void graphicUpdate(ska::DrawableContainer& drawables);
	void render(ska::Renderer& renderer) const override;

private:
	WorldState& m_worldState;
	void read();

	// (The light of each picture of the map)
	std::map<std::string, ska::Texture> m_glows;
	std::string m_map;
	std::vector<ska::GroundPicture> m_pictures;
};
