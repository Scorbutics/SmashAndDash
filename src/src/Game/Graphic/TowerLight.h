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
// picture Menu/tower_floor_<k>.png : ground.txt of the map), it pulses, sparks run
// to the middle (Menu/tower_paths.txt, tools/render3d/paths.mjs). On the floor, under the walls and what stands ; on the walls, arcs between the coils
class TowerLight : public ska::DrawableFixedPriority {
public:
	explicit TowerLight(WorldState& worldState);
	TowerLight(const TowerLight&) = delete;
	TowerLight& operator=(const TowerLight&) = delete;
	void graphicUpdate(ska::DrawableContainer& drawables);
	void render(ska::Renderer& renderer) const override;

private:
	WorldState& m_worldState;
	void read();

	// (The light of each picture of the map)
	std::map<std::string, ska::Texture> m_glows;
	std::string m_map;
	std::vector<ska::GroundPicture> m_pictures;
	// A channel of a design : its points (pixels of its picture), from its far end
	struct Channel {
		bool large = false;
		std::vector<ska::Point<float>> points;
		float length = 0.F;
	};
	void sparks(ska::Renderer& renderer, const std::vector<Channel>& channels, int x, int y, int room) const;
	void walls(ska::Renderer& renderer) const;
	void spark(ska::Renderer& renderer, float x, float y, float scale, float alpha) const;
	std::map<std::string, std::vector<Channel>> m_channels;
	// Its walls : where, 2 two coils, 3 a lamp
	struct Coil {
		int x, y, kind;
	};
	std::vector<Coil> m_coils;
	ska::Texture m_spark;
	// What runs on the walls : over them
	class Walls : public ska::DrawableFixedPriority {
	public:
		explicit Walls(const TowerLight& light) : m_light(light) {}
		void render(ska::Renderer& renderer) const override { m_light.walls(renderer); }
	private:
		const TowerLight& m_light;
	};
	Walls m_walls{ *this };
	void arc(ska::Renderer& renderer, ska::Point<float> a, ska::Point<float> b, unsigned int seed) const;
	void puzzles(ska::Renderer& renderer) const;
	// What passes over what stands : the arcs, the charge
	class Puzzles : public ska::DrawableFixedPriority {
	public:
		explicit Puzzles(const TowerLight& light) : m_light(light) {}
		void render(ska::Renderer& renderer) const override { m_light.puzzles(renderer); }
	private:
		const TowerLight& m_light;
	};
	Puzzles m_puzzles{ *this };
};
