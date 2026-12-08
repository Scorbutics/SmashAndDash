#pragma once
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "../CreatureGameEventDispatcher.h"

class WorldState;
class Bag;

// Uses an item of the bag on a chromis of the team (index) : a healing item gives hit points (Data/Items/items.miniska).
// false (the item is kept) when it has no effect : no such item in the bag, not a healing item, the chromis is not hurt.
bool UseItem(WorldState& worldState, Bag& bag, int item, int teamIndex);

// Item shortcuts on the map : the keys of "use object 1" to "use object 6" use the item at this place in the bag
// on the first chromis of the team it heals. A message tells what happened.
class ItemShortcuts : public ska::SubObserver<ska::InputKeyEvent> {
public:
	ItemShortcuts(CreatureGameEventDispatcher& ged, WorldState& worldState);
	~ItemShortcuts() override = default;

private:
	bool onKeyInputEvent(ska::InputKeyEvent& event);
	void message(const std::string& text);

	CreatureGameEventDispatcher& m_ged;
	WorldState& m_worldState;
};
