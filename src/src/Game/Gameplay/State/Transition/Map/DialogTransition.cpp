#include "Game/__internalConfig/LoggerConfig.h"
#include "DialogTransition.h"
#include "../../../CustomEntityManager.h"
#include "../../../Data/Dialogs.h"
#include "Base/Task/Task.h"
#include <cstdlib>
#include "Core/Utils/TimeUtils.h"
#include "Core/Dev/DevConsole.h"

DialogTransition::DialogTransition(unsigned int, CustomEntityManager& em, CreatureGameEventDispatcher& ged, const ska::EntityId& trainerId, const std::string& message) :
	ska::Task([&](ska::Task&) {
		if (m_loadState == 0) {
			m_loadState++;
			// The dialog window of the game (as the messages of the scripts), closed by the player (action key)
			auto closed = m_closed;
			ShowDialog(m_eventDispatcher, m_message, 2, false, [closed](bool) { *closed = true; });
			m_shownAt = ska::TimeUtils::getTicks();
			return true;
		}
		// SAD_BATTLE_AUTOPLAY : nobody plays, the message is closed after a moment as if the action key was pressed ; again a moment later
		// while it is open (a press as the box opens is lost : the battle waited forever, tools/odds against the home of the peaks)
		static const auto autoplay = std::getenv("SAD_BATTLE_AUTOPLAY") != nullptr;
		if (autoplay && !*m_closed && ska::TimeUtils::getTicks() - m_shownAt >= AutoplayMessageDelay) {
			m_shownAt = ska::TimeUtils::getTicks();
			ska::DevConsole::get().press("Return", 2);
		}
		// Until the player closes the dialog
		return !*m_closed;
	}),
	m_loadState(0),
	m_trainerId(trainerId),
	m_message(message),
	m_entityManager(em),
	m_eventDispatcher(ged) {
}
