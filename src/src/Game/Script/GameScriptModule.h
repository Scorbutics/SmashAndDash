#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "Audio/SDLSound.h"
#include <memory>
#include <string>
#include "BytecodeInterpreter/BytecodeScript.h"
#include "BytecodeInterpreter/Value/BytecodeInterpreterTypes.h"
#include "std/module.h"
#include "Runtime/Service/BridgeBuilder.h"
#include "BytecodeInterpreter/BytecodeInterpreter.h"

#include "../Gameplay/CreatureGameEventDispatcher.h"

class CustomEntityManager;
class WorldState;

namespace ska {
	namespace scripting {
		class ScriptVM;
	}
}

// Game functions for the scripts, by domain (ex : Character = import "bind:game.character", see the "game.<domain>" script
// templates)
class WildCreatures;

class GameScriptModule : public ska::lang::Module<ska::bytecode::Interpreter> {
protected:
	GameScriptModule(ska::scripting::ScriptVM& vm, const std::string& name);
	~GameScriptModule() override = default;
	ska::BridgeBuilder<ska::bytecode::Interpreter> m_builder;
};

// Dialogs with the player : GameDialog = import "bind:game.dialog"
class DialogScriptModule : public GameScriptModule {
public:
	DialogScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// Characters (entities) : movements, look, position : Character = import "bind:game.character"
class CharacterScriptModule : public GameScriptModule {
public:
	CharacterScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// Maps : teleportation, blocks, map effects : Map = import "bind:game.map"
class MapScriptModule : public GameScriptModule {
public:
	MapScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// Chromis team of the player : Party = import "bind:game.party"
class PartyScriptModule : public GameScriptModule {
public:
	PartyScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// Game interface : Interface = import "bind:game.interface"
class InterfaceScriptModule : public GameScriptModule {
public:
	InterfaceScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// Battles : Battle = import "bind:game.battle"
class BattleScriptModule : public GameScriptModule {
public:
	BattleScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
	~BattleScriptModule() override;
private:
	// The wild chromis on the map (Battle.wild)
	std::unique_ptr<WildCreatures> m_wild;
};

// Saving the game : Save = import "bind:game.save"
class SaveScriptModule : public GameScriptModule {
public:
	SaveScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// Bag of the player (items, money) : Bag = import "bind:game.inventory"
class InventoryScriptModule : public GameScriptModule {
public:
	InventoryScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// The player walked by the tools (Gameplay/Dev/Walker.h) : Walker = import "bind:game.walker"
class WalkerScriptModule : public GameScriptModule {
public:
	WalkerScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// The Carnet of the trainer (Data/Carnet.h) : Carnet = import "bind:game.carnet"
class CarnetScriptModule : public GameScriptModule {
public:
	CarnetScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);
};

// The screens laid out by the scripts (Data/ScreenModel.h) : Screen = import "bind:game.screen"
class ScreenScriptModule : public GameScriptModule {
public:
	ScreenScriptModule(ska::scripting::ScriptVM& vm, WorldState& worldState);
};

// The team and the PC, for a screen (Data/Storage.h) : Storage = import "bind:game.storage"
class StorageScriptModule : public GameScriptModule {
public:
	StorageScriptModule(ska::scripting::ScriptVM& vm, WorldState& worldState);
};

// The settings of the player (volumes, weather, fog) : Settings = import "bind:game.settings"
class SettingsScriptModule : public GameScriptModule {
public:
	SettingsScriptModule(ska::scripting::ScriptVM& vm, WorldState& worldState);
};

// The turns as in the classic battles (Data/Battle/turn.miniska) : Clash = import "bind:game.clash"
class ClashScriptModule : public GameScriptModule {
public:
	ClashScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, WorldState& worldState);
};

// The sounds, the jingles and the musics played by the scripts (Audio/Musics.h ; SCRIPTING.md "The music") : Audio = import "bind:game.audio"
class AudioScriptModule : public GameScriptModule {
public:
	AudioScriptModule(ska::scripting::ScriptVM& vm, CreatureGameEventDispatcher& ged, WorldState& worldState);

private:
	// The sounds played, kept loaded (Sounds/<name>.wav or .ogg)
	std::unordered_map<std::string, std::unique_ptr<ska::SDLSound>> m_sounds;
};

// All the game functions given to the scripts.
// "worldState" : current map (world, physics space), when the functions are called
struct GameScriptModules {
	GameScriptModules(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState);

	DialogScriptModule dialog;
	CharacterScriptModule character;
	MapScriptModule map;
	PartyScriptModule party;
	InterfaceScriptModule interface;
	BattleScriptModule battle;
	SaveScriptModule save;
	InventoryScriptModule inventory;
	CarnetScriptModule carnet;
	WalkerScriptModule walker;
	ScreenScriptModule screen;
	StorageScriptModule storage;
	SettingsScriptModule settings;
	ClashScriptModule clash;
	AudioScriptModule audio;
};
