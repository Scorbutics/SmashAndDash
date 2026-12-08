#pragma once
#include <functional>
#include <string>
#include "../CreatureGameEventDispatcher.h"

// A message on the screen (the dialog box of the game), "lines" high, closed by the player (action key). A "¤" in the text
// is a line break. A question : validated (Return) or refused (Backspace). "onClose" : its answer, once closed
void ShowDialog(CreatureGameEventDispatcher& ged, std::string text, int lines, bool question = false, std::function<void(bool)> onClose = {}, bool high = false);
