#pragma once
#include "Core/Data/Events/ExtensibleGameEventDispatcher.h"
#include "./Fight/StatisticsChangeEvent.h"
#include "./Fight/BattleEvent.h"
#include "./Data/SettingsChangeEvent.h"
#include "./Data/DialogEvent.h"
#include "Data/MapEvent.h"
#include "Data/InterfaceEvent.h"
#include "Data/InventoryEvent.h"


using CreatureGameEventDispatcher = ska::ExtensibleGameEventDispatcher<BattleEvent, StatisticsChangeEvent, SettingsChangeEvent, MapEvent, DialogEvent, InterfaceEvent, InventoryEvent>;

