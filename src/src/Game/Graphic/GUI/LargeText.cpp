#include "LargeText.h"
#include <cstdlib>
#include <string>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>

EM_JS(int, sadUpright, (), { return window.sadUpright ? 1 : 0; });
EM_JS(void, sadPad, (int pad), { if (window.sadPad) window.sadPad(pad); });
EM_JS(int, sadPadOver, (), { return window.matchMedia && window.matchMedia("(pointer: coarse)").matches && !window.sadUpright ? 1 : 0; });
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

void Ui::TellPad(Pad pad) {
#ifdef __EMSCRIPTEN__
	sadPad(static_cast<int>(pad));
#else
	static_cast<void>(pad);
#endif
}

bool Ui::PadOverPicture() {
	static const auto asked = []() {
		const auto* env = std::getenv("SAD_PAD_OVER");
		return env != nullptr && std::string{ env } != "0";
	}();
#ifdef __EMSCRIPTEN__
	return asked || sadPadOver() != 0;
#else
	return asked;
#endif
}
