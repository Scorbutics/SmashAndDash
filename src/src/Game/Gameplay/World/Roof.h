#pragma once
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "Chunks/LandView.h"

class CustomEntityManager;
class WorldState;

// The roof of a tower (the map <id>_9) : the land around it, down there (chunks::LandView, begun as the player comes into the tower, drawn a
// little each update), drawn by Graphic/RoofView.
class Roof {
public:
	Roof(CustomEntityManager& entityManager, WorldState& worldState);
	void update(unsigned int ellapsedTime);

	// The player is on it
	bool there() const { return m_there; }
	// The storm is over it
	bool storm() const { return m_there; }
	// The middle of its floor (pixels of its map)
	static constexpr float MiddleX = 8.5F * 48.F, MiddleY = 5.5F * 48.F;
	// The view, once it is drawn (the picture changes with "version")
	const worldgen::RgbImage& picture() const { return m_picture; }
	int version() const { return m_version; }
	unsigned int time() const { return m_time; }
	// Near a tower, outside : 0 far .. 1 before its gate. The camera goes back and looks up
	float gaze() const { return m_gaze; }
	// How far it looks up (pixels of the world), how much it goes back
	static constexpr float LookUp = 400.F, GoBack = 0.47F;
	const std::string& tower() const { return m_tower; }

private:
	CustomEntityManager& m_entityManager;
	WorldState& m_worldState;
	std::unique_ptr<chunks::LandView> m_view;
	// The season of the land (known outdoors)
	int m_season = 1;
	worldgen::RgbImage m_picture;
	std::string m_tower;
	void look(unsigned int ellapsedTime);

	float m_gaze = 0.F;
	// The towers around, read now and then (blocks)
	std::vector<std::pair<int, int>> m_towers;
	unsigned int m_age = 5000;
	int m_version = 0;
	bool m_there = false;
	unsigned int m_time = 0;
};
