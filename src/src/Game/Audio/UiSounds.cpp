#include "Game/__internalConfig/LoggerConfig.h"
#include "UiSounds.h"
#include "MapSounds.h"
#include <array>
#include <memory>
#include <string>
#include "Audio/SDLSound.h"
#include "Base/IO/Assets.h"

namespace {
	// In the order of UiSound (the focus and the choice : the clash's)
	const char* Files[] = { "clash_cursor.wav", "clash_select.wav", "ui_back.wav", "ui_tab.wav", "ui_open.wav", "ui_page.wav", "ui_refuse.wav" };
	static_assert(sizeof(Files) / sizeof(Files[0]) == static_cast<std::size_t>(UiSound::Count), "a file for each sound");
}

void UiSounds::play(const UiSound sound, const float gain) {
	static auto loaded = false;
	static auto sounds = std::array<std::unique_ptr<ska::SDLSound>, static_cast<std::size_t>(UiSound::Count)>{};
	if (!loaded) {
		loaded = true;
		for (auto index = std::size_t{ 0 }; index < sounds.size(); index++) {
			const auto file = std::string{ "./Sounds/" } + Files[index];
			if (ska::Assets::exists(file)) {
				sounds[index] = std::make_unique<ska::SDLSound>(file);
			}
		}
	}
	const auto index = static_cast<std::size_t>(sound);
	if (index < sounds.size() && sounds[index] != nullptr) {
		SLOG_STATIC(ska::LogLevel::Debug, MapSounds) << "Sound " << Files[index];
		sounds[index]->play(gain);
	}
}
