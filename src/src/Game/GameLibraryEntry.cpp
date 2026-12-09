// Entry points of the game library ("libGame"), loaded and called by the ska launcher (ska_main).
#include "Graphic/Ui/Palette.h"
#include "Graphic/Ui/TextScale.h"
#include "Graphic/GUI/LargeText.h"
#include "Game/__internalConfig/LoggerConfig.h"
#include <memory>
#include "Core/GameApp.h"
#include "Core/Exceptions/GenericException.h"
#include "Core/Exceptions/TerminateProcessException.h"
#include "Graphic/SDLFont.h"
#include "GUI/GUI.h"
#include "Core/SDLAssets.h"
#include "Packs/Packs.h"
#include "Gameplay/World/Hooks/ScriptHooks.h"
#include "Scripting/ScriptVM.h"
#include "Service/ScriptNameBuilder.h"

#if defined(_WIN32)
#define SKA_GAME_EXPORT extern "C" __declspec(dllexport)
#else
#define SKA_GAME_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace {
	struct PacksTag {};

	std::unique_ptr<ska::GameApp>& Game() {
		static std::unique_ptr<ska::GameApp> game;
		return game;
	}
}

SKA_GAME_EXPORT void init() {
	// The files read through SDL where the platform needs it (the package of an Android app ; SKA_ASSETS=sdl), before any is read
	ska::UseSDLAssets();
	// The packs laid over the files (SAD_PACKS, packs.txt : the Kanto pack over the base), before any is read
	auto errors = std::vector<std::string>{};
	for (const auto& pack : packs::Use(errors)) {
		SLOG_STATIC(ska::LogLevel::Info, PacksTag) << "Pack : " << pack.id << (pack.root.empty() ? "" : " (" + pack.root + ")") << (pack.exclusive ? ", played alone" : "");
	}
	for (const auto& error : errors) {
		SLOG_STATIC(ska::LogLevel::Error, PacksTag) << "Pack : " << error;
	}
	// The hooks of the packs in the regions of the world (Data/World/regions) and the rules of the Etudes, run by skalang : their
	// standard library is the game's (next to the executable) from the start, not only once the script VM of a save is made (a world
	// is generated on the title screen ; the web page sends it to the world worker)
	ska::ScriptNameStandardLibraryPath() = ska::scripting::ScriptVM::DefaultStandardLibraryPath();
	worldgen::UseScriptHooks();
	// The game resources are in the game directory, not in the ska "resources" one
	ska::SDLFont::DEFAULT_FONT_FILE = "Fonts/FiraSans-Medium.ttf";
	// The titles, the notes (Ui::TextStyle::font)
	ska::SDLFont::FAMILIES = { "Fonts/GenBkBasB.ttf", "Fonts/GenBkBasBI.ttf" };
	ska::GUI::MENU_DEFAULT_THEME_PATH = "Menu/default_theme/";
	// The theme of the screens that draw themselves ; their texts bigger on a small screen
	ska::ui::setSources("./Data/Ui/theme.ini", ska::GUI::MENU_DEFAULT_THEME_PATH);
	ska::ui::setTextSize(Ui::TextSize);
	Game() = ska::GameApp::instantiate();
}

SKA_GAME_EXPORT int run() {
	auto& game = Game();
	if (game == nullptr) {
		return -1;
	}
	auto result = 0;
	try {
		game->run();
	} catch (ska::TerminateProcessException& tpe) {
		result = game->onTerminate(tpe);
	} catch (ska::GenericException& e) {
		result = game->onException(e);
	}
	game = nullptr;
	return result;
}
