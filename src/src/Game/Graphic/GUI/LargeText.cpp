#include "LargeText.h"
#include <cstdlib>
#include <string>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>

EM_JS(int, sadUpright, (), { return window.sadUpright ? 1 : 0; });
EM_JS(void, sadMenu, (int open), { document.body.classList.toggle("menu", open !== 0); });
#endif

bool Ui::LargeText() {
	static const auto asked = []() {
		const auto* env = std::getenv("SAD_LARGE_TEXT");
		return env != nullptr && std::string{ env } != "0";
	}();
#ifdef __EMSCRIPTEN__
	return asked || sadUpright() != 0;
#else
	return asked;
#endif
}

unsigned int Ui::TextSize(unsigned int size) {
	if (!LargeText() || size >= 34) {
		return size;
	}
	return size >= 24 ? size + 4 : size + (size * 3 + 9) / 10;
}

void Ui::TellMenu(bool open) {
#ifdef __EMSCRIPTEN__
	sadMenu(open ? 1 : 0);
#else
	static_cast<void>(open);
#endif
}
