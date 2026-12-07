#include "Game/__internalConfig/LoggerConfig.h"
#include "MapSounds.h"
#include <string>
#include "Base/IO/Assets.h"

namespace {
	// In the order of MapSound (Sounds/CREDITS.txt)
	const char* Files[] = { "map_run_step.wav", "map_run_step2.wav", "map_bump.wav", "map_jump.wav", "map_land.wav", "wild_wings.wav", "wild_rustle.wav", "wild_charge.wav" };
	static_assert(sizeof(Files) / sizeof(Files[0]) == static_cast<std::size_t>(MapSound::Count), "a file for each sound");
	// In the order of StepGround
	const char* Grounds[] = { "grass", "sand", "wood", "stone", "water", "snow" };
	static_assert(sizeof(Grounds) / sizeof(Grounds[0]) == static_cast<std::size_t>(StepGround::Count), "a file for each ground");
}

void MapSounds::play(MapSound sound, float gain) {
	if (!m_loaded) {
		m_loaded = true;
		for (std::size_t index = 0; index < m_sounds.size(); index++) {
			m_sounds[index] = std::make_unique<ska::SDLSound>(std::string{ "./Sounds/" } + Files[index]);
		}
		for (std::size_t index = 0; index < m_steps.size(); index++) {
			const auto file = std::string{ "./Sounds/step_" } + Grounds[index / 2] + (index % 2 == 0 ? ".wav" : "_2.wav");
			if (ska::Assets::exists(file)) {
				m_steps[index] = std::make_unique<ska::SDLSound>(file);
			}
		}
	}
	const auto index = static_cast<std::size_t>(sound);
	if (index < m_sounds.size() && m_sounds[index] != nullptr) {
		SLOG(ska::LogLevel::Debug) << "Sound " << Files[index];
		m_sounds[index]->play(gain);
	}
}

void MapSounds::step(const StepGround ground, const bool other, const float gain) {
	if (!m_loaded) {
		play(MapSound::Count);
	}
	const auto index = 2 * static_cast<std::size_t>(ground) + (other ? 1 : 0);
	if (index < m_steps.size() && m_steps[index] != nullptr) {
		SLOG(ska::LogLevel::Debug) << "Sound step_" << Grounds[index / 2] << (other ? "_2" : "");
		m_steps[index]->play(gain);
		return;
	}
	// (No step of this ground : the step of the run)
	play(other ? MapSound::RunStepOther : MapSound::RunStep, gain);
}
