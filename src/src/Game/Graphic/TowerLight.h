#pragma once
#include <array>
#include <memory>
#include <string>
#include <vector>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/DrawableFixedPriority.h"
#include "Graphic/Texture.h"

class WorldState;
namespace ska {
	class Renderer;
}

// The rooms of the tower of the storms : their floor (Menu/tower_floor_<k>.png, a design a room : floors.txt of the map, dungeon::TowerDesigns) and the light
// that runs in its channels (Menu/tower_glow_<k>.png), it pulses. Over the ground, under what stands on it
class TowerLight : public ska::DrawableFixedPriority {
public:
	explicit TowerLight(WorldState& worldState);
	void graphicUpdate(ska::DrawableContainer& drawables);
	void render(ska::Renderer& renderer) const override;

private:
	WorldState& m_worldState;
	void read() const;

	struct Design {
		ska::Texture floor, glow;
	};
	// (Loaded when a room shows them)
	mutable std::array<std::unique_ptr<Design>, 12> m_designs;
	mutable std::string m_map;
	mutable std::vector<std::string> m_rows;
};
