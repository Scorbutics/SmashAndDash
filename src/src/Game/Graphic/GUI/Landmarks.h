#pragma once
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "Canvas.h"
#include "Graphic/Texture.h"

namespace ska {
	class DrawableContainer;
}
class WorldState;

// The landmarks of the outdoors (the tree of a dungeon : the files <world>/<id>.landmark, "x y" in blocks, written by
// World/Dungeon/DungeonFiles with its region) : drawn big, sorted with the world (its foot on its block), and seen from afar :
// on the edge of the screen, a leaf of light its way, its distance ; until its dungeon is over (the variable <id>_done)
class Landmarks {
public:
	explicit Landmarks(WorldState& worldState);
	Landmarks(const Landmarks&) = delete;
	Landmarks& operator=(const Landmarks&) = delete;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

	// Seen this far (blocks) ; the files read this often (ms)
	static constexpr int Sight = 140;
	static constexpr unsigned int Delay = 3000;

private:
	struct Landmark {
		std::string id;
		int x = 0;
		int y = 0;
		bool over = false;
		// The strokes of its faction (the variable traits_<faction> : Levels/etude.miniska) : unfinished below 2, drawn as
		// Menu/landmarks/<kind>_<strokes>.png when there is one
		int strokes = 2;
		// The white tower (Levels/white.miniska : the variables <id>_blanche, <id>_grattee) : its sketch until its crown is scraped
		bool sketch = false;
		// A kind of a pack (the third word of its .landmark : Data/Dungeons/<theme>.ini) : its pictures Menu/landmarks/<theme>*.png
		std::string theme;
	};
	void renderTree(Ui::Canvas& canvas) const;
	// What lies on the ground around it (Menu/landmarks/<kind>_ground.png, when there is one)
	void renderGround(Ui::Canvas& canvas) const;
	const ska::Texture* picture(const std::string& name) const;
	void renderBeacon(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	// The picture of each kind of dungeon (Menu/landmarks/<kind>.png : w_<kind>_<rx>_<ry>)
	mutable std::map<std::string, ska::Texture> m_pictures;
	Ui::Layer m_groundLayer;
	Ui::Layer m_treeLayer;
	Ui::Layer m_beaconLayer;
	std::vector<Landmark> m_all;
	std::string m_world;
	// The one on the screen, the nearest one out of it
	std::optional<Landmark> m_near;
	std::optional<Landmark> m_far;
	unsigned int m_age = Delay;
	unsigned int m_time = 0;
};
