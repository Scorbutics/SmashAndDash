#include <limits>
#include "Game/__internalConfig/LoggerConfig.h"
#include "Dialogs.h"
#include "Base/Values/Strings/StringUtils.h"
#include "DialogEvent.h"

void ShowDialog(CreatureGameEventDispatcher& ged, std::string text, const int lines, const bool question, std::function<void(bool)> onClose, const bool high) {
	// Each dialog has its own window (the previous one can still be scrolling out)
	static auto number = 0u;
	ska::StringUtils::replaceAll(text, "¤", "\n");
	auto dialog = DialogEvent{ text, "dialog" + std::to_string(number++), ska::Rectangle{ 0, high ? 0 : std::numeric_limits<int>::max(), -1, lines * 48 }, true };
	dialog.question = question;
	dialog.onClose = std::move(onClose);
	ged.ska::Observable<DialogEvent>::notifyObservers(dialog);
}
