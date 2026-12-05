#pragma once
#include "Graphic/Ui/Canvas.h"
#include "Theme.h"
#include "../../Gameplay/Data/ScreenModel.h"

// The drawing of the screens (the engine's ska::ui : Canvas, Layer, ChoiceList), under the names of the game : the title, the
// battle, the screens of the scripts (ScriptScreen), the dialogs (DialogBox) and the debug panel (DebugPanel) : the game uses
// no ska_gui window. A text is bigger on a small screen (LargeText : given to the engine, GameLibraryEntry)
namespace Ui {
	using namespace ska::ui;
}
