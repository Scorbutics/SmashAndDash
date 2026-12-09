#pragma once
#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "Core/ECS/ECSDefines.h"
#include "Chunks/LandView.h"
#include "Chunks/RoofBolts.h"
#include "Sizes.h"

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
	bool storm() const { return m_there && !m_calm; }
	void setCalm(bool calm) { m_calm = calm; }
	// The two first acts of the fight of its master (chunks::RoofBolts), what they cost : Levels/roof.miniska
	const chunks::RoofBolts& bolts() const { return m_bolts; }
	void act(int act, unsigned int seed) { m_bolts.begin(static_cast<chunks::RoofBolts::Act>(act), seed); }
	bool plant(int socket) { return m_bolts.plant(socket); }
	// The storm bursts : the colours rush back over the land, seen from above (ms, less than 0 : no). The land before
	void burst();
	float bursting() const { return m_there ? m_burst : -1.F; }
	static constexpr float BurstEnd = 6500.F;
	const worldgen::RgbImage& before() const { return m_before; }
	// The middle of its floor (pixels of its map)
	static constexpr float MiddleX = 8.5F * units::BlockLength, MiddleY = 5.5F * units::BlockLength;
	// The view, once it is drawn (the picture changes with "version")
	const worldgen::RgbImage& picture() const { return m_picture; }
	int version() const { return m_version; }
	unsigned int time() const { return m_time; }
	// The moments of the intro of its master (ms from its start ; Graphic/RoofIntro)
	struct Intro {
		static constexpr float Strokes = 1500.F, Stroke = 620.F, Threads = 4700.F, Shadow = 6600.F, Flash = 9300.F, Name = 10100.F, End = 13600.F;
	};
	// It starts ; "moment" : frozen there (the tools of the agents), less than 0 : no more
	// (From its flash : it was already seen)
	void startIntro(bool whole);
	// Its master (the species the scripts name : Levels/roof.miniska, Data/Roster/roles.miniska StormLegend ; 0 : none told)
	void setMaster(int species) { m_master = species; }
	int master() const { return m_master; }
	void freezeIntro(float moment) { m_intro = moment; m_frozen = moment >= 0.F; }
	void skipIntro();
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
	float murk() const;
	float sight() const { return 900.F - 260.F * (murk() - 0.55F) / 0.45F; }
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

	chunks::RoofBolts m_bolts;
	bool m_calm = false;
	float m_burst = -1.F;
	worldgen::RgbImage m_before;
	// Where its tower stands
	std::pair<int, int> m_foot;
	std::optional<ska::EntityId> m_held;
	float m_intro = -1.F;
	int m_master = 0;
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
