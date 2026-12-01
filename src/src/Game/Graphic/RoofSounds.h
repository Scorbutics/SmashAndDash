#pragma once
#include <map>
#include <memory>
#include <string>
#include "Audio/SDLSound.h"

class WorldState;

// What is heard on the roof of a tower : the moments of the intro of its master, the bolts, the burst (Roof)
class RoofSounds {
public:
	explicit RoofSounds(WorldState& worldState);
	void refresh();

private:
	void play(const std::string& name, float gain);

	WorldState& m_worldState;
	std::map<std::string, std::unique_ptr<ska::SDLSound>> m_sounds;
	float m_intro = -1.F, m_burst = -1.F;
	int m_target = -1;
	bool m_planted = false, m_lit = false;
};
