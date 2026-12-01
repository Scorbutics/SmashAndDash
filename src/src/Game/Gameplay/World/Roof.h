#pragma once
#include <algorithm>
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
	// The moments of the intro of its master (ms from its start ; Graphic/RoofIntro)
	struct Intro {
		static constexpr float Strokes = 1500.F, Stroke = 620.F, Threads = 4700.F, Shadow = 6600.F, Flash = 9300.F, Name = 10100.F, End = 13600.F;
	};
	// It starts ; "moment" : frozen there (the tools of the agents), less than 0 : no more
	void startIntro() { m_intro = 0.F; m_frozen = false; }
	void freezeIntro(float moment) { m_intro = moment; m_frozen = moment >= 0.F; }
	void skipIntro() { m_intro = -1.F; m_frozen = false; }
	// Where it is, less than 0 : none
	float intro() const { return m_there ? m_intro : -1.F; }
	// The wind, 1 : as the storm makes it .. 0 : none ; how far it blew (ms)
	float wind() const { return intro() < 0.F ? 1.F : std::max(0.F, 1.F - intro() / 1200.F); }
	float blown() const { return m_blown; }
	// The clock of what moves by itself, set (the tools : a bolt at will)
	void setTime(unsigned int time) { m_time = time; }
	// The light of a strike (0 .. 1), of the flash of the intro
	float lit() const;
	// How dark the storm makes it (0 .. 1), how far is seen (pixels)
	float gloom() const;
	float sight() const { return 900.F - 260.F * (gloom() - 0.55F) / 0.45F; }
	static constexpr unsigned int Strike = 3400U, Light = 380U;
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

	float m_intro = -1.F;
	bool m_frozen = false;
	float m_blown = 0.F;
	float m_gaze = 0.F;
	// The towers around, read now and then (blocks)
	std::vector<std::pair<int, int>> m_towers;
	unsigned int m_age = 5000;
	int m_version = 0;
	bool m_there = false;
	unsigned int m_time = 0;
};
