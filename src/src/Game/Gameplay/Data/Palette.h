#pragma once
#include "Graphic/Ui/Palette.h"
#include "ScreenModel.h"

// The theme of the interface (Data/Ui/theme.ini : the engine reads it), under the names of the game
namespace Ui {
	inline const ska::ui::Palette& GamePalette() { return ska::ui::palette(); }
}
