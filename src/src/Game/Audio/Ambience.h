#pragma once
#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "Audio/SoundLoop.h"
#include "AmbienceRules.h"

class WorldState;

// The sounds of the places, played for ever under the music (Sounds/Ambient/<name>.ogg : tools/assets/sfx.py ; the engine's
// SoundLoop) : the wind outdoors (stronger in the winter, on the peaks, in the Beyond), the birds of the spring and the summer,
// the insects of the summer and the autumn, the waves near the water, the rain of a storm near, the fire of a lit brazier near,
// the air of a cave in its dungeons. What is heard is asked twice a second ; each fades in and out (SCRIPTING.md "The music")
class Ambience {
public:
	explicit Ambience(WorldState& worldState);
	void refresh(unsigned int ellapsedTime);

	using Around = ambience::Around;

private:
	Around look();

	WorldState& m_worldState;
	std::array<std::unique_ptr<ska::SoundLoop>, ambience::Count> m_loops;
	unsigned int m_age = 0;
	unsigned int m_firesAge = 0;
	// Since the music of the place changed outdoors (ms)
	unsigned int m_musicAge = 1000000;
	std::vector<std::pair<float, float>> m_fires;
};
