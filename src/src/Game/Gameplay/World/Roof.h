#pragma once
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include "Chunks/Panorama.h"

class CustomEntityManager;
class WorldState;

// The roof of a tower (the map <id>_9) : the land around it, down there (chunks::Panorama, begun as the player comes into the tower, drawn a
// little each update), drawn by Graphic/RoofView.
class Roof {
public:
	Roof(CustomEntityManager& entityManager, WorldState& worldState);
	void update(unsigned int ellapsedTime);

	// The player is on it
	bool there() const { return m_there; }
	// The view, once it is drawn (the pictures change with "version")
	const chunks::Panorama* view() const { return m_view != nullptr && m_view->ready() ? m_view.get() : nullptr; }
	const worldgen::RgbImage& picture() const { return m_picture; }
	int version() const { return m_version; }
	unsigned int time() const { return m_time; }
	const std::string& tower() const { return m_tower; }

private:
	CustomEntityManager& m_entityManager;
	WorldState& m_worldState;
	std::unique_ptr<chunks::Panorama> m_view;
	// The plan of its own : the one of the world forgets
	std::unique_ptr<worldgen::Infinite> m_plan;
	worldgen::RgbImage m_picture;
	std::string m_tower;
	int m_version = 0;
	bool m_there = false;
	unsigned int m_time = 0;
};
