#include "Game/__internalConfig/LoggerConfig.h"
#include "Sfx.h"
#include "MapSounds.h"
#include <memory>
#include <unordered_map>
#include "Audio/SDLSound.h"
#include "Base/IO/Assets.h"

void Sfx::play(const std::string& name, const float gain) {
	static auto sounds = std::unordered_map<std::string, std::unique_ptr<ska::SDLSound>>{};
	auto found = sounds.find(name);
	if (found == sounds.end()) {
		auto file = "./Sounds/" + name + ".wav";
		if (!ska::Assets::exists(file)) {
			file = "./Sounds/" + name + ".ogg";
		}
		found = sounds.emplace(name, ska::Assets::exists(file) ? std::make_unique<ska::SDLSound>(file) : nullptr).first;
	}
	if (found->second != nullptr) {
		SLOG_STATIC(ska::LogLevel::Debug, MapSounds) << "Sound " << name;
		found->second->play(gain);
	}
}
