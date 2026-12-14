#include "Audio/Music.h"
#include "Core/Data/Events/SoundEvent.h"
#include "Game/Gameplay/World/Chunks/ChunkGrid.h"
#include "Game/Gameplay/Mobs/Grade.h"
#include "Game/Gameplay/World/Generation/InfiniteFiles.h"
#include "Game/Gameplay/World/Borders/Borders.h"
#include "Game/Gameplay/World/Dungeon/Layout.h"
#include "Game/__internalConfig/LoggerConfig.h"
#include "GameScriptModule.h"
#include "Game/Packs/Packs.h"
#include "../Audio/Sfx.h"
#include "Scripting/Values.h"
#include "../Gameplay/Dev/Walker.h"
#include "Core/Dev/DevConsole.h"
#include "../Gameplay/World/ChunkOwnedComponent.h"
#include "../Gameplay/World/Angler.h"
#include <limits>
#include <algorithm>
#include <fstream>
#include "Base/Values/Strings/StringUtils.h"
#include "Game/Gameplay/Data/Dialogs.h"
#include <optional>
#include "Scripting/ScriptVM.h"
#include "Scripting/EntityHandles.h"
#include "Base/IO/Readers/IniReader.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Physic/MovementComponent.h"
#include "Core/ECS/Basics/Physic/CollidableComponent.h"
#include "Core/ECS/Basics/Physic/ForceComponent.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Core/ECS/Basics/Graphic/DeleterComponent.h"
#include "Core/ECS/Basics/Script/ScriptSleepComponent.h"
#include "Core/Utils/PhysicUtils.h"
#include "Core/Utils/SpritePath.h"
#include "../Graphic/CharsetSheet.h"
#include "Core/Utils/SkaConstants.h"
#include "Graphic/GraphicComponent.h"
#include "AI/IADefinedMovementComponent.h"
#include "AI/IAFollowComponent.h"
#include "Core/ECS/Basics/Input/InputComponent.h"
#include "../Gameplay/Control/MovementModeComponent.h"
#include "../Gameplay/Control/GridMovementComponent.h"
#include "../Gameplay/Control/GridMovementSystem.h"
#include "Physic/Body.h"
#include "Physic/Vect.h"
#include <cstdlib>
#include "../Gameplay/Mobs/System/MobSpawningSystem.h"
#include "../Gameplay/Fight/FighterComponent.h"
#include "../Gameplay/Control/CharacterMarkComponent.h"
#include "../Gameplay/Fight/FightComponent.h"
#include "../Gameplay/Fight/Moveset.h"
#include "../Gameplay/Fight/SkillFactory.h"
#include "Core/Utils/TimeUtils.h"
#include "Core/Dev/DevConsole.h"
#include "../Gameplay/Data/SavegameManager.h"
#include "World/TileWorld.h"
#include "World/CollisionProfile.h"
#include "Physic/Space.h"
#include "../Gameplay/CustomEntityManager.h"
#include "../Gameplay/Data/MapEvent.h"
#include "../Gameplay/Data/DialogEvent.h"
#include "../Gameplay/World/WorldState.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/Charge.h"
#include "../Gameplay/Fight/FightComponent.h"
#include "../Gameplay/Fight/BattleRules.h"
#include "../Gameplay/Data/Team.h"
#include "../Gameplay/World/Storm.h"
#include "../Gameplay/Mobs/System/TrapSystem.h"
#include "../Gameplay/World/Haunt.h"
#include "../Gameplay/Data/Storage.h"
#include "../Gameplay/Data/Palette.h"
#include "../Gameplay/Data/ScreenModel.h"
#include "../Graphic/GUI/LargeText.h"
#include "../Gameplay/Data/Settings.h"
#include "../Graphic/GUI/Canvas.h"
#include <cmath>
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/Data/Bag.h"
#include "../Gameplay/Data/ItemUse.h"
#include "ScriptConstants.h"
#include "../Gameplay/Fight/System/FightStartSystem.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include "Game/Gameplay/Fight/BattleStage.h"
#include "../Gameplay/World/Sizes.h"
#include "../Gameplay/World/WildSpawner.h"
#include "Base/IO/Assets.h"
#include "Game/Gameplay/Data/Tomes.h"
#include "Game/Gameplay/Data/Restart.h"

using ska::scripting::Bind;
using ska::scripting::ToInt;
using ska::scripting::ToString;

namespace {
	// The sprite of a gap of bare paper : nothing drawn (Sprites/Charsets/pnj921 ; the shader draws the paper : PaperLook)
	constexpr int PaperGapSprite = -921;
}

namespace {
	// Entity of a script entity handle (an error when the entity was removed)
	ska::EntityId Entity(const ska::scripting::EntityHandles& handles, ska::EntityManager& entityManager, const ska::NodeValue& value) {
		const auto entity = handles.entity(value.nodeval<ska::Integer>());
		if (!entityManager.hasComponent<ska::PositionComponent>(entity)) {
			throw std::runtime_error("the entity " + std::to_string(value.nodeval<ska::Integer>()) + " has no position");
		}
		return entity;
	}

	template <class Component>
	Component& Require(ska::EntityManager& entityManager, ska::EntityId entity, const char* action) {
		if (!entityManager.hasComponent<Component>(entity)) {
			throw std::runtime_error("the entity " + std::to_string(entity) + " cannot " + action);
		}
		return entityManager.getComponent<Component>(entity);
	}

	ska::Point<float> CenterPosition(ska::EntityManager& entityManager, ska::EntityId entity) {
		return ska::PositionComponent::getCenterPosition(entityManager.getComponent<ska::PositionComponent>(entity),
			Require<ska::HitboxComponent>(entityManager, entity, "be located (no hitbox)"));
	}

	// The mass of an anchored character (Character.anchor) : the others (about 1) do not push it

	// Speed of the "run" movement mode, compared to the walk
	constexpr auto RunFactor = 1.8F;

	// Sets the position of an entity (in pixels) : the position of its physics body, when it has one
	void Place(ska::EntityManager& entityManager, ska::cp::Space& space, ska::EntityId entity, ska::Point<float> position) {
		auto& pc = entityManager.getComponent<ska::PositionComponent>(entity);
		pc.x = static_cast<ska::Integer>(position.x);
		pc.y = static_cast<ska::Integer>(position.y);
		if (entityManager.hasComponent<ska::cp::HitboxComponent>(entity)) {
			const auto& hitbox = entityManager.getComponent<ska::cp::HitboxComponent>(entity);
			space.getBody(hitbox.bodyIndex).setPosition(ska::cp::Vect{ position.x, position.y });
			if (hitbox.controlBodyIndex != hitbox.bodyIndex) {
				space.getBody(hitbox.controlBodyIndex).setPosition(ska::cp::Vect{ position.x, position.y });
			}
		}
	}

}

GameScriptModule::GameScriptModule(ska::scripting::ScriptVM& vm, const std::string& name) :
	ska::lang::Module<ska::bytecode::Interpreter> { vm.modules(), "game." + name, "std:game." + name },
	m_builder(ska::BridgeBuilder<ska::bytecode::Interpreter> { m_bridge }) {
}

DialogScriptModule::DialogScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "dialog") {
	(void) entityManager;

	Bind(m_builder, "open", [&worldState]() {
		return ska::NodeValue{ worldState.dialogOpen() || worldState.prompt().active };
	});
	// Nobody answers in a battle the AI plays (SAD_BATTLE_AUTOPLAY, ex : "forget a move ?") : no
	const auto unattended = [&worldState]() {
		static const auto autoplay = std::getenv("SAD_BATTLE_AUTOPLAY") != nullptr;
		return autoplay && worldState.battleStage() != nullptr;
	};
	Bind(m_builder, "select", [&vm, &worldState, unattended](const std::string& question, const ska::NodeValue& choices) {
		if (unattended()) {
			return ska::NodeValue{ -ska::Integer{ 1 } };
		}
		auto& prompt = worldState.prompt();
		prompt = ChoicePrompt{};
		prompt.active = true;
		prompt.question = question;
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Prompt : \"" << prompt.question << "\"";
		for (const auto& choice : *choices.nodeval<ska::NodeValueArray>()) {
			prompt.choices.push_back(ToString(choice));
		}
		auto* asked = &prompt;
		vm.suspendUntil([asked]() { return asked->answer.has_value(); }, [asked]() {
			const auto answer = asked->answer.value_or(-1);
			*asked = ChoicePrompt{};
			return ska::NodeValue{ static_cast<ska::Integer>(answer) };
		});
		return ska::NodeValue{};
	});

	Bind(m_builder, "message", [&vm, &ged](const std::string& text) {
		auto closed = std::make_shared<bool>(false);
		ShowDialog(ged, text, 4, false, [closed](bool) { *closed = true; });
		vm.suspendUntil([closed]() { return *closed; });
		return ska::NodeValue{};
	});

	Bind(m_builder, "choice", [&vm, &ged, unattended](const std::string& question) {
		if (unattended()) {
			return ska::NodeValue{ false };
		}
		auto answer = std::make_shared<std::optional<bool>>();
		ShowDialog(ged, question, 4, true, [answer](bool validated) { *answer = validated; });
		vm.suspendUntil([answer]() { return answer->has_value(); }, [answer]() { return ska::NodeValue{ answer->value_or(false) }; });
		return ska::NodeValue{};
	});

	Bind(m_builder, "cinematic", [&vm, &ged](const ska::NodeValue&, const std::string& text) {
		// The animation of the cinematic is not played (no cinematic in this version of the game) : only its text is shown
		auto closed = std::make_shared<bool>(false);
		ShowDialog(ged, text, 4, false, [closed](bool) { *closed = true; });
		vm.suspendUntil([closed]() { return *closed; });
		return ska::NodeValue{};
	});

	m_builder.generate();
}

CharacterScriptModule::CharacterScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "character") {
	(void) ged;
	const auto& handles = worldState.getEntityHandles();

	Bind(m_builder, "move", [&vm, &entityManager, &handles](const ska::NodeValue& entityHandle, int direction, int distanceValue, bool ghost) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		const auto distance = static_cast<float>(distanceValue);

		auto& movement = Require<ska::MovementComponent>(entityManager, entity, "move");
		movement.vx = 0;
		movement.vy = 0;
		movement.ax = 0;
		movement.ay = 0;
		auto& collidable = Require<ska::CollidableComponent>(entityManager, entity, "move (not collidable)");
		const auto wasGhost = collidable.ghost;
		collidable.ghost = ghost;

		auto definedMovement = ska::IADefinedMovementComponent{};
		definedMovement.origin = CenterPosition(entityManager, entity);
		// An entity blocked by another one (not a world collision) gives up after a while : 500 ms per block, at least 1 s
		definedMovement.delay = 1000 + static_cast<unsigned int>(distance / units::BlockLength * 500.F);
		const auto force = ska::PhysicUtils::getMovement(direction, distance);
		definedMovement.directions.push_back(ska::Point<int>::cartesian(static_cast<int>(force.power), force.angle));
		auto done = std::make_shared<bool>(false);
		definedMovement.finished = [done]() { *done = true; };
		entityManager.addComponent<ska::IADefinedMovementComponent>(entity, std::move(definedMovement));

		// The script goes on once the movement is done (or when the movement was removed otherwise : entity removed...)
		vm.suspendUntil([&entityManager, entity, wasGhost, done]() {
			if (!*done && entityManager.hasComponent<ska::IADefinedMovementComponent>(entity)) {
				return false;
			}
			if (entityManager.hasComponent<ska::CollidableComponent>(entity)) {
				entityManager.getComponent<ska::CollidableComponent>(entity).ghost = wasGhost;
			}
			return true;
		});
		return ska::NodeValue{};
	});

	Bind(m_builder, "step", [&vm, &entityManager, &handles](const ska::NodeValue& entityHandle, int direction, int blocks) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		if (direction < 0 || direction > 3) {
			throw std::runtime_error("Character.step : the direction " + std::to_string(direction) + " is not 0 (down), 1 (right), 2 (up) or 3 (left)");
		}
		if (blocks < 0) {
			throw std::runtime_error("Character.step : a negative number of blocks (" + std::to_string(blocks) + ")");
		}
		auto& grid = Require<GridMovementComponent>(entityManager, entity, "step (it does not move block by block)");
		grid.forcedSteps = blocks;
		grid.forcedDirection = direction;
		grid.forcedDuration = GridMovementSystem::WalkStep;
		// The script goes on once the last step is done (GridMovementSystem)
		vm.suspendUntil([&entityManager, entity]() {
			if (!entityManager.hasComponent<GridMovementComponent>(entity)) {
				return true;
			}
			const auto& grid = entityManager.getComponent<GridMovementComponent>(entity);
			return grid.forcedSteps == 0 && !grid.stepping;
		});
		return ska::NodeValue{};
	});

	Bind(m_builder, "jumpOver", [&vm, &entityManager, &handles](const ska::NodeValue& entityHandle, int direction, int blocks) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		if (direction < 0 || direction > 3) {
			throw std::runtime_error("Character.jumpOver : the direction " + std::to_string(direction) + " is not 0 (down), 1 (right), 2 (up) or 3 (left)");
		}
		if (blocks < 0) {
			throw std::runtime_error("Character.jumpOver : a negative number of blocks (" + std::to_string(blocks) + ")");
		}
		auto& grid = Require<GridMovementComponent>(entityManager, entity, "jumpOver (it does not move block by block)");
		grid.forcedSteps = blocks;
		grid.forcedDirection = direction;
		grid.forcedDuration = GridMovementSystem::WalkStep;
		// In the air during all the steps
		grid.hopDuration = static_cast<unsigned int>(blocks) * GridMovementSystem::WalkStep;
		grid.hopElapsed = 0;
		grid.hopHeight = blocks == 0 ? 0.F : GridMovementSystem::LedgeHopHeight;
		// The script goes on once the last step is done (GridMovementSystem)
		vm.suspendUntil([&entityManager, entity]() {
			if (!entityManager.hasComponent<GridMovementComponent>(entity)) {
				return true;
			}
			const auto& grid = entityManager.getComponent<GridMovementComponent>(entity);
			return grid.forcedSteps == 0 && !grid.stepping;
		});
		return ska::NodeValue{};
	});

	Bind(m_builder, "jump", [&entityManager, &handles](const ska::NodeValue& entityHandle, int power) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		Require<ska::MovementComponent>(entityManager, entity, "jump").vz = static_cast<float>(power);
		return ska::NodeValue{};
	});

	Bind(m_builder, "addCharacter", [&worldState, &handles](int sprite, int x, int y, const std::string& name, const std::string& script, const ska::NodeValue& argumentsValue) {
		auto arguments = std::vector<std::string>{};
		const auto& values = argumentsValue.nodeval<ska::NodeValueArray>();
		if (values != nullptr) {
			for (const auto& argument : *values) {
				arguments.push_back(argument.convertString());
			}
		}
		const auto character = worldState.addCharacter(sprite, ska::Point<int>{ x, y }, name, script, std::move(arguments));
		return ska::NodeValue{ handles.handle(character) };
	});

	Bind(m_builder, "playAnimation", [&entityManager, &handles](const ska::NodeValue& entityHandle, int animationValue) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		if (!entityManager.hasComponent<ska::HitboxComponent>(entity) || !entityManager.hasComponent<ska::GraphicComponent>(entity)) {
			return ska::NodeValue{};
		}
		const auto& position = entityManager.getComponent<ska::PositionComponent>(entity);
		const auto& hitbox = entityManager.getComponent<ska::HitboxComponent>(entity);
		const auto& graphic = entityManager.getComponent<ska::GraphicComponent>(entity);
		if (graphic.animatedSprites.empty()) {
			return ska::NodeValue{};
		}

		const auto animation = entityManager.createEntity();
		auto animationPosition = ska::PositionComponent{};
		animationPosition.x = position.x;
		animationPosition.y = position.y + hitbox.yOffset - graphic.animatedSprites[0].getHeight();
		entityManager.addComponent<ska::PositionComponent>(animation, std::move(animationPosition));
		auto animationGraphic = ska::GraphicComponent{};
		animationGraphic.animatedSprites.resize(1);
		animationGraphic.animatedSprites[0].load(ska::SpritePath::getInstance().getPath(SPRITEBANK_ANIMATION, animationValue), 4, 1, 4);
		animationGraphic.animatedSprites[0].setDelay(300);
		entityManager.addComponent<ska::GraphicComponent>(animation, std::move(animationGraphic));
		auto deleter = ska::DeleterComponent{};
		deleter.delay = 2100;
		entityManager.addComponent<ska::DeleterComponent>(animation, std::move(deleter));
		return ska::NodeValue{};
	});

	Bind(m_builder, "setSprite", [&entityManager, &handles](const ska::NodeValue& entityHandle, int sprite, bool animatedWhenStill) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		auto& graphic = Require<ska::GraphicComponent>(entityManager, entity, "change its sprite");
		if (graphic.animatedSprites.empty()) {
			graphic.animatedSprites.resize(1);
		}
		// A sheet of the same layout as the characters (Charset : 6 or 9 x 8 frames, 3 animated)
		Charset::load(graphic.animatedSprites[0], static_cast<int>(sprite));
		graphic.animatedSprites[0].setDelay(100);
		Require<ska::AnimationComponent>(entityManager, entity, "be animated").animatedWhenStill = animatedWhenStill;
		if (entityManager.hasComponent<ChunkOwnedComponent>(entity)) {
			auto& owned = entityManager.getComponent<ChunkOwnedComponent>(entity);
			owned.sprite = sprite;
			owned.animatedWhenStill = animatedWhenStill;
		}
		return ska::NodeValue{};
	});

	Bind(m_builder, "direction", [&entityManager, &handles](const ska::NodeValue& entityHandle) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		return ska::NodeValue{ static_cast<ska::Integer>(Require<ska::AnimationComponent>(entityManager, entity, "have a direction").state) };
	});

	Bind(m_builder, "facing", [&entityManager, &handles](const ska::NodeValue& entityHandle) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		if (entityManager.hasComponent<GridMovementComponent>(entity)) {
			return ska::NodeValue{ static_cast<ska::Integer>(entityManager.getComponent<GridMovementComponent>(entity).facing % 4) };
		}
		return ska::NodeValue{ ska::Integer{ 0 } };
	});

	Bind(m_builder, "setDirection", [&entityManager, &handles](const ska::NodeValue& entityHandle, const ska::NodeValue& direction) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		Require<ska::AnimationComponent>(entityManager, entity, "have a direction").state = direction.nodeval<ska::Integer>();
		// (Who walks keeps it until its next step)
		if (entityManager.hasComponent<GridMovementComponent>(entity)) {
			entityManager.getComponent<GridMovementComponent>(entity).facing = static_cast<int>(direction.nodeval<ska::Integer>()) % 4;
		}
		return ska::NodeValue{};
	});

	Bind(m_builder, "setLayer", [&entityManager, &handles](const ska::NodeValue& entityHandle, int layer) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		entityManager.getComponent<ska::PositionComponent>(entity).layer = static_cast<std::size_t>(std::max(0, layer));
		return ska::NodeValue{};
	});

	// (The tools : where it is, by the pixel)
	Bind(m_builder, "placeAt", [&worldState, &entityManager, &handles](const ska::NodeValue& entity, int x, int y) {
		CustomEntityManager::place(entityManager, worldState.getSpace(), Entity(handles, entityManager, entity), ska::Point<float>{ static_cast<float>(x), static_cast<float>(y) });
		return ska::NodeValue{};
	});
	Bind(m_builder, "place", [&entityManager, &worldState, &handles](const ska::NodeValue& entityHandle, int x, int y) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		const auto blockSize = static_cast<float>(worldState.getWorld().getBlockSize());
		Place(entityManager, worldState.getSpace(), entity, ska::Point<float>{ x * blockSize, y * blockSize });
		return ska::NodeValue{};
	});

	Bind(m_builder, "remove", [&entityManager, &worldState, &handles](const ska::NodeValue& entity) {
		worldState.removeCharacter(Entity(handles, entityManager, entity));
		return ska::NodeValue{};
	});

	Bind(m_builder, "anchor", [&entityManager, &worldState, &handles](const ska::NodeValue& entity) {
		worldState.anchor(Entity(handles, entityManager, entity));
		return ska::NodeValue{};
	});

	Bind(m_builder, "wander", [&entityManager, &handles](const ska::NodeValue& entityHandle) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		// Block by block : random steps after random waits (Gameplay/Control/GridMovementSystem)
		auto grid = GridMovementComponent{};
		grid.mode = GridMovementComponent::Mode::Wander;
		grid.wait = 1000;
		entityManager.addComponent<GridMovementComponent>(entity, std::move(grid));
		return ska::NodeValue{};
	});

	Bind(m_builder, "patrol", [&entityManager, &handles](const ska::NodeValue& entityHandle, const std::string& path) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		// Path letters : "b" down, "d" right, "h" up, "g" left
		auto directions = std::vector<int>{};
		for (const auto letter : path) {
			const auto direction = std::string{ "bdhg" }.find(letter);
			if (direction == std::string::npos) {
				throw std::runtime_error(std::string{ "unknown path direction \"" } + letter + "\" (b, d, h, g)");
			}
			directions.push_back(static_cast<int>(direction));
		}
		if (directions.empty()) {
			return ska::NodeValue{};
		}
		// Block by block, in a loop : it waits when the way is not free (Gameplay/Control/GridMovementSystem)
		auto grid = GridMovementComponent{};
		grid.mode = GridMovementComponent::Mode::Path;
		grid.path = std::move(directions);
		entityManager.addComponent<GridMovementComponent>(entity, std::move(grid));
		return ska::NodeValue{};
	});

	// Movement modes of a character controlled by the player : the powers of its normal walk are kept
	Bind(m_builder, "pace", [&entityManager, &handles](const ska::NodeValue& entityHandle, int percent) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		Require<GridMovementComponent>(entityManager, entity, "change its pace").pace = static_cast<float>(std::clamp(static_cast<int>(percent), 10, 400)) / 100.F;
		return ska::NodeValue{};
	});
	Bind(m_builder, "endurance", [&worldState]() {
		const auto& e = worldState.endurance();
		return ska::NodeValue{ std::make_shared<std::string>(std::to_string(static_cast<int>(std::lround(e.level() * 100.F))) + " " + std::to_string(e.dabs()) + " " + (e.winded() ? "1" : "0") + " " + std::to_string(e.refused())) };
	});
	Bind(m_builder, "setEndurance", [&worldState](int hundredths) {
		worldState.endurance().set(static_cast<float>(hundredths) / 100.F);
		return ska::NodeValue{};
	});
	Bind(m_builder, "runs", [&worldState]() {
		return ska::NodeValue{ worldState.trainerRuns() };
	});
	Bind(m_builder, "give", [&worldState](const std::string& thing) {
		if (thing != "brush" && thing != "carnet" && thing != "run") {
			throw std::runtime_error("unknown thing \"" + thing + "\" (things : brush, carnet, run)");
		}
		worldState.give(thing);
		return ska::NodeValue{};
	});
	Bind(m_builder, "has", [&worldState](const std::string& thing) {
		return ska::NodeValue{ worldState.holds(thing) };
	});
	Bind(m_builder, "mark", [&entityManager, &handles](const ska::NodeValue& entityHandle, const std::string& text) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		if (text.empty()) {
			if (entityManager.hasComponent<CharacterMarkComponent>(entity)) {
				entityManager.removeComponent<CharacterMarkComponent>(entity);
			}
		} else if (entityManager.hasComponent<CharacterMarkComponent>(entity)) {
			entityManager.getComponent<CharacterMarkComponent>(entity).text = text;
		} else {
			entityManager.addComponent<CharacterMarkComponent>(entity, CharacterMarkComponent{ text });
		}
		return ska::NodeValue{};
	});
	Bind(m_builder, "setMovement", [&entityManager, &handles](const ska::NodeValue& entityHandle, const std::string& mode) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		if (mode != "walk" && mode != "run" && mode != "locked") {
			throw std::runtime_error("unknown movement mode \"" + mode + "\" (modes : walk, run, locked)");
		}
		auto& input = Require<ska::InputComponent>(entityManager, entity, "change its movement (not controlled by the player)");
		if (!entityManager.hasComponent<MovementModeComponent>(entity)) {
			auto saved = MovementModeComponent{};
			saved.walkPower = input.movePower;
			saved.jumpPower = input.jumpPower;
			entityManager.addComponent<MovementModeComponent>(entity, std::move(saved));
		}
		auto& movementMode = entityManager.getComponent<MovementModeComponent>(entity);
		movementMode.mode = mode;
		input.movePower = mode == "locked" ? 0.F : (mode == "run" ? movementMode.walkPower * RunFactor : movementMode.walkPower);
		input.jumpPower = mode == "locked" ? 0.F : movementMode.jumpPower;
		return ska::NodeValue{};
	});

	Bind(m_builder, "movement", [&entityManager, &handles](const ska::NodeValue& entityHandle) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		const auto mode = entityManager.hasComponent<MovementModeComponent>(entity) ? entityManager.getComponent<MovementModeComponent>(entity).mode : std::string{ "walk" };
		return ska::NodeValue{ std::make_shared<std::string>(mode) };
	});

	Bind(m_builder, "follow", [&entityManager, &handles](const ska::NodeValue& entityHandle, const ska::NodeValue& targetHandle) {
		const auto entity = Entity(handles, entityManager, entityHandle);
		if (targetHandle.nodeval<ska::Integer>() < 0) {
			if (entityManager.hasComponent<ska::IAFollowComponent>(entity)) {
				entityManager.removeComponent<ska::IAFollowComponent>(entity);
			}
			return ska::NodeValue{};
		}
		const auto target = Entity(handles, entityManager, targetHandle);
		// One block behind its target
		entityManager.addComponent<ska::IAFollowComponent>(entity, ska::IAFollowComponent{ target, units::BlockLength });
		return ska::NodeValue{};
	});

	m_builder.generate();
}

MapScriptModule::MapScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "map") {
	const auto& handles = worldState.getEntityHandles();

	Bind(m_builder, "name", [&worldState]() {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.getMapName()) };
	});

	// Waits until the screen transition (the fade of a map change) is over : at once when there is none
	Bind(m_builder, "waitTransition", [&vm, &worldState]() {
		if (worldState.getFade().running()) {
			vm.suspendUntil([&worldState]() { return !worldState.getFade().running(); });
		}
		return ska::NodeValue{};
	});

	Bind(m_builder, "teleport", [&ged, &worldState](const std::string& mapName, int x, int y) {
		// The map does not change under a battle (its fighters, its arena, the map it goes back to) : an error of the script
		if (worldState.battleStage() != nullptr) {
			throw std::runtime_error("no teleport during a battle (to " + mapName + ") : wait for its end (Battle.start returns then)");
		}
		const auto& world = worldState.getWorld();
		// A map that is not there : an error of the script
		// (a chunk of an infinite world : written when the player comes)
		const auto chunk = chunks::Parse(mapName);
		const auto infinite = chunk && chunk->x < worldgen::WorldChunks && chunk->y < worldgen::WorldChunks && worldgen::InfiniteSeed(WorldDirectory());
		if (!infinite && !ska::Assets::exists(MapIni(mapName))) {
			throw std::runtime_error("no map " + std::string{ mapName });
		}
		auto mapEvent = MapEvent{ MapEventType::Switch_Map };
		mapEvent.mapName = mapName;
		const auto blockSize = static_cast<int>(world.getBlockSize());
		mapEvent.position.x = blockSize * x;
		mapEvent.position.y = blockSize * y;
		mapEvent.walkIn = true;
		ged.ska::Observable<MapEvent>::notifyObservers(mapEvent);
		return ska::NodeValue{};
	});

	// The block of the world of the first block of the map of the player (a block of it : the block of the world minus this)
	Bind(m_builder, "paint", [&worldState](int radius) {
		// (Its wash : the colours coming back)
		Sfx::play("brush_wash", 0.7F);
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paint(radius)) };
	});
	Bind(m_builder, "rarest", [&vm, &worldState]() {
		vm.suspendUntil([]() { return true; }, [&worldState]() { return ska::NodeValue{ static_cast<ska::Integer>(worldState.wildlife().rarest()) }; });
		return ska::NodeValue{};
	});
	Bind(m_builder, "homeMap", [&worldState]() {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.homeMap()) };
	});
	Bind(m_builder, "homeX", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.homeBlock().x) };
	});
	Bind(m_builder, "homeY", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.homeBlock().y) };
	});
	Bind(m_builder, "footing", [&worldState](int x, int y) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.footing(x, y)) };
	});
	Bind(m_builder, "ring", [&worldState](int x, int y) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.ring(x, y)) };
	});
	Bind(m_builder, "title", [&worldState](const std::string& name, const std::string& line) {
		worldState.title(name, line);
		return ska::NodeValue{};
	});
	Bind(m_builder, "paintLand", [&worldState](int land) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paintLand(land)) };
	});
	Bind(m_builder, "painted", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paintedPercent()) };
	});
	Bind(m_builder, "callStorm", [&worldState](int seconds) {
		return ska::NodeValue{ worldState.storm().call(std::max(0, seconds)) };
	});
	Bind(m_builder, "placeStorm", [&worldState](int distance) {
		worldState.storm().place(static_cast<float>(distance));
		return ska::NodeValue{};
	});
	Bind(m_builder, "roofIntro", [&vm, &worldState](bool whole) {
		worldState.roofView().startIntro(whole);
		vm.suspendUntil([&worldState]() { return worldState.roofView().intro() < 0.F; });
		return ska::NodeValue{};
	});
	Bind(m_builder, "roofMaster", [&worldState](int species) {
		worldState.roofView().setMaster(species);
		return ska::NodeValue{};
	});
	Bind(m_builder, "roofAct", [&worldState](int act, int seed) {
		worldState.roofView().act(std::clamp(act, 0, 2), static_cast<unsigned int>(std::max(0, seed)));
		return ska::NodeValue{};
	});
	Bind(m_builder, "roofPlant", [&worldState](int socket) {
		return ska::NodeValue{ worldState.roofView().plant(socket) };
	});
	Bind(m_builder, "roofTarget", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.roofView().bolts().target()) };
	});
	Bind(m_builder, "roofGrounded", [&vm, &worldState]() {
		// 1 : down, -1 : the team beaten, the player gone
		const auto state = [&worldState]() {
			const auto& roof = worldState.roofView();
			return !roof.there() || roof.bolts().act() != chunks::RoofBolts::Act::Grounding || !Team{ worldState.getSaveGame().getPathName() }.firstAble().has_value() ? -1 : roof.bolts().done() ? 1 : 0;
		};
		vm.suspendUntil([state]() { return state() != 0; }, [state]() { return ska::NodeValue{ state() == 1 }; });
		return ska::NodeValue{};
	});
	Bind(m_builder, "roofCalm", [&worldState](bool calm) {
		worldState.roofView().setCalm(calm);
		return ska::NodeValue{};
	});
	Bind(m_builder, "roofStorm", [&worldState]() {
		return ska::NodeValue{ worldState.roofView().storm() };
	});
	Bind(m_builder, "roofBurst", [&vm, &worldState]() {
		vm.suspendUntil([&worldState, begun = false]() mutable {
			if (!begun) {
				begun = true;
				worldState.roofView().burst();
				return false;
			}
			return worldState.roofView().bursting() < 0.F;
		});
		return ska::NodeValue{};
	});
	Bind(m_builder, "walked", [&worldState](int x, int y, int left, int top, int width, int height) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& block : worldState.walkedBlocks({ x, y }, ska::Rectangle{ left, top, width, height })) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(block.x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(block.y) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	m_builder.bindField("charge", [&worldState](std::vector<ska::NodeValue> params) {
		const auto blocks = [&params](const std::size_t index) {
			const auto& list = params[index].nodeval<ska::NodeValueArray>();
			auto result = std::set<std::pair<int, int>>{};
			for (std::size_t k = 0; list != nullptr && k + 1 < list->size(); k += 2) {
				result.emplace(ToInt((*list)[k]), ToInt((*list)[k + 1]));
			}
			return result;
		};
		if (ToInt(params[0]) > 0) {
			worldState.charge().take(ToInt(params[0]), blocks(1), blocks(2));
		} else {
			worldState.charge().drop();
		}
		return ska::NodeValue{};
	});
	Bind(m_builder, "charged", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.charge().left()) };
	});
	Bind(m_builder, "roofMoment", [&worldState](int moment) {
		worldState.roofView().freezeIntro(static_cast<float>(moment));
		return ska::NodeValue{};
	});
	Bind(m_builder, "roofTime", [&worldState](int time) {
		worldState.roofView().setTime(static_cast<unsigned int>(std::max(0, time)));
		return ska::NodeValue{};
	});
	Bind(m_builder, "place", [&worldState]() {
		const auto player = worldState.playerPosition();
		if (!player) {
			return ska::NodeValue{ ska::Integer{ 1 } };
		}
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.placeAt(static_cast<int>((player->x + 24.F) / units::BlockLength), static_cast<int>((player->y + 36.F) / units::BlockLength))) };
	});
	// The minutes played (the regrowth of what lies on the ground : Levels/item.miniska)
	Bind(m_builder, "played", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.played() / 60000) };
	});
	// The Etudes of the borders (World/Borders) : "<crossing> <land a> <land b> <x> <y> <kind>" each (kind : its name, Data/World/etudes/<kind>.miniska) ;
	// the lands of a crossing [a, b] ([] : none)
	Bind(m_builder, "etudes", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* edges = worldState.bordersOf(); edges != nullptr) {
			const auto& crossings = edges->plan().crossings;
			for (auto k = 0u; k < crossings.size(); k++) {
				const auto& kind = borders::EtudeOf(crossings[k]);
				if (kind.empty()) {
					continue;
				}
				const auto& c = crossings[k];
				result->push_back(ska::NodeValue{ std::make_shared<std::string>(std::to_string(k) + " " + std::to_string(static_cast<int>(c.a)) + " " + std::to_string(static_cast<int>(c.b)) + " "
					+ std::to_string(c.at.first) + " " + std::to_string(c.at.second) + " " + kind) });
			}
		}
		return ska::NodeValue{ std::move(result) };
	});
	// A text of an Etude (its script's NAME, HINT : Data/World/etudes/<kind>.miniska), "" : none
	Bind(m_builder, "etudeText", [](const std::string& kind, const std::string& what) {
		auto* rules = borders::Rules();
		return ska::NodeValue{ std::make_shared<std::string>(rules != nullptr ? rules->text(kind, what) : std::string{}) };
	});
	Bind(m_builder, "crossing", [&worldState](int k) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* edges = worldState.bordersOf(); edges != nullptr && k >= 0 && static_cast<std::size_t>(k) < edges->plan().crossings.size()) {
			const auto& c = edges->plan().crossings[static_cast<std::size_t>(k)];
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(static_cast<int>(c.a)) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(static_cast<int>(c.b)) });
		}
		return ska::NodeValue{ std::move(result) };
	});
	// The block n blocks aside from the middle of the crest of the Etude of the crossing k ([x, y] of the world ; [] : none) : where its thing
	// "aside <n>" stands (Borders::etudeAside ; a save whose chunks were written before it was on the crest : its script moves it there)
	Bind(m_builder, "etudeAside", [&worldState](int k, int n) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* edges = worldState.bordersOf(); edges != nullptr && k >= 0 && static_cast<std::size_t>(k) < edges->plan().crossings.size()) {
			const auto at = edges->etudeAside(k, n);
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(at.first) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(at.second) });
		}
		return ska::NodeValue{ std::move(result) };
	});
	// The level of the zone where the trainer is (the infinite world : its chunk ; else the level of the team), Levels/field.miniska fishing
	Bind(m_builder, "zoneLevel", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.zoneLevel()) };
	});
	// The levels more of the wild chromis where the trainer is : its land harder as the masterpieces are done elsewhere (WorldState::harder)
	Bind(m_builder, "harder", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.harder()) };
	});
	// The peak the trainer stands on (Places::peaks : its land, -1 : none ; Levels/season.miniska : its winter stays)
	Bind(m_builder, "onPeak", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.onPeak()) };
	});
	// The people of the world (Levels/people.miniska) : what they know of where they stand
	Bind(m_builder, "landAt", [&worldState](int x, int y) {
		const auto* edges = worldState.bordersOf();
		return ska::NodeValue{ static_cast<ska::Integer>(edges == nullptr ? -1 : static_cast<int>(edges->landAt(x, y))) };
	});
	Bind(m_builder, "crossings", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* edges = worldState.bordersOf(); edges != nullptr) {
			const auto& crossings = edges->plan().crossings;
			for (auto k = 0u; k < crossings.size(); k++) {
				const auto& c = crossings[k];
				result->push_back(ska::NodeValue{ std::make_shared<std::string>(std::to_string(k) + " " + std::to_string(static_cast<int>(c.a)) + " " + std::to_string(static_cast<int>(c.b)) + " "
					+ std::to_string(c.at.first) + " " + std::to_string(c.at.second) + " " + std::to_string(c.tints)) });
			}
		}
		return ska::NodeValue{ std::move(result) };
	});
	// The fords of the moats of the ring (tools/ford-walk) : "<land a> <land b> <x> <y> <x> <y> <season>", their ends on dry ground outside
	// and inside the moat of b (Borders::fordEnds), the season that opens a kind of moat there (-1 : the water, summer and winter)
	Bind(m_builder, "fords", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* edges = worldState.bordersOf(); edges != nullptr) {
			for (const auto& f : edges->ringFords()) {
				const auto kind = borders::MoatOf(f.land);
				result->push_back(ska::NodeValue{ std::make_shared<std::string>(std::to_string(static_cast<int>(f.from)) + " " + std::to_string(static_cast<int>(f.land)) + " "
					+ std::to_string(f.out.first) + " " + std::to_string(f.out.second) + " " + std::to_string(f.in.first) + " " + std::to_string(f.in.second) + " "
					+ std::to_string(kind.water() ? -1 : kind.seasonOf(f.index))) });
			}
		}
		return ska::NodeValue{ std::move(result) };
	});
	Bind(m_builder, "landmark", [](const std::string& name) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		auto in = ska::Assets::stream(WorldDirectory() + name + ".landmark");
		auto x = 0, y = 0;
		if (in >> x >> y) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(y) });
		}
		return ska::NodeValue{ std::move(result) };
	});
	Bind(m_builder, "dungeonTheme", [](const std::string& name) {
		// (A floor : its dungeon, w_<kind>_<rx>_<ry>)
		auto id = name;
		if (!ska::Assets::exists(WorldDirectory() + id + ".landmark") && id.rfind('_') != std::string::npos) {
			id = id.substr(0, id.rfind('_'));
		}
		auto in = ska::Assets::stream(WorldDirectory() + id + ".landmark");
		const auto landmark = dungeon::ReadLandmark(in);
		return ska::NodeValue{ std::make_shared<std::string>(landmark ? landmark->theme : std::string{}) };
	});
	Bind(m_builder, "dungeonLand", [](const std::string& name) {
		auto id = name;
		if (!ska::Assets::exists(WorldDirectory() + id + ".landmark") && id.rfind('_') != std::string::npos) {
			id = id.substr(0, id.rfind('_'));
		}
		auto in = ska::Assets::stream(WorldDirectory() + id + ".landmark");
		const auto landmark = dungeon::ReadLandmark(in);
		// (Its kind : w_<kind>_...)
		const auto first = id.find('_'), second = id.find('_', first + 1);
		const auto kind = first == std::string::npos ? std::string{} : id.substr(first + 1, second == std::string::npos ? std::string::npos : second - first - 1);
		return static_cast<ska::Integer>(landmark ? dungeon::LandOfKind(kind, *landmark) : -1);
	});
	Bind(m_builder, "lands", []() {
		// (The numbers of the lands, Lands.h : the factions, the valley (-1 : none), the land of the start, the land of the disc (-1 : none), the
		// tower (the valley's number, whether a valley or not), the Beyond)
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto v : { borders::LandCount(), borders::HasValley() ? borders::ValleyNumber : -1, borders::StartLand(), borders::CenterLand(), borders::ValleyNumber,
				 borders::BeyondNumber }) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(v) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	Bind(m_builder, "landTraits", [](const ska::Integer land) {
		// (Its place, what the map of its outpost shows, its edge : Lands.h PlaceOf, OutpostOf, EdgeOf ; "blank" : its pack is gone, IsBlank, else "")
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		const auto l = static_cast<borders::Land>(land);
		for (const auto& v : { borders::PlaceOf(l), borders::OutpostOf(l), borders::EdgeOf(l), std::string{ borders::IsBlank(l) ? "blank" : "" } }) {
			result->push_back(ska::NodeValue{ std::make_shared<std::string>(v) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	Bind(m_builder, "faction", [](const ska::Integer base, const std::string& key) {
		// (A key of the file of a base faction, Data/World/factions : its values in order ; none, or no faction of that number in play : [])
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* kind = borders::FactionKindOf(static_cast<int>(base))) {
			for (const auto& [name, value] : kind->values) {
				if (name == key) {
					result->push_back(ska::NodeValue{ std::make_shared<std::string>(value) });
				}
			}
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	Bind(m_builder, "coast", [](const ska::Integer land) {
		// (An island of the layout : the land of the ring it faces, the Beyond's number out there ; -1 a land of the ring)
		for (const auto& isle : borders::Layout().isles) {
			if (isle.land == land) {
				return static_cast<ska::Integer>(isle.coast);
			}
		}
		return ska::Integer{ -1 };
	});
	Bind(m_builder, "themeText", [](const std::string& theme, const std::string& key) {
		auto in = ska::Assets::stream("./Data/Dungeons/" + theme + ".ini");
		auto line = std::string{};
		while (std::getline(in, line)) {
			const auto equal = line.find('=');
			if (equal == std::string::npos || line[0] == ';') {
				continue;
			}
			const auto trim = [](std::string text) {
				const auto first = text.find_first_not_of(" \t\r");
				return first == std::string::npos ? std::string{} : text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
			};
			if (trim(line.substr(0, equal)) == key) {
				return ska::NodeValue{ std::make_shared<std::string>(trim(line.substr(equal + 1))) };
			}
		}
		return ska::NodeValue{ std::make_shared<std::string>() };
	});
	Bind(m_builder, "villages", [&worldState](int xValue, int yValue, int width, int height) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (auto* infinite = worldState.plan(); infinite != nullptr) {
			const auto x = xValue, y = yValue, w = width, h = height;
			for (auto j = worldgen::FloorDiv(y, worldgen::VillageCell); j <= worldgen::FloorDiv(y + h - 1, worldgen::VillageCell); j++) {
				for (auto i = worldgen::FloorDiv(x, worldgen::VillageCell); i <= worldgen::FloorDiv(x + w - 1, worldgen::VillageCell); i++) {
					const auto* village = infinite->village(i, j);
					if (village == nullptr) {
						continue;
					}
					const auto [cx, cy] = village->v.center;
					if (cx >= x && cy >= y && cx < x + w && cy < y + h) {
						result->push_back(ska::NodeValue{ std::make_shared<std::string>(std::to_string(cx) + " " + std::to_string(cy) + " " + (village->first ? "1" : "0") + " " + village->v.name) });
					}
				}
			}
		}
		return ska::NodeValue{ std::move(result) };
	});
	Bind(m_builder, "villageSpots", [&worldState](int x, int y, int count, int rollValue) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (auto* infinite = worldState.plan(); infinite != nullptr) {
			const auto* village = infinite->villageOf(x, y);
			const auto roll = static_cast<std::uint32_t>(rollValue);
			if (village != nullptr && !village->v.road.empty() && count > 0) {
				// (Its streets, sorted : the same blocks for the same roll)
				auto road = std::vector<worldgen::Block>(village->v.road.begin(), village->v.road.end());
				std::sort(road.begin(), road.end());
				for (auto k = 0; k < count; k++) {
					const auto& b = road[(roll * 2654435761U + static_cast<std::uint32_t>(k) * 40503U) % road.size()];
					result->push_back(ska::NodeValue{ static_cast<ska::Integer>(b.first) });
					result->push_back(ska::NodeValue{ static_cast<ska::Integer>(b.second) });
				}
			}
		}
		return ska::NodeValue{ std::move(result) };
	});
	Bind(m_builder, "camera", [&worldState]() {
		const auto& display = worldState.getCamera().getDisplay();
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		result->push_back(ska::NodeValue{ static_cast<ska::Integer>(display.x) });
		result->push_back(ska::NodeValue{ static_cast<ska::Integer>(display.y) });
		return ska::NodeValue{ std::move(result) };
	});
	Bind(m_builder, "placeAt", [&worldState](int x, int y) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.placeAt(x, y)) };
	});
	Bind(m_builder, "quiet", [&worldState](bool held) {
		worldState.wildlife().holdSpawns(held);
		return ska::NodeValue{};
	});
	Bind(m_builder, "scene", [&worldState](int seed) {
		return ska::NodeValue{ worldState.storm().scene(seed) };
	});
	Bind(m_builder, "stormHeart", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto at = worldState.storm().heartAt()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(std::lround(at->first / units::BlockLength)) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(std::lround(at->second / units::BlockLength)) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	// The line cast to a block of water (World/Angler, Levels/fishing.miniska) : what bites ("species" 0 : nothing), the nibbles and
	// the bite after the float lands, the moment to strike (ms) ; its end : "hooked", "early", "late", "nothing", "cancel" ("" : not cast)
	m_builder.bindField("fish", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		auto plan = fishing::Plan{};
		plan.species = std::max(0, ToInt(params[2]));
		const auto& nibbles = params[3].nodeval<ska::NodeValueArray>();
		for (std::size_t k = 0; nibbles != nullptr && k < nibbles->size(); k++) {
			plan.nibbles.push_back(static_cast<unsigned int>(std::max(0, ToInt((*nibbles)[k]))));
		}
		plan.bite = static_cast<unsigned int>(std::max(0, ToInt(params[4])));
		plan.window = static_cast<unsigned int>(std::max(1, ToInt(params[5])));
		if (!worldState.angler().cast({ ToInt(params[0]), ToInt(params[1]) }, std::move(plan))) {
			return ska::NodeValue{ std::make_shared<std::string>("") };
		}
		vm.suspendUntil([&worldState]() { return !worldState.angler().fishing(); },
			[&worldState]() { return ska::NodeValue{ std::make_shared<std::string>(fishing::Name(worldState.angler().outcome())) }; });
		return ska::NodeValue{};
	});
	// The line in the water now : "cast", "wait", "bite", "leap", "reel" ("" : none)
	Bind(m_builder, "fishing", [&worldState]() {
		const auto& line = worldState.angler().line();
		auto phase = std::string{};
		if (line.has_value()) {
			switch (line->phase()) {
			case fishing::Phase::Cast: phase = "cast"; break;
			case fishing::Phase::Wait: phase = "wait"; break;
			case fishing::Phase::Bite: phase = "bite"; break;
			case fishing::Phase::Leap: phase = "leap"; break;
			case fishing::Phase::Reel: phase = "reel"; break;
			default: break;
			}
		}
		return ska::NodeValue{ std::make_shared<std::string>(phase) };
	});
	Bind(m_builder, "plantRod", [&worldState](int x, int y) {
		return ska::NodeValue{ worldState.storm().plant(static_cast<float>(x) + 0.5F, static_cast<float>(y) + 0.5F) };
	});
	Bind(m_builder, "stormWild", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.storm().wavesAlive()) };
	});
	Bind(m_builder, "stormRing", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.storm().ring()) };
	});
	Bind(m_builder, "storm", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto center = worldState.storm().center()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(center->first) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(center->second) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(worldState.storm().held().size()) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	Bind(m_builder, "season", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.season()) };
	});
	Bind(m_builder, "bossDirection", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto boss = worldState.nearestBoss()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(boss->x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(boss->y) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	Bind(m_builder, "envoyDirection", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		const auto player = worldState.playerPosition();
		if (const auto envoy = worldState.nearestEnvoy(); envoy && player) {
			const auto size = static_cast<float>(worldState.getWorld().getBlockSize());
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(envoy->middle.x - static_cast<int>(player->x / size)) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(envoy->middle.y - static_cast<int>(player->y / size)) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	Bind(m_builder, "envoyAt", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto envoy = worldState.nearestEnvoy()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(envoy->middle.x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(envoy->middle.y) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(envoy->chunk.x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(envoy->chunk.y) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	Bind(m_builder, "originX", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.originOf(worldState.getMapName()).x) };
	});

	Bind(m_builder, "originY", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.originOf(worldState.getMapName()).y) };
	});

	// The block its feet are on : the middle of its block across, as its physics shape (the hitbox of its drawing is 12 pixels on the right of
	// it : over the block beside, a wall, the water it stands against). From its position, not the shape, which follows at the next step
	// only : a script that has just placed it (a crate) asks for it at once
	const auto feetBlock = [&entityManager, &worldState, &handles](const ska::NodeValue& of) {
		const auto entity = Entity(handles, entityManager, of);
		const auto size = static_cast<float>(worldState.getWorld().getBlockSize());
		const auto center = CenterPosition(entityManager, entity);
		const auto physics = entityManager.hasComponent<ska::cp::HitboxComponent>(entity);
		const auto x = physics ? static_cast<float>(entityManager.getComponent<ska::PositionComponent>(entity).x) + size / 2.F : center.x;
		return ska::Point<int>{ static_cast<int>(x / size), static_cast<int>(center.y / size) };
	};
	Bind(m_builder, "blockX", [feetBlock](const ska::NodeValue& entity) {
		return ska::NodeValue{ static_cast<ska::Integer>(feetBlock(entity).x) };
	});

	Bind(m_builder, "blockY", [feetBlock](const ska::NodeValue& entity) {
		return ska::NodeValue{ static_cast<ska::Integer>(feetBlock(entity).y) };
	});

	Bind(m_builder, "blockHasProperty", [&worldState](int layer, int x, int y, int propertyValue) {
		const auto& world = worldState.getWorld();
		const auto property = static_cast<unsigned int>(propertyValue);
		if (layer < 0 || x < 0 || y < 0) {
			return ska::NodeValue{ false };
		}
		const auto* block = world.getCollisionProfile().getBlock(static_cast<std::size_t>(layer), static_cast<std::size_t>(x), static_cast<std::size_t>(y));
		return ska::NodeValue{ block != nullptr && (block->properties.bitMask & property) == property };
	});

	Bind(m_builder, "trap", [&entityManager, &worldState](int sprite, int x, int y, int toX, int toY, int period, int out, int soon, int shift) {
		auto trap = TrapComponent{};
		trap.from = { x, y };
		trap.to = { toX, toY };
		trap.period = static_cast<unsigned int>(std::max(100, period));
		trap.out = static_cast<unsigned int>(std::max(0, out));
		trap.soon = static_cast<unsigned int>(std::max(0, soon));
		trap.age = static_cast<unsigned int>(std::max(0, shift));
		trap.hidden = trap.out > trap.period;
		const auto name = "trap_" + std::to_string(trap.from.x) + "_" + std::to_string(trap.from.y);
		if (worldState.getEntityLocator().getEntityId(name) == nullptr) {
			TrapSystem::place(entityManager, sprite, name, trap, worldState.getWorld().getBlockSize());
		}
		return ska::NodeValue{};
	});
	Bind(m_builder, "paperBlock", [&entityManager, &worldState](int xValue, int yValue, int stateValue) {
		const auto x = xValue, y = yValue, state = stateValue;
		worldState.setPaperBlock(x, y, state);
		// (Not the world : it cannot be stood on, who walks there is put back, unhurt)
		const auto name = "trap_" + std::to_string(x) + "_" + std::to_string(y);
		const auto* placed = worldState.getEntityLocator().getEntityId(name);
		// (3 : a sketch walked on, the haunted cave : no gap)
		if ((state == 1 || state == 2) && placed == nullptr) {
			auto gap = TrapComponent{};
			gap.from = gap.to = { x, y };
			gap.period = 1000;
			gap.out = 2000;
			gap.soon = 0;
			gap.hidden = true;
			gap.hurts = false;
			TrapSystem::place(entityManager, PaperGapSprite, name, gap, worldState.getWorld().getBlockSize());
		} else if ((state <= 0 || state == 3) && placed != nullptr) {
			worldState.removeCharacter(*placed);
		}
		return ska::NodeValue{};
	});
	// The haunted cave (World/Haunt) : a room of its ghosts played from its seed
	Bind(m_builder, "haunt", [&worldState](int seed, int count, int x0, int y0, bool outlines, int painted, bool top) {
		worldState.haunt().start(static_cast<std::uint32_t>(seed), count, x0, y0, outlines, painted, top);
		return ska::NodeValue{};
	});
	Bind(m_builder, "hauntSolve", [&worldState]() {
		return ska::NodeValue{ worldState.haunt().solve() };
	});
	Bind(m_builder, "forget", [&worldState](const std::string& prefix) {
		worldState.forgetMaps(prefix);
		return ska::NodeValue{};
	});
	Bind(m_builder, "haunted", [&worldState]() {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.haunt().draw()) };
	});
	Bind(m_builder, "paintedAt", [&worldState](int x, int y) {
		const auto* painted = worldState.painted();
		return ska::NodeValue{ painted == nullptr || painted->painted(x, y) };
	});
	Bind(m_builder, "paintAt", [&worldState](int x, int y, int radius) {
		Sfx::play("brush_stroke", 0.6F);
		worldState.paintAt(x, y, static_cast<float>(radius));
		return ska::NodeValue{};
	});
	Bind(m_builder, "villagePainted", [&entityManager, &worldState]() {
		const auto player = worldState.playerPosition();
		if (!player) {
			return ska::NodeValue{ -ska::Integer{ 1 } };
		}
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.villagePainted(static_cast<int>((player->x + 24.F) / units::BlockLength), static_cast<int>((player->y + 24.F) / units::BlockLength))) };
	});
	Bind(m_builder, "village", [&worldState](int x, int y) {
		return ska::NodeValue{ worldState.inVillage(x, y) };
	});
	Bind(m_builder, "biome", [&worldState](int x, int y) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.biome(x, y)) };
	});
	Bind(m_builder, "journey", [&worldState](int width, int height, int scale) {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.journey(width, height, scale)) };
	});
	Bind(m_builder, "journeyMarks", [&worldState]() {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& mark : worldState.journeyMarks()) {
			result->push_back(ska::NodeValue{ std::make_shared<std::string>(mark) });
		}
		return ska::NodeValue{ std::move(result) };
	});
	Bind(m_builder, "paintedBlocks", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paintedBlocks()) };
	});
	Bind(m_builder, "blockFree", [&worldState](int x, int y) {
		const auto& world = worldState.getWorld();
		if (x < 0 || y < 0 || static_cast<std::size_t>(x) >= world.getBlocksX() || static_cast<std::size_t>(y) >= world.getBlocksY()) {
			return ska::NodeValue{ false };
		}
		// The physics : the walls (the solid parts of the tiles), the characters, where a character stands on the block (the
		// middle of its lower half : ska CollisionProfile::StandCells) ; the outline of the water on the edges of the block is
		// not inside
		const auto blockSize = static_cast<double>(world.getBlockSize());
		const auto margin = 2.;
		const auto box = cpBBNew(x * blockSize + blockSize / 4. + margin, y * blockSize + blockSize / 2. + margin,
			x * blockSize + 3. * blockSize / 4. - margin, (y + 1) * blockSize - margin);
		return ska::NodeValue{ !worldState.getSpace().shapeIn(box) };
	});

	Bind(m_builder, "wash", [&entityManager, &worldState, &handles](int season, const ska::NodeValue& of) {
		worldState.wash(season, CenterPosition(entityManager, Entity(handles, entityManager, of)));
		return ska::NodeValue{};
	});

	Bind(m_builder, "shake", [&worldState](int duration, int intensity) {
		worldState.getCamera().shake(static_cast<unsigned int>(std::max(0, duration)), intensity);
		return ska::NodeValue{};
	});


	m_builder.generate();
}

namespace {
	// The battle rules are scripts, and no script can be called during the step of another one : a native function that
	// needs them suspends the running script, does its work between the steps (at the next update) and gives its value
	// to the script then
	ska::NodeValue AfterStep(ska::scripting::ScriptVM& vm, std::function<ska::NodeValue()> work) {
		vm.suspendUntil([]() { return true; }, std::move(work));
		return ska::NodeValue{};
	}
}

PartyScriptModule::PartyScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "party") {
	(void) entityManager;
	(void) ged;

	Bind(m_builder, "addCreature", [&vm, &worldState](int id) {
		return AfterStep(vm, [&worldState, id]() {
		const auto dataFile = "./Data/Monsters/" + std::to_string(id) + ".ini";
		if (!ska::Assets::exists(dataFile)) {
			SLOG_STATIC(ska::LogLevel::Warn, GameScriptModule) << "Script : no data for the chromis " << id << " (" << dataFile << ")";
			return ska::NodeValue{ false };
		}
		auto details = ska::IniReader{ dataFile };
		// Level 1 (no experience) : its hit points at this level (battle rules)
		const auto hp = static_cast<unsigned int>(worldState.getBattleRules().maxHp(details.get<int>("BaseStats hp"), 1));

		// Saved in the team of the savegame, then shown in the team
		auto team = Team{ worldState.getSaveGame().getPathName() };
		auto member = TeamMember{};
		member.id = id;
		member.hp = static_cast<int>(hp);
		worldState.setBoxed(false);
		if (team.size() >= Team::MaxSize && Team::Box(worldState.getSaveGame().getPathName()).add(member).has_value()) {
			worldState.setBoxed(true);
			worldState.carnetSyncTeam();
			return ska::NodeValue{ true };
		}
		if (!team.add(member).has_value()) {
			SLOG_STATIC(ska::LogLevel::Warn, GameScriptModule) << "Script : the team and the PC are full, the chromis " << id << " is not added";
			return ska::NodeValue{ false };
		}
		worldState.carnetSyncTeam();
		return ska::NodeValue{ true };
		});
	});

	Bind(m_builder, "move", [&worldState](int from, int to) {
		return ska::NodeValue{ Team{ worldState.getSaveGame().getPathName() }.move(from, to) };
	});

	Bind(m_builder, "hurt", [&vm, &worldState](int percent) {
		return AfterStep(vm, [&worldState, percent]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			const auto index = team.firstAble();
			if (index.has_value()) {
				auto creature = *team.member(*index);
				const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature.id) + ".ini" };
				const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
				auto& rules = worldState.getBattleRules();
				const auto most = rules.maxHp(data.get<int>("BaseStats hp"), rules.level(creature.experience, needed));
				creature.hp = std::max(1, creature.hp - std::max(1, most * percent / 100));
				team.setMember(*index, creature);
			}
			return ska::NodeValue{};
		});
	});

	Bind(m_builder, "strike", [&vm, &worldState](int percent) {
		return AfterStep(vm, [&worldState, percent]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			const auto index = team.firstAble();
			if (index.has_value()) {
				auto creature = *team.member(*index);
				const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature.id) + ".ini" };
				const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
				auto& rules = worldState.getBattleRules();
				const auto most = rules.maxHp(data.get<int>("BaseStats hp"), rules.level(creature.experience, needed));
				// (The last one standing keeps a breath)
				auto standing = 0;
				for (auto i = 0; i < static_cast<int>(team.size()); i++) {
					standing += team.member(i)->hp > 0 ? 1 : 0;
				}
				creature.hp = std::max(standing > 1 ? 0 : 1, creature.hp - std::max(1, most * percent / 100));
				team.setMember(*index, creature);
			}
			return ska::NodeValue{};
		});
	});

	Bind(m_builder, "release", [&worldState](int index) {
		return ska::NodeValue{ Team{ worldState.getSaveGame().getPathName() }.remove(index) };
	});

	Bind(m_builder, "boxed", [&worldState]() { return ska::NodeValue{ worldState.boxed() }; });
	Bind(m_builder, "boxSize", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(Team::Box(worldState.getSaveGame().getPathName()).size()) };
	});
	Bind(m_builder, "size", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(Team{ worldState.getSaveGame().getPathName() }.size()) };
	});

	Bind(m_builder, "setLevel", [&vm, &worldState](int index, int level) {
		return AfterStep(vm, [&worldState, index, level]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			auto creature = team.member(index);
			if (!creature.has_value() || level < 1 || level > 100) {
				return ska::NodeValue{ false };
			}
			auto& rules = worldState.getBattleRules();
			const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" };
			const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
			creature->experience = rules.levelExperience(level, needed);
			// The first moves it learns, none forgotten for a later one (a player who says no ; the latest ones : a new chromis)
			auto learned = LearnableSkills(data);
			std::stable_sort(learned.begin(), learned.end(), [](const LearnableSkill& a, const LearnableSkill& b) { return a.level < b.level; });
			// (But the ones of the level 1, the first to be forgotten, once there are others)
			const auto others = std::count_if(learned.begin(), learned.end(), [level](const LearnableSkill& s) { return s.level > 1 && s.level <= level; });
			if (others >= MovesetSize) {
				learned.erase(std::remove_if(learned.begin(), learned.end(), [](const LearnableSkill& s) { return s.level <= 1; }), learned.end());
			}
			creature->skills.clear();
			for (const auto& skill : learned) {
				if (skill.level <= level && creature->skills.size() < static_cast<std::size_t>(MovesetSize)) {
					creature->skills.push_back(skill.index);
				}
			}
			// (Its file keeps the slots it is not given : none there)
			creature->skills.resize(static_cast<std::size_t>(MovesetSize), -1);
			creature->hp = rules.maxHp(data.exists("BaseStats hp") ? data.get<int>("BaseStats hp") : 10, level);
			team.setMember(index, *creature);
			return ska::NodeValue{ true };
		});
	});
	Bind(m_builder, "speciesOf", [](int id) {
		const auto file = "./Data/Monsters/" + std::to_string(id) + ".ini";
		if (!ska::Assets::exists(file)) {
			return ska::NodeValue{ std::make_shared<std::string>() };
		}
		const auto data = ska::IniReader{ file };
		return ska::NodeValue{ std::make_shared<std::string>(data.exists("Description name") ? data.get<std::string>("Description name") : std::string{}) };
	});
	Bind(m_builder, "hasType", [&worldState](int index, const std::string& typeValue) {
		const auto creature = Team{ worldState.getSaveGame().getPathName() }.member(index);
		if (!creature.has_value()) {
			return ska::NodeValue{ false };
		}
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" };
		const auto is = [&data, type = typeValue](const std::string& key) { return data.exists(key) && data.get<std::string>(key) == type; };
		return ska::NodeValue{ is("Description type1") || is("Description type2") };
	});
	Bind(m_builder, "species", [&worldState](int index) {
		const auto creature = Team{ worldState.getSaveGame().getPathName() }.member(index);
		if (!creature.has_value()) {
			return ska::NodeValue{ std::make_shared<std::string>() };
		}
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" };
		return ska::NodeValue{ std::make_shared<std::string>(data.exists("Description name") ? data.get<std::string>("Description name") : std::to_string(creature->id)) };
	});

	Bind(m_builder, "hp", [&worldState](int index) {
		const auto creature = Team{ worldState.getSaveGame().getPathName() }.member(index);
		return ska::NodeValue{ static_cast<ska::Integer>(creature.has_value() ? creature->hp : 0) };
	});

	Bind(m_builder, "skills", [&vm, &worldState](int index) {
		return AfterStep(vm, [&worldState, index]() {
			auto names = std::make_shared<ska::NodeValueArrayRaw>();
			const auto creature = Team{ worldState.getSaveGame().getPathName() }.member(index);
			if (creature.has_value()) {
				const auto learnable = LearnableSkills(ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" });
				for (const auto skill : TeamMoveset(worldState, index)) {
					const auto found = std::find_if(learnable.begin(), learnable.end(), [skill](const LearnableSkill& s) { return s.index == skill; });
					names->push_back(ska::NodeValue{ std::make_shared<std::string>(found != learnable.end() ? found->name : "?") });
				}
			}
			return ska::NodeValue{ ska::NodeValueArray{ std::move(names) } };
		});
	});

	Bind(m_builder, "learnable", [&vm, &worldState](int index, int from, int to) {
		return AfterStep(vm, [&worldState, index, from, to]() {
			auto skills = std::make_shared<ska::NodeValueArrayRaw>();
			const auto creature = Team{ worldState.getSaveGame().getPathName() }.member(index);
			if (creature.has_value()) {
				const auto known = TeamMoveset(worldState, index);
				for (const auto skill : LearnedBetween(ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" }, from, to, known)) {
					skills->push_back(ska::NodeValue{ static_cast<ska::Integer>(skill) });
				}
			}
			return ska::NodeValue{ ska::NodeValueArray{ std::move(skills) } };
		});
	});

	Bind(m_builder, "skillName", [&worldState](int index, int skill) {
		const auto creature = Team{ worldState.getSaveGame().getPathName() }.member(index);
		auto name = std::string{};
		if (creature.has_value()) {
			for (const auto& s : LearnableSkills(ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" })) {
				if (s.index == skill) {
					name = s.name;
				}
			}
		}
		return ska::NodeValue{ std::make_shared<std::string>(name) };
	});

	Bind(m_builder, "learn", [&vm, &worldState](int index, int skill, int slot) {
		return AfterStep(vm, [&worldState, index, skill, slot]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			auto creature = team.member(index);
			if (!creature.has_value()) {
				return ska::NodeValue{ false };
			}
			creature->skills = TeamMoveset(worldState, index);
			if (std::find(creature->skills.begin(), creature->skills.end(), skill) != creature->skills.end()) {
				return ska::NodeValue{ false };
			}
			if (slot < 0) {
				if (static_cast<int>(creature->skills.size()) >= MovesetSize) {
					return ska::NodeValue{ false };
				}
				creature->skills.push_back(skill);
			} else if (slot < static_cast<int>(creature->skills.size())) {
				creature->skills[static_cast<std::size_t>(slot)] = skill;
			} else {
				return ska::NodeValue{ false };
			}
			team.setMember(index, *creature);
			SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Team : the chromis " << index << " learns the skill " << skill << (slot >= 0 ? " instead of the slot " + std::to_string(slot) : std::string{});
			return ska::NodeValue{ true };
		});
	});

	Bind(m_builder, "level", [&vm, &worldState](int index) {
		return AfterStep(vm, [&worldState, index]() {
			const auto creature = Team{ worldState.getSaveGame().getPathName() }.member(index);
			if (!creature.has_value()) {
				return ska::NodeValue{ ska::Integer{ 0 } };
			}
			const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" };
			const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
			return ska::NodeValue{ static_cast<ska::Integer>(worldState.getBattleRules().level(creature->experience, needed)) };
		});
	});

	Bind(m_builder, "heal", [&vm, &worldState](int index, int amount) {
		return AfterStep(vm, [&worldState, index, amount]() {
			HealTeamMember(worldState.getSaveGame().getPathName(), index, amount, worldState.getBattleRules());
			return ska::NodeValue{};
		});
	});

	// A chromis that crossed the page : how much of it is still a sketch (Tomes.h : the steps left, 0 : none)
	Bind(m_builder, "sketch", [&worldState](int index) {
		const auto team = Team{ worldState.getSaveGame().getPathName() };
		if (!team.member(index)) {
			return ska::NodeValue{ ska::Integer{ 0 } };
		}
		const auto member = ska::IniReader{ team.path(index) };
		return ska::NodeValue{ static_cast<ska::Integer>(member.exists("Sketch left") ? std::max(0, member.get<int>("Sketch left")) : 0) };
	});

	Bind(m_builder, "repaint", [&worldState](int index, int steps) {
		const auto team = Team{ worldState.getSaveGame().getPathName() };
		if (!team.member(index)) {
			return ska::NodeValue{ ska::Integer{ 0 } };
		}
		auto member = ska::IniReader{ team.path(index) };
		if (!member.exists("Sketch left")) {
			return ska::NodeValue{ ska::Integer{ 0 } };
		}
		const auto left = std::max(0, member.get<int>("Sketch left") - std::max(0, steps));
		member.set("Sketch left", left);
		member.save(team.path(index));
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Team : the chromis " << index << " repainted, " << left << " steps left of its sketch";
		return ska::NodeValue{ static_cast<ska::Integer>(left) };
	});

	// The blessing of a faction (the Tomes) : one a chromis, sworn in its land ; its skill unleashed by its first bond call of a battle
	Bind(m_builder, "blessing", [&worldState](int index) {
		const auto team = Team{ worldState.getSaveGame().getPathName() };
		if (!team.member(index)) {
			return ska::NodeValue{ std::make_shared<std::string>() };
		}
		const auto member = ska::IniReader{ team.path(index) };
		return ska::NodeValue{ std::make_shared<std::string>(member.exists("Blessing land") ? member.get<std::string>("Blessing land") : std::string{}) };
	});

	Bind(m_builder, "bless", [&worldState](int index, const std::string& land, const std::string& skill) {
		const auto team = Team{ worldState.getSaveGame().getPathName() };
		if (!team.member(index) || land.empty() || skill.empty() || !ska::Assets::exists("./Data/Skills/" + skill + ".ini")) {
			return ska::NodeValue{ false };
		}
		auto member = ska::IniReader{ team.path(index) };
		if (member.exists("Blessing land") && !member.get<std::string>("Blessing land").empty()) {
			return ska::NodeValue{ false };
		}
		member.set("Blessing land", land);
		member.set("Blessing skill", skill);
		member.save(team.path(index));
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Team : the chromis " << index << " is blessed by " << land << " (" << skill << ")";
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "evolution", [&vm, &worldState](int index, int level) {
		return ska::NodeValue{ static_cast<ska::Integer>(TeamEvolution(worldState, index, level)) };
	});

	Bind(m_builder, "evolve", [&vm, &worldState](int index, int into) {
		return AfterStep(vm, [&worldState, index, into]() { return ska::NodeValue{ EvolveTeamMember(worldState, index, into) }; });
	});


	m_builder.generate();
}

InterfaceScriptModule::InterfaceScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "interface") {
	(void) entityManager;
	(void) ged;
	(void) worldState;

	Bind(m_builder, "hideInterface", [&ged](bool hidden) {
		auto event = InterfaceEvent{};
		event.hidden = hidden;
		ged.ska::Observable<InterfaceEvent>::notifyObservers(event);
		return ska::NodeValue{};
	});
	Bind(m_builder, "word", [](const std::string& key) {
		return ska::NodeValue{ std::make_shared<std::string>(packs::Word(key)) };
	});

	m_builder.generate();
}

BattleScriptModule::~BattleScriptModule() = default;

BattleScriptModule::BattleScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "battle"),
	m_wild(std::make_unique<WildCreatures>(entityManager)) {

	// The wild chromis on the map : "<monster> <level> <block x> <block y> <attitude>" each
	Bind(m_builder, "wild", [this, &entityManager, &worldState]() {
		auto lines = std::make_shared<ska::NodeValueArrayRaw>();
		const auto blockSize = static_cast<float>(worldState.getWorld().getBlockSize());
		for (const auto entity : m_wild->getEntities()) {
			if (!entityManager.hasComponent<ska::PositionComponent>(entity) || !entityManager.hasComponent<FightComponent>(entity)) {
				continue;
			}
			const auto& position = entityManager.getComponent<ska::PositionComponent>(entity);
			const auto& fight = entityManager.getComponent<FightComponent>(entity);
			const auto& wild = entityManager.getComponent<WildCreatureComponent>(entity);
			lines->push_back(ska::NodeValue{ std::make_shared<std::string>(std::to_string(fight.opponentScriptId) + " " + std::to_string(fight.level) + " " +
				std::to_string(std::lround(static_cast<float>(position.x) / blockSize)) + " " + std::to_string(std::lround(static_cast<float>(position.y) / blockSize)) + " " +
				Bearing(AttitudeName(wild.attitude), wild.grade, wild.pack, wild.lair)) });
		}
		return ska::NodeValue{ std::move(lines) };
	});

	// A wild chromis arrives near the player now (flying in, out of a hideout, walking in)
	Bind(m_builder, "spawnWild", [&worldState](int monster, int level) {
		return ska::NodeValue{ worldState.wildlife().spawnWild(monster, level) };
	});
	Bind(m_builder, "guard", [&worldState](int monster, int level, const std::string& grade, int x, int y) {
		worldState.wildlife().guard(monster, level, grade, { x, y });
		return ska::NodeValue{};
	});
	Bind(m_builder, "guardLair", [&worldState](int monster, int level, const std::string& grade, int x, int y, const std::string& lair) {
		worldState.wildlife().guard(monster, level, grade, { x, y }, lair);
		return ska::NodeValue{};
	});
	Bind(m_builder, "guarded", [&worldState](const std::string& lair) {
		return ska::NodeValue{ worldState.wildlife().guarded(lair) };
	});
	Bind(m_builder, "ambush", [&worldState](int monster, int level, const std::string& grade, const std::string& attitude, int x, int y) {
		worldState.wildlife().ambush(monster, level, grade, attitude, { x, y });
		return ska::NodeValue{};
	});
	Bind(m_builder, "wildIn", [&worldState](int x, int y, int width, int height) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.wildlife().wildIn({ x, y, width, height })) };
	});
	Bind(m_builder, "waitClear", [&vm, &worldState](int xValue, int yValue, int width, int height) {
		const auto blocks = ska::Rectangle{ xValue, yValue, width, height };
		const auto map = worldState.getMapName();
		// 1 : clear, -1 : the team beaten, the player gone
		const auto state = [&worldState, blocks, map]() {
			if (worldState.battleStage() != nullptr) {
				return 0;
			}
			const auto player = worldState.playerPosition();
			const auto x = player ? static_cast<int>(std::lround(player->x / units::BlockLength)) : -1, y = player ? static_cast<int>(std::lround(player->y / units::BlockLength)) : -1;
			// (In its walls : in a doorway, it is out)
			if (worldState.getMapName() != map || x <= blocks.x || y <= blocks.y || x >= blocks.x + blocks.w - 1 || y >= blocks.y + blocks.h - 1
				|| !Team{ worldState.getSaveGame().getPathName() }.firstAble().has_value()) {
				return -1;
			}
			return worldState.wildlife().wildIn(blocks) == 0 ? 1 : 0;
		};
		vm.suspendUntil([state]() { return state() != 0; }, [state]() { return ska::NodeValue{ state() == 1 }; });
		return ska::NodeValue{};
	});
	Bind(m_builder, "spawnGraded", [&worldState](int monster, int level, const std::string& grade) {
		return ska::NodeValue{ worldState.wildlife().spawnWild(monster, level, grade) };
	});

	// The arrivals (Data/Battle/arrivals.miniska) : the script does not wait, the wild chromis is there once arrived
	Bind(m_builder, "land", [&worldState](int monster, int level, const std::string& attitude, int x, int y, int stay) {
		return ska::NodeValue{ worldState.wildlife().land(monster, level, attitude, { x, y }, stay) };
	});
	Bind(m_builder, "emerge", [&worldState](int monster, int level, const std::string& attitude, int hideoutX, int hideoutY, int x, int y, int rustle, const std::string& effect) {
		return ska::NodeValue{ worldState.wildlife().emerge(monster, level, attitude, { hideoutX, hideoutY }, { x, y }, rustle, effect) };
	});
	Bind(m_builder, "drop", [&worldState](int monster, int level, const std::string& attitude, int leavesX, int leavesY, int x, int y, int rustle) {
		return ska::NodeValue{ worldState.wildlife().drop(monster, level, attitude, { leavesX, leavesY }, { x, y }, rustle) };
	});
	Bind(m_builder, "music", [&worldState](const std::string& name) {
		worldState.nextBattleMusic(name);
		return ska::NodeValue{};
	});
	Bind(m_builder, "difficulty", [&worldState](int level) {
		worldState.getBattleRules().setDifficulty(level);
		return ska::NodeValue{};
	});
	Bind(m_builder, "walkIn", [&worldState](int monster, int level, const std::string& attitude) {
		return ska::NodeValue{ worldState.wildlife().walkIn(monster, level, attitude) };
	});

	// A battle against wild chromis (the first one, and the others of its group), the script waits for its end
	auto prepareBattle = [&vm, &entityManager, &ged, &worldState](const std::vector<std::pair<int, unsigned int>>& monsters, bool canFlee, Grade grade = Grade::Ordinary, std::optional<ska::Point<int>> from = std::nullopt) {
		if (worldState.battleStage() != nullptr) {
			SLOG_STATIC(ska::LogLevel::Error, GameScriptModule) << "Script : a battle cannot start during a battle";
			return false;
		}
		if (monsters.empty()) {
			throw std::runtime_error("a battle needs at least one wild chromis");
		}
		for (const auto& [monster, level] : monsters) {
			if (!ska::Assets::exists("./Data/Monsters/" + std::to_string(monster) + ".ini")) {
				throw std::runtime_error("no data for the chromis " + std::to_string(monster) + " (Data/Monsters)");
			}
		}
		const auto* trainer = worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
		if (trainer == nullptr || !entityManager.hasComponent<ska::PositionComponent>(*trainer)) {
			throw std::runtime_error("a battle needs the player on the map");
		}

		// The wild chromis appears near the player (3 blocks on its right : the chromis of the player appears between them ;
		// not free, a wall, the water, a character : on another side, a little nearer or farther)
		const auto blockSize = static_cast<int>(worldState.getWorld().getBlockSize());
		const auto& position = entityManager.getComponent<ska::PositionComponent>(*trainer);
		const auto monster = monsters.front().first;
		const auto px = static_cast<int>(position.x) / blockSize;
		const auto py = static_cast<int>(position.y) / blockSize;
		auto place = ska::Point<int>{ px + 3, py };
		// (From a block : what stood there is what is fought)
		if (from) {
			place = *from;
		}
		for (const auto distance : { 3, 2, 4 }) {
			auto found = from.has_value();
			if (found) {
				break;
			}
			for (const auto& side : { ska::Point<int>{ 1, 0 }, ska::Point<int>{ -1, 0 }, ska::Point<int>{ 0, 1 }, ska::Point<int>{ 0, -1 } }) {
				if (worldState.freeBlock(px + side.x * distance, py + side.y * distance)) {
					place = { px + side.x * distance, py + side.y * distance };
					found = true;
					break;
				}
			}
			if (found) {
				break;
			}
		}
		const auto opponent = CustomEntityManager::createMovingCharacterNG(entityManager, worldState.getSpace(), place, monster, blockSize);
		// Its grade : bigger (its stats : StateFight)
		if (grade != Grade::Ordinary && entityManager.hasComponent<ska::GraphicComponent>(opponent)) {
			auto& graphic = entityManager.getComponent<ska::GraphicComponent>(opponent);
			graphic.effect.scaleX = graphic.effect.scaleY = static_cast<float>(worldState.getBattleRules().gradeScale(GradeName(grade))) / 100.F;
		}
		auto fight = FightComponent{};
		fight.grade = grade;
		fight.level = monsters.front().second < 1 ? 1 : monsters.front().second;
		fight.opponentScriptId = monster;
		fight.companions.assign(monsters.begin() + 1, monsters.end());
		fight.canFlee = canFlee;
		entityManager.addComponent<FightComponent>(opponent, std::move(fight));

		if (!StartBattle(entityManager, ged, worldState, *trainer, opponent)) {
			// No chromis of the team can fight : no battle, lost
			worldState.removeCharacter(opponent);
			return false;
		}
		return true;
	};
	// The script goes on once the battle is over (the battle counter changed), with its result
	const auto startBattle = [&vm, &worldState, prepareBattle](const std::vector<std::pair<int, unsigned int>>& monsters, bool canFlee, Grade grade = Grade::Ordinary) {
		const auto battles = worldState.battles();
		if (!prepareBattle(monsters, canFlee, grade)) {
			return ska::NodeValue{ false };
		}
		vm.suspendUntil([&worldState, battles]() { return worldState.battles() != battles; },
			[&worldState]() { return ska::NodeValue{ worldState.lastBattleWon() }; });
		return ska::NodeValue{};
	};

	Bind(m_builder, "start", [startBattle](int monster, int level) {
		return startBattle({ { monster, static_cast<unsigned int>(level < 1 ? 1 : level) } }, true);
	});

	// (The rules of the grade are scripts : called out of the step of this one, then the battle is waited for)
	const auto startGraded = [&vm, prepareBattle, &worldState](std::vector<ska::NodeValue> params) {
		const auto from = params.size() > 4 ? std::make_optional(ska::Point<int>{ ToInt(params[3]), ToInt(params[4]) }) : std::nullopt;
		const auto grade = GradeFromName(ToString(params[2]));
		const auto monster = ToInt(params[0]);
		const auto base = ToInt(params[1]);
		if (!ska::Assets::exists("./Data/Monsters/" + std::to_string(monster) + ".ini")) {
			throw std::runtime_error("no data for the chromis " + std::to_string(monster) + " (Data/Monsters)");
		}
		const auto battles = std::make_shared<std::optional<int>>();
		const auto none = std::make_shared<bool>(false);
		vm.suspendUntil([=, &worldState]() {
			if (*none) {
				return true;
			}
			if (!battles->has_value()) {
				const auto level = base + worldState.getBattleRules().gradeLevel(GradeName(grade));
				*battles = worldState.battles();
				*none = !prepareBattle({ { monster, static_cast<unsigned int>(std::clamp(level, 1, 100)) } }, true, grade, from);
				return *none;
			}
			return worldState.battles() != **battles;
		}, [none, &worldState]() { return ska::NodeValue{ !*none && worldState.lastBattleWon() }; });
		return ska::NodeValue{};
	};
	m_builder.bindField("startGraded", startGraded);
	m_builder.bindField("startFrom", startGraded);
	// The battle is over, its outro too (the map can change : Map.teleport) : the script waits until then
	Bind(m_builder, "waitOver", [&vm, &worldState]() {
		if (worldState.battleStage() != nullptr) {
			vm.suspendUntil([&worldState]() { return worldState.battleStage() == nullptr; });
		}
		return ska::NodeValue{};
	});

	// (The tools : the chromis of the player played by the keys in the battle going on, not by the AI of SAD_BATTLE_AUTOPLAY)
	Bind(m_builder, "keys", [&entityManager, &worldState](bool on) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || !entityManager.hasComponent<FighterComponent>(stage->player)) {
			return ska::NodeValue{ false };
		}
		entityManager.getComponent<FighterComponent>(stage->player).controlledByAI = !on;
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "startWith", [startBattle](const ska::NodeValue& monstersValue, const ska::NodeValue& levelsValue, bool canFlee) {
		const auto& monsters = monstersValue.nodeval<ska::NodeValueArray>();
		const auto& levels = levelsValue.nodeval<ska::NodeValueArray>();
		if (monsters == nullptr || levels == nullptr || monsters->size() != levels->size()) {
			throw std::runtime_error("Battle.startWith : one level for each chromis");
		}
		auto group = std::vector<std::pair<int, unsigned int>>{};
		for (std::size_t index = 0; index < monsters->size(); index++) {
			const auto level = (*levels)[index].nodeval<ska::Integer>();
			group.emplace_back(static_cast<int>((*monsters)[index].nodeval<ska::Integer>()), static_cast<unsigned int>(level < 1 ? 1 : level));
		}
		return startBattle(group, canFlee);
	});

	// (The tools : a fighter of the battle going on, its middle at a pixel ; 0 the player's, 1 the first wild one)
	Bind(m_builder, "put", [&entityManager, &worldState](int fighterValue, int x, int y) {
		auto* stage = worldState.battleStage();
		const auto index = static_cast<std::size_t>(std::max(0, fighterValue));
		if (stage == nullptr || index >= stage->fighters.size() || !entityManager.hasComponent<ska::PositionComponent>(stage->fighters[index]) || !entityManager.hasComponent<ska::HitboxComponent>(stage->fighters[index])) {
			return ska::NodeValue{ false };
		}
		const auto fighter = stage->fighters[index];
		const auto& position = entityManager.getComponent<ska::PositionComponent>(fighter);
		const auto middle = ska::PositionComponent::getCenterPosition(position, entityManager.getComponent<ska::HitboxComponent>(fighter));
		CustomEntityManager::place(entityManager, worldState.getSpace(), fighter,
			ska::Point<float>{ static_cast<float>(position.x) + static_cast<float>(x) - middle.x, static_cast<float>(position.y) + static_cast<float>(y) - middle.y });
		return ska::NodeValue{ true };
	});
	Bind(m_builder, "battles", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.battles()) };
	});

	Bind(m_builder, "lastWon", [&worldState]() {
		return ska::NodeValue{ worldState.lastBattleWon() };
	});

	Bind(m_builder, "lastFled", [&worldState]() {
		return ska::NodeValue{ worldState.lastBattleFled() };
	});

	// A message of the battle (the dialog window) : the script waits until the player closes it. With SAD_BATTLE_AUTOPLAY
	// (nobody plays), it closes by itself after a moment, as if the action key was pressed
	Bind(m_builder, "message", [&vm, &ged](const std::string& text) {
		auto closed = std::make_shared<bool>(false);
		ShowDialog(ged, text, 4, false, [closed](bool) { *closed = true; });
		static const auto autoplay = std::getenv("SAD_BATTLE_AUTOPLAY") != nullptr;
		const auto shownAt = ska::TimeUtils::getTicks();
		auto pressed = std::make_shared<bool>(false);
		vm.suspendUntil([closed, shownAt, pressed]() {
			if (autoplay && !*closed && !*pressed && ska::TimeUtils::getTicks() - shownAt >= 1500) {
				*pressed = true;
				ska::DevConsole::get().press("Return", 2);
			}
			return *closed;
		});
		return ska::NodeValue{};
	});

	// The same, over the scene : the interface of the battle stays seen under it (the lesson of the clashes)
	Bind(m_builder, "aside", [&vm, &ged](const std::string& text) {
		auto closed = std::make_shared<bool>(false);
		ShowDialog(ged, text, 4, false, [closed](bool) { *closed = true; }, true);
		static const auto autoplay = std::getenv("SAD_BATTLE_AUTOPLAY") != nullptr;
		const auto shownAt = ska::TimeUtils::getTicks();
		auto pressed = std::make_shared<bool>(false);
		vm.suspendUntil([closed, shownAt, pressed]() {
			if (autoplay && !*closed && !*pressed && ska::TimeUtils::getTicks() - shownAt >= 1500) {
				*pressed = true;
				ska::DevConsole::get().press("Return", 2);
			}
			return *closed;
		});
		return ska::NodeValue{};
	});

	// A banner over the battle going on (big text in the middle of the screen) ; nothing out of a battle
	Bind(m_builder, "announce", [&worldState](const std::string& text) {
		if (auto* stage = worldState.battleStage(); stage != nullptr) {
			stage->announce(text);
		}
		return ska::NodeValue{};
	});

	// The scene of an evolution : the script waits for its end
	Bind(m_builder, "evolve", [&vm, &worldState](int index, int into) {
		auto* stage = worldState.battleStage();
		const auto member = Team{ worldState.getSaveGame().getPathName() }.member(index);
		if (stage == nullptr || !member.has_value()) {
			return ska::NodeValue{ false };
		}
		stage->evolution = BattleEvolution{};
		stage->evolution.active = true;
		stage->evolution.from = member->id;
		stage->evolution.to = into;
		vm.suspendUntil([&worldState]() {
			const auto* current = worldState.battleStage();
			return current == nullptr || current->evolution.time >= BattleEvolution::Duration;
		}, []() { return ska::NodeValue{ true }; });
		return ska::NodeValue{};
	});

	Bind(m_builder, "item", [&worldState](int number) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight || stage->turn.active()) {
			return ska::NodeValue{ false };
		}
		stage->itemRequested = number;
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "fillBond", [&worldState]() {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight) {
			return ska::NodeValue{ false };
		}
		stage->bond = BattleStage::BondFull;
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "switchTo", [&worldState](int index) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight || stage->turn.active()) {
			return ska::NodeValue{ false };
		}
		stage->switchRequested = index;
		return ska::NodeValue{ true };
	});

	// The arena of the master turns against the player (its second phase : Data/Battle/steps.miniska turn) : waves of zones painted
	// near the chromis of the player, struck by a skill (Data/Skills/<skill>.ini) of the master. "" : over
	Bind(m_builder, "arena", [&worldState](const std::string& skill, int period, int warning, int radius, int count) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight) {
			return ska::NodeValue{ false };
		}
		stage->hazards.clear();
		stage->arenaTurn = ArenaRules{};
		if (skill.empty()) {
			return ska::NodeValue{ true };
		}
		SkillFactory::Load(stage->arenaTurn.skill, "./Data/Skills/" + skill + ".ini", worldState.getWorld().getBlockSize());
		if (stage->arenaTurn.skill.name.empty()) {
			return ska::NodeValue{ false };
		}
		stage->arenaTurn.period = static_cast<unsigned int>(std::max(500, period));
		stage->arenaTurn.warning = static_cast<unsigned int>(std::max(200, warning));
		stage->arenaTurn.radius = static_cast<float>(std::max(8, radius));
		stage->arenaTurn.count = std::max(1, count);
		stage->arenaTurn.next = stage->arenaTurn.period / 2;
		stage->arenaTurn.on = true;
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "clashFloor", [&worldState](int percent) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr) {
			return ska::NodeValue{ false };
		}
		stage->clashFloor = std::max(0, std::min(99, percent));
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "cast", [&worldState](int side, const std::string& skill) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight || stage->turn.active() || (side != 0 && side != 1)) {
			return ska::NodeValue{ false };
		}
		auto loaded = SkillDescriptor{};
		SkillFactory::Load(loaded, "./Data/Skills/" + skill + ".ini", worldState.getWorld().getBlockSize());
		if (loaded.name.empty()) {
			return ska::NodeValue{ false };
		}
		stage->castSkill = loaded;
		stage->castSide = side;
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "clashAt", [&worldState](int percent) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr) {
			return ska::NodeValue{ false };
		}
		stage->clashAt = std::max(0, std::min(99, percent));
		return ska::NodeValue{ true };
	});

	Bind(m_builder, "clash", [&worldState]() {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight || stage->turn.active()) {
			return ska::NodeValue{ false };
		}
		stage->clashRequested = true;
		return ska::NodeValue{ true };
	});
	Bind(m_builder, "fillBond", [&worldState]() {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight) {
			return ska::NodeValue{ false };
		}
		stage->bond = BattleStage::BondFull;
		return ska::NodeValue{ true };
	});

	m_builder.generate();
}

SaveScriptModule::SaveScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "save") {
	(void) ged;

	Bind(m_builder, "save", [&entityManager, &worldState]() {
		const auto* trainer = worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
		if (trainer == nullptr || !entityManager.hasComponent<ska::PositionComponent>(*trainer)) {
			return ska::NodeValue{ false };
		}
		worldState.saveGame();
		return ska::NodeValue{ true };
	});
	// The Tomes (Data/Tomes.h)
	Bind(m_builder, "tome", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(tomes::Number(worldState.getSaveGame().getPathName())) };
	});
	Bind(m_builder, "bondSlots", [&worldState]() {
		return ska::NodeValue{ static_cast<ska::Integer>(tomes::Slots(tomes::Current(), tomes::Number(worldState.getSaveGame().getPathName()))) };
	});
	Bind(m_builder, "turnPage", [&entityManager, &worldState](const ska::NodeValue& bondedValue, int baseline) {
		const auto& list = bondedValue.nodeval<ska::NodeValueArray>();
		const auto save = worldState.getSaveGame().getPathName();
		auto bonded = std::vector<int>{};
		for (std::size_t k = 0; list != nullptr && k < list->size(); k++) {
			bonded.push_back(static_cast<int>((*list)[k].nodeval<ska::Integer>()));
		}
		const auto* trainer = worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
		if (bonded.empty() || static_cast<int>(bonded.size()) > tomes::Slots(tomes::Current(), tomes::Number(save))
			|| trainer == nullptr || !entityManager.hasComponent<ska::PositionComponent>(*trainer)) {
			return ska::NodeValue{ false };
		}
		worldState.saveGame();
		if (!tomes::Ask(save, bonded, baseline)) {
			return ska::NodeValue{ false };
		}
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Save : the page of " << save << " turned : the game starts again";
		auto error = std::string{};
		RestartInSave(save, error);
		SLOG_STATIC(ska::LogLevel::Error, GameScriptModule) << "Save : " << error;
		return ska::NodeValue{ true };
	});
	// The tools : the save kept aside under a name, put back and read again in place (a clean state for each case)
	Bind(m_builder, "snapshot", [&worldState](const std::string& name) {
		return ska::NodeValue{ worldState.snapshot(name) };
	});
	Bind(m_builder, "restore", [&vm, &worldState](const std::string& name) {
		if (!worldState.restore(name)) {
			return ska::NodeValue{ false };
		}
		// (Its chunks' characters at the next step : the script waits for them)
		vm.suspendUntil([&worldState]() { return !worldState.restoring(); }, []() { return ska::NodeValue{ true }; });
		return ska::NodeValue{};
	});

	m_builder.generate();
}

InventoryScriptModule::InventoryScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "inventory") {
	(void) entityManager;
	(void) ged;
	auto& bag = worldState.getBag();

	Bind(m_builder, "count", [&bag](int item) {
		return ska::NodeValue{ static_cast<ska::Integer>(bag.count(item)) };
	});
	Bind(m_builder, "items", [&bag]() {
		auto items = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto item : bag.items()) {
			items->push_back(ska::NodeValue{ static_cast<ska::Integer>(item) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(items) } };
	});
	Bind(m_builder, "description", [](int item) {
		const auto data = Bag::data(item);
		return ska::NodeValue{ std::make_shared<std::string>(data.has_value() ? data->description : "") };
	});
	Bind(m_builder, "add", [&bag](int item, int amount) {
		bag.add(item, amount);
		return ska::NodeValue{};
	});
	Bind(m_builder, "remove", [&bag](int item, int amount) {
		return ska::NodeValue{ bag.remove(item, amount) };
	});
	Bind(m_builder, "money", [&bag]() {
		return ska::NodeValue{ static_cast<ska::Integer>(bag.money()) };
	});
	Bind(m_builder, "earn", [&bag](int amount) {
		bag.earn(amount);
		return ska::NodeValue{};
	});
	Bind(m_builder, "pay", [&bag](int amount) {
		return ska::NodeValue{ bag.pay(amount) };
	});
	Bind(m_builder, "name", [](int itemValue) {
		const auto item = Bag::data(itemValue);
		return ska::NodeValue{ std::make_shared<std::string>(item.has_value() ? item->name : "") };
	});
	Bind(m_builder, "price", [](int itemValue) {
		const auto item = Bag::data(itemValue);
		return ska::NodeValue{ static_cast<ska::Integer>(item.has_value() ? item->price : 0) };
	});
	Bind(m_builder, "use", [&vm, &bag, &worldState](int item, int creature) {
		return AfterStep(vm, [&bag, &worldState, item, creature]() {
			return ska::NodeValue{ UseItem(worldState, bag, item, creature) };
		});
	});

	m_builder.generate();
}

GameScriptModules::GameScriptModules(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	dialog(vm, entityManager, ged, worldState),
	character(vm, entityManager, ged, worldState),
	map(vm, entityManager, ged, worldState),
	party(vm, entityManager, ged, worldState),
	interface(vm, entityManager, ged, worldState),
	battle(vm, entityManager, ged, worldState),
	save(vm, entityManager, ged, worldState),
	inventory(vm, entityManager, ged, worldState),
	carnet(vm, entityManager, ged, worldState),
	walker(vm, entityManager, ged, worldState),
	screen(vm, worldState),
	storage(vm, worldState),
	settings(vm, worldState),
	clash(vm, entityManager, worldState),
	audio(vm, ged, worldState) {
}

AudioScriptModule::AudioScriptModule(ska::scripting::ScriptVM& vm, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "audio") {
	Bind(m_builder, "sound", [this](const ska::NodeValue& nameValue) {
		const auto name = *nameValue.nodeval<ska::StringShared>();
		auto found = m_sounds.find(name);
		if (found == m_sounds.end()) {
			auto file = "./Sounds/" + name + ".wav";
			if (!ska::Assets::exists(file)) {
				file = "./Sounds/" + name + ".ogg";
			}
			if (!ska::Assets::exists(file)) {
				throw std::runtime_error("no sound \"" + name + "\" (Sounds/" + name + ".wav or .ogg)");
			}
			found = m_sounds.emplace(name, std::make_unique<ska::SDLSound>(file)).first;
		}
		SLOG_STATIC(ska::LogLevel::Debug, AudioScriptModule) << "Sound " << name;
		found->second->play(1.F);
		return ska::NodeValue{};
	});
	Bind(m_builder, "jingle", [&ged](const ska::NodeValue& nameValue) {
		const auto name = *nameValue.nodeval<ska::StringShared>();
		const auto file = Musics::jingle(name);
		if (file.empty()) {
			throw std::runtime_error("no jingle \"" + name + "\" (Music/Jingles/" + name + ".ogg)");
		}
		SLOG_STATIC(ska::LogLevel::Info, AudioScriptModule) << "Jingle " << name;
		auto music = ska::Music{ file };
		auto event = ska::SoundEvent{ &music, ska::SoundEventType::PLAY_JINGLE };
		ged.ska::Observable<ska::SoundEvent>::notifyObservers(event);
		return ska::NodeValue{};
	});
	Bind(m_builder, "music", [&worldState](const ska::NodeValue& nameValue) {
		const auto name = *nameValue.nodeval<ska::StringShared>();
		const auto file = name.empty() ? std::string{} : worldState.musics().named(name);
		if (!name.empty() && file.empty()) {
			throw std::runtime_error("no music \"" + name + "\" ([Music] of Data/Music/music.ini)");
		}
		worldState.playMusic(file);
		return ska::NodeValue{};
	});
	m_builder.generate();
}

CarnetScriptModule::CarnetScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "carnet") {
	(void) entityManager;
	(void) ged;
	Bind(m_builder, "stage", [&worldState](int species) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().stage(species)) };
	});
	Bind(m_builder, "count", [&worldState](int stage) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().count(static_cast<Carnet::Stage>(std::clamp(stage, 1, 3)))) };
	});
	Bind(m_builder, "species", [&worldState]() {
		auto species = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto id : worldState.getCarnet().species()) {
			species->push_back(ska::NodeValue{ static_cast<ska::Integer>(id) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(species) } };
	});
	// The notes of a species (0 : none) : the level of the zone it was seen first in, the highest level met, its battles
	Bind(m_builder, "zone", [&worldState](int species) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().entry(species).zone) };
	});
	Bind(m_builder, "highest", [&worldState](int species) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().entry(species).level) };
	});
	Bind(m_builder, "battles", [&worldState](int species) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().entry(species).fought) };
	});
	Bind(m_builder, "types", [](int species) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		const auto file = "./Data/Monsters/" + std::to_string(species) + ".ini";
		if (ska::Assets::exists(file)) {
			const auto data = ska::IniReader{ file };
			for (const auto* key : { "Description type1", "Description type2" }) {
				if (data.exists(key) && data.get<std::string>(key) != "none") {
					values->push_back(ska::NodeValue{ std::make_shared<std::string>(data.get<std::string>(key)) });
				}
			}
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	});
	Bind(m_builder, "claimed", [&worldState](const ska::NodeValue& reward) {
		return ska::NodeValue{ worldState.getCarnet().claimed(*reward.nodeval<ska::StringShared>()) };
	});
	Bind(m_builder, "claims", [&worldState](const ska::NodeValue& prefix) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& text : worldState.getCarnet().claims(*prefix.nodeval<ska::StringShared>())) {
			values->push_back(ska::NodeValue{ std::make_shared<std::string>(text) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	});
	Bind(m_builder, "claim", [&worldState](const ska::NodeValue& reward) {
		return ska::NodeValue{ worldState.getCarnet().claim(*reward.nodeval<ska::StringShared>()) };
	});
	Bind(m_builder, "see", [&worldState](int species) {
		worldState.carnetSee(species, 0);
		return ska::NodeValue{};
	});
	m_builder.generate();
}

WalkerScriptModule::WalkerScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "walker") {
	(void) ged;
	// Nothing without the development console : a game played does not walk by itself
	const auto order = [&vm, &worldState](const std::function<void(Walker&)>& give) {
		// (A page : its console is always there, ska.console)
		if (!ska::DevConsole::get().opened()) {
			throw std::runtime_error("Walker : only with the development console (SKA_CONSOLE, a web page)");
		}
		if (worldState.walker().busy()) {
			throw std::runtime_error("Walker : an order is already going on");
		}
		give(worldState.walker());
		vm.suspendUntil([&worldState]() { return !worldState.walker().busy(); }, [&worldState]() { return ska::NodeValue{ std::make_shared<std::string>(worldState.walker().answer()) }; });
		return ska::NodeValue{};
	};
	Bind(m_builder, "to", [order](int x, int y) {
		const auto block = ska::Point<int>{ x, y };
		return order([block](Walker& walker) { walker.to(block); });
	});
	Bind(m_builder, "use", [order](int x, int y, int side) {
		const auto block = ska::Point<int>{ x, y };
		return order([block, side](Walker& walker) { walker.use(block, side); });
	});
	Bind(m_builder, "useNamed", [order, &entityManager, &worldState](const std::string& name, int side) {
		const auto* entity = worldState.getEntityLocator().getEntityId(name);
		if (entity == nullptr || !entityManager.hasComponent<ska::PositionComponent>(*entity)) {
			throw std::runtime_error("Walker : no \"" + name + "\" on the map");
		}
		const auto& position = entityManager.getComponent<ska::PositionComponent>(*entity);
		const auto block = ska::Point<int>{ static_cast<int>(std::lround(static_cast<float>(position.x) / units::BlockLength)), static_cast<int>(std::lround(static_cast<float>(position.y) / units::BlockLength)) };
		return order([block, side](Walker& walker) { walker.use(block, side); });
	});
	Bind(m_builder, "settle", [order]() { return order([](Walker& walker) { walker.settle(); }); });
	Bind(m_builder, "way", [&worldState](int x, int y) {
		if (!ska::DevConsole::get().opened()) {
			throw std::runtime_error("Walker : only with the development console (SKA_CONSOLE, a web page)");
		}
		return ska::NodeValue{ std::make_shared<std::string>(worldState.walker().way({ x, y })) };
	});
	Bind(m_builder, "care", [&worldState](bool active) {
		worldState.walker().care(active);
		return ska::NodeValue{};
	});
	m_builder.generate();
}

ScreenScriptModule::ScreenScriptModule(ska::scripting::ScriptVM& vm, WorldState& worldState) :
	GameScriptModule(vm, "screen") {
	const auto screen = [&worldState]() -> Ui::ScreenModel& { return worldState.screenTarget(); };
	const auto node = [screen](Ui::NodeKind kind, const ska::NodeValue& parent) {
		auto made = Ui::ScreenNode{};
		made.kind = kind;
		made.parent = ToInt(parent);
		return made;
	};
	const auto add = [screen](Ui::ScreenNode made) {
		return ska::NodeValue{ static_cast<ska::Integer>(screen().add(std::move(made))) };
	};
	const auto box = [](const std::vector<ska::NodeValue>& params, std::size_t from) {
		return Ui::ScreenBox{ ToInt(params[from]), ToInt(params[from + 1]), ToInt(params[from + 2]), ToInt(params[from + 3]) };
	};
	const auto find = [screen](const ska::NodeValue& id, const std::function<void(Ui::ScreenNode&)>& change) {
		auto* found = screen().find(ToInt(id));
		if (found != nullptr) {
			change(*found);
		} else if (screen().active()) {
			throw std::runtime_error("no node " + std::to_string(ToInt(id)) + " on the screen");
		}
		return ska::NodeValue{};
	};

	Bind(m_builder, "open", [&vm, &worldState, screen]() {
		const auto size = worldState.getCamera().getScreenSize();
		const auto available = worldState.battleStage() == nullptr && !worldState.menuOpen();
		const auto opened = available && screen().open(vm.context().life, size.x, size.y);
		// (The tools read it)
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Screen : " << (opened ? "opened" : "not opened") << " by " << vm.context().name;
		return ska::NodeValue{ opened };
	});
	Bind(m_builder, "openBattle", [&vm, &worldState, screen]() {
		const auto size = worldState.getCamera().getScreenSize();
		return ska::NodeValue{ worldState.battleStage() != nullptr && screen().open(vm.context().life, size.x, size.y, true) };
	});
	Bind(m_builder, "limit", [screen](int time) {
		screen().limit(static_cast<unsigned int>(std::max(0, time)));
		return ska::NodeValue{};
	});
	Bind(m_builder, "track", [find](const ska::NodeValue& node, const std::string& name) {
		return find(node, [&name](Ui::ScreenNode& n) { n.track = name; });
	});
	Bind(m_builder, "hotkey", [find](const ska::NodeValue& item, int key) {
		return find(item, [key](Ui::ScreenNode& n) { n.hotkey = key; });
	});
	Bind(m_builder, "close", [screen]() { screen().close(); return ska::NodeValue{}; });
	Bind(m_builder, "width", [screen]() { return ska::NodeValue{ static_cast<ska::Integer>(screen().width()) }; });
	Bind(m_builder, "height", [screen]() { return ska::NodeValue{ static_cast<ska::Integer>(screen().height()) }; });
	Bind(m_builder, "push", [screen]() { screen().push(); return ska::NodeValue{}; });
	Bind(m_builder, "pop", [screen]() { screen().pop(); return ska::NodeValue{}; });
	Bind(m_builder, "clear", [screen]() { screen().clear(); return ska::NodeValue{}; });

	m_builder.bindField("fill", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Fill, params[0]);
		made.color = Ui::GamePalette().parse(ToString(params[1]));
		made.box = box(params, 2);
		return add(std::move(made));
	});
	m_builder.bindField("panel", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Panel, params[0]);
		made.image = ToString(params[1]);
		made.corner = ToInt(params[2]);
		made.alpha = std::clamp(ToInt(params[3]), 0, 255);
		made.box = box(params, 4);
		return add(std::move(made));
	});
	m_builder.bindField("item", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Item, params[0]);
		made.key = ToString(params[1]);
		made.image = ToString(params[2]);
		made.focusedImage = ToString(params[3]);
		made.corner = ToInt(params[4]);
		made.alpha = std::clamp(ToInt(params[5]), 0, 255);
		made.box = box(params, 6);
		return add(std::move(made));
	});
	Bind(m_builder, "text", [node, add](const ska::NodeValue& parent, const std::string& value, int size, const std::string& color, int outline, const std::string& align, int x, int y) {
		auto made = node(Ui::NodeKind::Text, parent);
		made.text = value;
		made.size = std::clamp(size, 6, 96);
		made.color = made.focusedColor = Ui::GamePalette().parse(color);
		made.outline = outline;
		made.align = align;
		if (made.align != "left" && made.align != "center" && made.align != "right") {
			throw std::runtime_error("\"" + made.align + "\" is not an alignment (left, center, right)");
		}
		made.box = Ui::ScreenBox{ x, y, 0, 0 };
		return add(std::move(made));
	});
	Bind(m_builder, "sprite", [node, add](const ska::NodeValue& parent, int monster, const ska::NodeValue& scale, int x, int y) {
		auto made = node(Ui::NodeKind::Sprite, parent);
		made.monster = monster;
		made.scale = static_cast<float>(scale.nodeval<double>());
		made.box = Ui::ScreenBox{ x, y, 0, 0 };
		return add(std::move(made));
	});
	m_builder.bindField("bar", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Bar, params[0]);
		made.ratio = static_cast<float>(params[1].nodeval<double>());
		made.color = Ui::GamePalette().parse(ToString(params[2]));
		made.box = box(params, 3);
		return add(std::move(made));
	});
	m_builder.bindField("image", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Image, params[0]);
		made.file = ToString(params[1]);
		made.box = box(params, 2);
		return add(std::move(made));
	});
	Bind(m_builder, "sheet", [node, add](const ska::NodeValue& parent, int monster, const ska::NodeValue& scale, int alpha, int x, int y) {
		auto made = node(Ui::NodeKind::Sheet, parent);
		made.monster = monster;
		made.scale = static_cast<float>(scale.nodeval<double>());
		made.alpha = std::clamp(alpha, 0, 255);
		made.box = Ui::ScreenBox{ x, y, 0, 0 };
		return add(std::move(made));
	});
	Bind(m_builder, "exists", [](const std::string& file) {
		return ska::NodeValue{ ska::Assets::exists(file) };
	});
	Bind(m_builder, "paragraph", [node, add](const ska::NodeValue& parent, const std::string& value, int lettersValue, int lineHeightValue, int size, const std::string& color, int x, int y) {
		// (The big texts : fewer letters a line, higher lines)
		const auto large = Ui::LargeText();
		const auto letters = std::max(1, lettersValue);
		const auto lines = Ui::Wrap(value, static_cast<std::size_t>(large ? std::max(1, letters * 10 / 13) : letters));
		const auto lineHeight = large ? lineHeightValue * 5 / 4 : lineHeightValue;
		for (auto i = 0; i < static_cast<int>(lines.size()); i++) {
			auto made = node(Ui::NodeKind::Text, parent);
			made.text = lines[static_cast<std::size_t>(i)];
			made.size = std::clamp(size, 6, 96);
			made.color = made.focusedColor = Ui::GamePalette().parse(color);
			made.align = "left";
			made.box = Ui::ScreenBox{ x, y + i * lineHeight, 0, 0 };
			add(std::move(made));
		}
		return ska::NodeValue{ static_cast<ska::Integer>(lines.size()) };
	});
	Bind(m_builder, "group", [find](const ska::NodeValue& item, const std::string& group) {
		return find(item, [&group](Ui::ScreenNode& n) { n.group = group; });
	});
	Bind(m_builder, "adjustable", [find](const ska::NodeValue& item) {
		return find(item, [](Ui::ScreenNode& n) { n.adjustable = true; });
	});
	Bind(m_builder, "slider", [find](const ska::NodeValue& bar) {
		return find(bar, [](Ui::ScreenNode& n) { n.slider = true; });
	});
	Bind(m_builder, "whenFocused", [find](const ska::NodeValue& node) {
		return find(node, [](Ui::ScreenNode& n) { n.onlyFocused = true; });
	});
	Bind(m_builder, "bob", [find](const ska::NodeValue& node) {
		return find(node, [](Ui::ScreenNode& n) { n.bob = true; });
	});
	Bind(m_builder, "slid", [screen]() { return ska::NodeValue{ static_cast<ska::Integer>(screen().slid()) }; });
	Bind(m_builder, "setText", [find](const ska::NodeValue& node, const std::string& text) {
		return find(node, [&text](Ui::ScreenNode& n) { n.text = text; });
	});
	Bind(m_builder, "focusColor", [find](const ska::NodeValue& node, const std::string& colorValue) {
		const auto color = Ui::GamePalette().parse(colorValue);
		return find(node, [&color](Ui::ScreenNode& n) { n.focusedColor = color; });
	});
	Bind(m_builder, "slide", [find](const ska::NodeValue& node, int x, int y) {
		return find(node, [x, y](Ui::ScreenNode& n) { n.slideX = x; n.slideY = y; });
	});
	Bind(m_builder, "focus", [screen](const std::string& key) { screen().focus(key); return ska::NodeValue{}; });
	Bind(m_builder, "focused", [screen]() { return ska::NodeValue{ std::make_shared<std::string>(screen().focused()) }; });
	Bind(m_builder, "notice", [screen](const std::string& value) { screen().notice(value); return ska::NodeValue{}; });

	m_builder.bindField("stretch", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Stretch, params[0]);
		made.image = ToString(params[1]);
		made.color = Ui::GamePalette().parse(ToString(params[2]));
		made.box = box(params, 3);
		return add(std::move(made));
	});
	Bind(m_builder, "tint", [find](const ska::NodeValue& panel, const std::string& colorValue) {
		const auto color = Ui::GamePalette().parse(colorValue);
		return find(panel, [&color](Ui::ScreenNode& n) { n.tinted = true; n.color = n.focusedColor = color; });
	});
	Bind(m_builder, "font", [find](const ska::NodeValue& text, const std::string& name) {
		if (name != "text" && name != "title" && name != "note") {
			throw std::runtime_error("\"" + name + "\" is not a font (text, title, note)");
		}
		return find(text, [&name](Ui::ScreenNode& n) { n.font = name == "title" ? 1 : (name == "note" ? 2 : 0); });
	});
	Bind(m_builder, "large", []() { return ska::NodeValue{ Ui::LargeText() }; });
	m_builder.bindField("part", [find, box](std::vector<ska::NodeValue> params) {
		const auto part = box(params, 1);
		return find(params[0], [&part](Ui::ScreenNode& n) { n.part = part; });
	});
	Bind(m_builder, "fromRight", [find](const ska::NodeValue& bar) {
		return find(bar, [](Ui::ScreenNode& n) { n.fromRight = true; });
	});
	Bind(m_builder, "health", [find](const ska::NodeValue& bar) {
		return find(bar, [](Ui::ScreenNode& n) { n.health = true; });
	});
	Bind(m_builder, "pulse", [find](const ska::NodeValue& node, const std::string& colorValue) {
		const auto color = Ui::GamePalette().parse(colorValue);
		return find(node, [&color](Ui::ScreenNode& n) { n.pulses = true; n.pulseColor = color; });
	});
	Bind(m_builder, "swell", [find](const ska::NodeValue& node, const ska::NodeValue& byValue) {
		const auto by = static_cast<float>(byValue.nodeval<double>());
		return find(node, [by](Ui::ScreenNode& n) { n.swell = by; });
	});
	const auto bind = [this, find](const std::string& verb, std::string Ui::ScreenNode::* name) {
		m_builder.bindField(verb, [find, name](std::vector<ska::NodeValue> params) {
			const auto value = ToString(params[1]);
			return find(params[0], [&value, name](Ui::ScreenNode& n) { n.*name = value; });
		});
	};
	bind("bindText", &Ui::ScreenNode::bindText);
	bind("bindRatio", &Ui::ScreenNode::bindRatio);
	bind("bindTrail", &Ui::ScreenNode::bindTrail);
	bind("bindWidth", &Ui::ScreenNode::bindWidth);
	bind("bindScale", &Ui::ScreenNode::bindScale);
	bind("bindShown", &Ui::ScreenNode::bindShown);
	bind("bindX", &Ui::ScreenNode::bindX);
	bind("bindY", &Ui::ScreenNode::bindY);

	Bind(m_builder, "wait", [&vm, &screen = worldState.screen()]() {
		vm.suspendUntil([&screen]() { return screen.ready(); }, [&screen]() {
			auto event = screen.next();
			auto values = std::make_shared<ska::NodeValueArrayRaw>();
			values->push_back(ska::NodeValue{ std::make_shared<std::string>(std::move(event.kind)) });
			values->push_back(ska::NodeValue{ std::make_shared<std::string>(std::move(event.value)) });
			return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
		});
		return ska::NodeValue{};
	});
	m_builder.generate();
}

StorageScriptModule::StorageScriptModule(ska::scripting::ScriptVM& vm, WorldState& worldState) :
	GameScriptModule(vm, "storage") {
	const auto storage = [&worldState]() { return Storage{ worldState.getSaveGame().getPathName() }; };
	// What "load" read : a side (the team, the PC), from a place
	struct Loaded {
		std::vector<TeamSheet> sheets[2];
		int from[2] = { 0, 0 };
	};
	auto loaded = std::make_shared<Loaded>();
	Bind(m_builder, "load", [&vm, &worldState, loaded, storage](bool box, int fromValue, int count) {
		const auto from = std::max(0, fromValue);
		return AfterStep(vm, [&worldState, loaded, storage, box, from, count]() {
			const auto kept = storage();
			const auto& team = box ? kept.box() : kept.team();
			auto& sheets = loaded->sheets[box ? 1 : 0];
			sheets.clear();
			loaded->from[box ? 1 : 0] = from;
			for (auto index = from; index < std::min(team.size(), from + count); index++) {
				// (The moveset of a chromis of the team is chosen and saved, the first time)
				if (!box) {
					TeamMoveset(worldState, index);
				}
				sheets.push_back(LoadTeamSheet(worldState, team, index));
			}
			return ska::NodeValue{};
		});
	});
	const auto field = [this, loaded](const std::string& name, std::function<ska::NodeValue(const TeamSheet&)> value) {
		m_builder.bindField(name, [loaded, name, value](std::vector<ska::NodeValue> params) {
			const auto side = params[0].nodeval<bool>() ? 1 : 0;
			const auto at = ToInt(params[1]) - loaded->from[side];
			if (at < 0 || at >= static_cast<int>(loaded->sheets[side].size())) {
				throw std::runtime_error("Storage." + name + " : the place " + std::to_string(ToInt(params[1])) + " is not loaded (Storage.load)");
			}
			return value(loaded->sheets[side][static_cast<std::size_t>(at)]);
		});
	};
	const auto number = [](int value) { return ska::NodeValue{ static_cast<ska::Integer>(value) }; };
	const auto text = [](const std::string& value) { return ska::NodeValue{ std::make_shared<std::string>(value) }; };
	field("monster", [number](const TeamSheet& s) { return number(s.id); });
	field("name", [text](const TeamSheet& s) { return text(s.name); });
	field("level", [number](const TeamSheet& s) { return number(s.level); });
	field("hp", [number](const TeamSheet& s) { return number(s.hp); });
	field("maxHp", [number](const TeamSheet& s) { return number(s.maxHp); });
	field("types", [](const TeamSheet& s) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& type : { s.type1, s.type2 }) {
			if (!type.empty() && type != "none") {
				values->push_back(ska::NodeValue{ std::make_shared<std::string>(type) });
			}
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	});

	const auto texts = [](const std::vector<std::string>& list) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& value : list) {
			values->push_back(ska::NodeValue{ std::make_shared<std::string>(value) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	};
	field("experience", [](const TeamSheet& s) { return ska::NodeValue{ static_cast<double>(s.experience) }; });
	field("skills", [texts](const TeamSheet& s) { return texts(s.skills); });
	field("skillTypes", [texts](const TeamSheet& s) { return texts(s.skillTypes); });

	Bind(m_builder, "size", [storage, number](bool box) {
		const auto kept = storage();
		return number(box ? kept.box().size() : kept.team().size());
	});
	Bind(m_builder, "capacity", [number](bool box) { return number(box ? Team::BoxSize : Team::MaxSize); });
	Bind(m_builder, "spares", [storage](int team) { return ska::NodeValue{ storage().team().spares(team) }; });
	Bind(m_builder, "canExchange", [storage](int team, int boxed) { return ska::NodeValue{ storage().canExchange(team, boxed) }; });
	const auto done = [](const char* what, bool ok) {
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "PC : " << what << (ok ? "" : " refused");
		return ska::NodeValue{ ok };
	};
	Bind(m_builder, "deposit", [storage, done](int team) { return done("put", storage().deposit(team)); });
	Bind(m_builder, "withdraw", [storage, done](int boxed) { return done("taken back", storage().withdraw(boxed)); });
	Bind(m_builder, "exchange", [storage, done](int team, int boxed) { return done("exchanged", storage().exchange(team, boxed)); });
	Bind(m_builder, "release", [storage, done](bool box, int index) { return done("released", storage().release(box, index)); });
	m_builder.generate();
}

SettingsScriptModule::SettingsScriptModule(ska::scripting::ScriptVM& vm, WorldState& worldState) :
	GameScriptModule(vm, "settings") {
	auto& settings = worldState.getSettings();
	const auto unknown = [](const std::string& name) { return std::runtime_error("unknown setting \"" + name + "\""); };
	const auto volume = [&settings, unknown](const std::string& name) {
		if (name == "master") { return settings.getMasterVolume(); }
		if (name == "music") { return settings.getMusicVolume(); }
		if (name == "sound") { return settings.getSoundVolume(); }
		throw unknown(name);
	};
	Bind(m_builder, "volume", [volume](const std::string& name) {
		return ska::NodeValue{ static_cast<ska::Integer>(std::lround(volume(name))) };
	});
	Bind(m_builder, "setVolume", [&settings, unknown](const std::string& name, int percent) {
		const auto value = static_cast<float>(std::clamp(percent, 0, 100)) / 100.F;
		if (name == "master") { settings.setMasterVolume(value); }
		else if (name == "music") { settings.setMusicVolume(value); }
		else if (name == "sound") { settings.setSoundVolume(value); }
		else { throw unknown(name); }
		return ska::NodeValue{};
	});
	Bind(m_builder, "active", [&settings, unknown](const std::string& name) {
		if (name == "weather") { return ska::NodeValue{ settings.getWeatherActive() }; }
		if (name == "fog") { return ska::NodeValue{ settings.getFogActive() }; }
		throw unknown(name);
	});
	Bind(m_builder, "setActive", [&settings, unknown](const std::string& name, bool value) {
		if (name == "weather") { settings.setWeather(value); }
		else if (name == "fog") { settings.setFog(value); }
		else { throw unknown(name); }
		return ska::NodeValue{};
	});
	m_builder.generate();
}
