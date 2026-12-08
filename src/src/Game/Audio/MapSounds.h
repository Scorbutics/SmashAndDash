#pragma once
#include <array>
#include <memory>
#include "Audio/SDLSound.h"

// The sounds of the player on the map (Sounds/map_*.wav, step_*.wav : tools/assets/audio.py, sfx.py), played over the music : its
// steps (the walk and the run, by what the feet are on), the bump of a wall it pushes against, its jumps (the jump key, a ledge)
// and their landing ; the wild chromis : wings (one flies in), a rustle (one comes out of its hideout), the sting of one that charges
enum class MapSound { RunStep, RunStepOther, Bump, Jump, Land, WildWings, WildRustle, WildCharge, Count };

// What the feet are on (the steps : step_<ground>.wav, step_<ground>_2.wav)
enum class StepGround { Grass, Sand, Wood, Stone, Water, Snow, Count };

class MapSounds {
public:
	// "gain" : its volume (0 .. 1), times the volume of the sounds. The files are read at the first sound
	void play(MapSound sound, float gain = 1.F);
	// A step, one foot then the other ("other")
	void step(StepGround ground, bool other, float gain);

private:
	bool m_loaded = false;
	std::array<std::unique_ptr<ska::SDLSound>, static_cast<std::size_t>(MapSound::Count)> m_sounds;
	std::array<std::unique_ptr<ska::SDLSound>, 2 * static_cast<std::size_t>(StepGround::Count)> m_steps;
};
