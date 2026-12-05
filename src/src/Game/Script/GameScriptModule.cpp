#include "Game/Gameplay/World/Chunks/ChunkGrid.h"
#include "Game/Gameplay/Mobs/Grade.h"
#include "Game/Gameplay/World/Generation/InfiniteFiles.h"
#include "Game/Gameplay/World/Borders/Borders.h"
#include "Game/__internalConfig/LoggerConfig.h"
#include "GameScriptModule.h"
#include "../Gameplay/Dev/Walker.h"
#include "Core/Dev/DevConsole.h"
#include "../Gameplay/World/ChunkOwnedComponent.h"
#include <limits>
#include <algorithm>
#include <fstream>
#include "Base/Values/Strings/StringUtils.h"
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

	int Int(const ska::NodeValue& value) {
		return static_cast<int>(value.nodeval<ska::Integer>());
	}

	const std::string& String(const ska::NodeValue& value) {
		return *value.nodeval<ska::StringShared>();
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

	// The scripts separate the lines of a message with a "¤"
	std::string MessageText(std::string text) {
		ska::StringUtils::replaceAll(text, "¤", "\n");
		return text;
	}

	void ShowDialog(PokemonGameEventDispatcher& ged, const std::string& text, bool question, std::function<void(bool)> onClose) {
		// Each dialog has its own window (the previous one can still be scrolling out)
		static auto dialogNumber = 0u;
		auto dialog = DialogEvent{ MessageText(text), "scriptDialog" + std::to_string(dialogNumber++), ska::Rectangle{ 0, std::numeric_limits<int>::max(), -1, 4 * 48 }, true };
		dialog.question = question;
		dialog.onClose = std::move(onClose);
		ged.ska::Observable<DialogEvent>::notifyObservers(dialog);
	}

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

	// Game features of the old scripts that do not exist in this version of the game : the scripts still call them
	void NotAvailable(const char* feature) {
		SLOG_STATIC(ska::LogLevel::Warn, GameScriptModule) << "Script : \"" << feature << "\" is not available in this version of the game";
	}
}

GameScriptModule::GameScriptModule(ska::scripting::ScriptVM& vm, const std::string& name) :
	ska::lang::Module<ska::bytecode::Interpreter> { vm.modules(), "game." + name, "std:game." + name },
	m_builder(ska::BridgeBuilder<ska::bytecode::Interpreter> { m_bridge }) {
}

DialogScriptModule::DialogScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "dialog") {
	(void) entityManager;

	m_builder.bindField("open", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ worldState.dialogOpen() || worldState.prompt().active };
	});
	// Nobody answers in a battle the AI plays (SAD_BATTLE_AUTOPLAY, ex : "forget a move ?") : no
	const auto unattended = [&worldState]() {
		static const auto autoplay = std::getenv("SAD_BATTLE_AUTOPLAY") != nullptr;
		return autoplay && worldState.battleStage() != nullptr;
	};
	m_builder.bindField("select", [&vm, &worldState, unattended](std::vector<ska::NodeValue> params) {
		if (unattended()) {
			return ska::NodeValue{ -ska::Integer{ 1 } };
		}
		auto& prompt = worldState.prompt();
		prompt = ChoicePrompt{};
		prompt.active = true;
		prompt.question = String(params[0]);
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Prompt : \"" << prompt.question << "\"";
		for (const auto& choice : *params[1].nodeval<ska::NodeValueArray>()) {
			prompt.choices.push_back(String(choice));
		}
		auto* asked = &prompt;
		vm.suspendUntil([asked]() { return asked->answer.has_value(); }, [asked]() {
			const auto answer = asked->answer.value_or(-1);
			*asked = ChoicePrompt{};
			return ska::NodeValue{ static_cast<ska::Integer>(answer) };
		});
		return ska::NodeValue{};
	});

	m_builder.bindField("message", [&vm, &ged](std::vector<ska::NodeValue> params) {
		auto closed = std::make_shared<bool>(false);
		ShowDialog(ged, String(params[0]), false, [closed](bool) { *closed = true; });
		vm.suspendUntil([closed]() { return *closed; });
		return ska::NodeValue{};
	});

	m_builder.bindField("choice", [&vm, &ged, unattended](std::vector<ska::NodeValue> params) {
		if (unattended()) {
			return ska::NodeValue{ false };
		}
		auto answer = std::make_shared<std::optional<bool>>();
		ShowDialog(ged, String(params[0]), true, [answer](bool validated) { *answer = validated; });
		vm.suspendUntil([answer]() { return answer->has_value(); }, [answer]() { return ska::NodeValue{ answer->value_or(false) }; });
		return ska::NodeValue{};
	});

	m_builder.bindField("cinematic", [&vm, &ged](std::vector<ska::NodeValue> params) {
		// The animation of the cinematic is not played (no cinematic in this version of the game) : only its text is shown
		auto closed = std::make_shared<bool>(false);
		ShowDialog(ged, String(params[1]), false, [closed](bool) { *closed = true; });
		vm.suspendUntil([closed]() { return *closed; });
		return ska::NodeValue{};
	});

	m_builder.generate();
}

CharacterScriptModule::CharacterScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "character") {
	(void) ged;
	const auto& handles = worldState.getEntityHandles();

	m_builder.bindField("move", [&vm, &entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		const auto direction = Int(params[1]);
		const auto distance = static_cast<float>(Int(params[2]));
		const auto ghost = params[3].nodeval<bool>();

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
		definedMovement.delay = 1000 + static_cast<unsigned int>(distance / 48.F * 500.F);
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

	m_builder.bindField("step", [&vm, &entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		const auto direction = Int(params[1]);
		const auto blocks = Int(params[2]);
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

	m_builder.bindField("jumpOver", [&vm, &entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		const auto direction = Int(params[1]);
		const auto blocks = Int(params[2]);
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

	m_builder.bindField("jump", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		Require<ska::MovementComponent>(entityManager, entity, "jump").vz = static_cast<float>(Int(params[1]));
		return ska::NodeValue{};
	});

	m_builder.bindField("addCharacter", [&worldState, &handles](std::vector<ska::NodeValue> params) {
		auto arguments = std::vector<std::string>{};
		const auto& values = params[5].nodeval<ska::NodeValueArray>();
		if (values != nullptr) {
			for (const auto& argument : *values) {
				arguments.push_back(argument.convertString());
			}
		}
		const auto character = worldState.addCharacter(Int(params[0]), ska::Point<int>{ Int(params[1]), Int(params[2]) }, String(params[3]), String(params[4]), std::move(arguments));
		return ska::NodeValue{ handles.handle(character) };
	});

	m_builder.bindField("playAnimation", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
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
		animationGraphic.animatedSprites[0].load(ska::SpritePath::getInstance().getPath(SPRITEBANK_ANIMATION, Int(params[1])), 4, 1, 4);
		animationGraphic.animatedSprites[0].setDelay(300);
		entityManager.addComponent<ska::GraphicComponent>(animation, std::move(animationGraphic));
		auto deleter = ska::DeleterComponent{};
		deleter.delay = 2100;
		entityManager.addComponent<ska::DeleterComponent>(animation, std::move(deleter));
		return ska::NodeValue{};
	});

	m_builder.bindField("setSprite", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		auto& graphic = Require<ska::GraphicComponent>(entityManager, entity, "change its sprite");
		if (graphic.animatedSprites.empty()) {
			graphic.animatedSprites.resize(1);
		}
		// A sheet of the same layout as the characters (Charset : 6 or 9 x 8 frames, 3 animated)
		Charset::load(graphic.animatedSprites[0], static_cast<int>(Int(params[1])));
		graphic.animatedSprites[0].setDelay(100);
		Require<ska::AnimationComponent>(entityManager, entity, "be animated").animatedWhenStill = params[2].nodeval<bool>();
		if (entityManager.hasComponent<ChunkOwnedComponent>(entity)) {
			auto& owned = entityManager.getComponent<ChunkOwnedComponent>(entity);
			owned.sprite = Int(params[1]);
			owned.animatedWhenStill = params[2].nodeval<bool>();
		}
		return ska::NodeValue{};
	});

	m_builder.bindField("direction", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		return ska::NodeValue{ static_cast<ska::Integer>(Require<ska::AnimationComponent>(entityManager, entity, "have a direction").state) };
	});

	m_builder.bindField("facing", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		if (entityManager.hasComponent<GridMovementComponent>(entity)) {
			return ska::NodeValue{ static_cast<ska::Integer>(entityManager.getComponent<GridMovementComponent>(entity).facing % 4) };
		}
		return ska::NodeValue{ ska::Integer{ 0 } };
	});

	m_builder.bindField("setDirection", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		Require<ska::AnimationComponent>(entityManager, entity, "have a direction").state = params[1].nodeval<ska::Integer>();
		// (Who walks keeps it until its next step)
		if (entityManager.hasComponent<GridMovementComponent>(entity)) {
			entityManager.getComponent<GridMovementComponent>(entity).facing = static_cast<int>(params[1].nodeval<ska::Integer>()) % 4;
		}
		return ska::NodeValue{};
	});

	m_builder.bindField("setLayer", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		entityManager.getComponent<ska::PositionComponent>(entity).layer = static_cast<std::size_t>(std::max(0, Int(params[1])));
		return ska::NodeValue{};
	});

	// (The tools : where it is, by the pixel)
	m_builder.bindField("placeAt", [&worldState, &entityManager, &handles](std::vector<ska::NodeValue> params) {
		CustomEntityManager::place(entityManager, worldState.getSpace(), Entity(handles, entityManager, params[0]), ska::Point<float>{ static_cast<float>(Int(params[1])), static_cast<float>(Int(params[2])) });
		return ska::NodeValue{};
	});
	m_builder.bindField("place", [&entityManager, &worldState, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		const auto blockSize = static_cast<float>(worldState.getWorld().getBlockSize());
		Place(entityManager, worldState.getSpace(), entity, ska::Point<float>{ Int(params[1]) * blockSize, Int(params[2]) * blockSize });
		return ska::NodeValue{};
	});

	m_builder.bindField("remove", [&entityManager, &worldState, &handles](std::vector<ska::NodeValue> params) {
		worldState.removeCharacter(Entity(handles, entityManager, params[0]));
		return ska::NodeValue{};
	});

	m_builder.bindField("anchor", [&entityManager, &worldState, &handles](std::vector<ska::NodeValue> params) {
		worldState.anchor(Entity(handles, entityManager, params[0]));
		return ska::NodeValue{};
	});

	m_builder.bindField("wander", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		// Block by block : random steps after random waits (Gameplay/Control/GridMovementSystem)
		auto grid = GridMovementComponent{};
		grid.mode = GridMovementComponent::Mode::Wander;
		grid.wait = 1000;
		entityManager.addComponent<GridMovementComponent>(entity, std::move(grid));
		return ska::NodeValue{};
	});

	m_builder.bindField("patrol", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		// Path letters : "b" down, "d" right, "h" up, "g" left
		auto directions = std::vector<int>{};
		for (const auto letter : String(params[1])) {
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
	m_builder.bindField("pace", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		Require<GridMovementComponent>(entityManager, entity, "change its pace").pace = static_cast<float>(std::clamp(static_cast<int>(Int(params[1])), 10, 400)) / 100.F;
		return ska::NodeValue{};
	});
	m_builder.bindField("endurance", [&worldState](std::vector<ska::NodeValue>) {
		const auto& e = worldState.endurance();
		return ska::NodeValue{ std::make_shared<std::string>(std::to_string(static_cast<int>(std::lround(e.level() * 100.F))) + " " + std::to_string(e.dabs()) + " " + (e.winded() ? "1" : "0") + " " + std::to_string(e.refused())) };
	});
	m_builder.bindField("setEndurance", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.endurance().set(static_cast<float>(Int(params[0])) / 100.F);
		return ska::NodeValue{};
	});
	m_builder.bindField("runs", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ worldState.trainerRuns() };
	});
	m_builder.bindField("give", [&worldState](std::vector<ska::NodeValue> params) {
		const auto& thing = String(params[0]);
		if (thing != "brush" && thing != "carnet" && thing != "run") {
			throw std::runtime_error("unknown thing \"" + thing + "\" (things : brush, carnet, run)");
		}
		worldState.give(thing);
		return ska::NodeValue{};
	});
	m_builder.bindField("has", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.holds(String(params[0])) };
	});
	m_builder.bindField("mark", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		const auto& text = String(params[1]);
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
	m_builder.bindField("setMovement", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		const auto& mode = String(params[1]);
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

	m_builder.bindField("movement", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		const auto mode = entityManager.hasComponent<MovementModeComponent>(entity) ? entityManager.getComponent<MovementModeComponent>(entity).mode : std::string{ "walk" };
		return ska::NodeValue{ std::make_shared<std::string>(mode) };
	});

	m_builder.bindField("follow", [&entityManager, &handles](std::vector<ska::NodeValue> params) {
		const auto entity = Entity(handles, entityManager, params[0]);
		if (params[1].nodeval<ska::Integer>() < 0) {
			if (entityManager.hasComponent<ska::IAFollowComponent>(entity)) {
				entityManager.removeComponent<ska::IAFollowComponent>(entity);
			}
			return ska::NodeValue{};
		}
		const auto target = Entity(handles, entityManager, params[1]);
		// One block behind its target
		entityManager.addComponent<ska::IAFollowComponent>(entity, ska::IAFollowComponent{ target, 48.F });
		return ska::NodeValue{};
	});

	m_builder.generate();
}

MapScriptModule::MapScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "map") {
	const auto& handles = worldState.getEntityHandles();

	m_builder.bindField("name", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.getMapName()) };
	});

	// Waits until the screen transition (the fade of a map change) is over : at once when there is none
	m_builder.bindField("waitTransition", [&vm, &worldState](std::vector<ska::NodeValue>) {
		if (worldState.getFade().running()) {
			vm.suspendUntil([&worldState]() { return !worldState.getFade().running(); });
		}
		return ska::NodeValue{};
	});

	m_builder.bindField("teleport", [&ged, &worldState](std::vector<ska::NodeValue> params) {
		// The map does not change under a battle (its fighters, its arena, the map it goes back to) : an error of the script
		if (worldState.battleStage() != nullptr) {
			throw std::runtime_error("no teleport during a battle (to " + String(params[0]) + ") : wait for its end (Battle.start returns then)");
		}
		const auto& world = worldState.getWorld();
		const auto& mapName = String(params[0]);
		// A map that is not there : an error of the script
		// (a chunk of an infinite world : written when the player comes)
		const auto chunk = chunks::Parse(mapName);
		const auto infinite = chunk && chunk->x < worldgen::WorldChunks && chunk->y < worldgen::WorldChunks && worldgen::InfiniteSeed(WorldDirectory());
		if (!infinite && !std::ifstream{ MapIni(mapName) }.good()) {
			throw std::runtime_error("no map " + std::string{ mapName });
		}
		auto mapEvent = MapEvent{ MapEventType::Switch_Map };
		mapEvent.mapName = mapName;
		const auto blockSize = static_cast<int>(world.getBlockSize());
		mapEvent.position.x = blockSize * Int(params[1]);
		mapEvent.position.y = blockSize * Int(params[2]);
		mapEvent.walkIn = true;
		ged.ska::Observable<MapEvent>::notifyObservers(mapEvent);
		return ska::NodeValue{};
	});

	// The block of the world of the first block of the map of the player (a block of it : the block of the world minus this)
	m_builder.bindField("paint", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paint(Int(params[0]))) };
	});
	m_builder.bindField("rarest", [&vm, &worldState](std::vector<ska::NodeValue>) {
		vm.suspendUntil([]() { return true; }, [&worldState]() { return ska::NodeValue{ static_cast<ska::Integer>(worldState.rarest()) }; });
		return ska::NodeValue{};
	});
	m_builder.bindField("homeMap", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.homeMap()) };
	});
	m_builder.bindField("homeX", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.homeBlock().x) };
	});
	m_builder.bindField("homeY", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.homeBlock().y) };
	});
	m_builder.bindField("footing", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.footing(Int(params[0]), Int(params[1]))) };
	});
	m_builder.bindField("title", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.title(String(params[0]), String(params[1]));
		return ska::NodeValue{};
	});
	m_builder.bindField("paintLand", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paintLand(Int(params[0]))) };
	});
	m_builder.bindField("painted", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paintedPercent()) };
	});
	m_builder.bindField("callStorm", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.storm().call(std::max(0, Int(params[0]))) };
	});
	m_builder.bindField("placeStorm", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.storm().place(static_cast<float>(Int(params[0])));
		return ska::NodeValue{};
	});
	m_builder.bindField("roofIntro", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		worldState.roofView().startIntro(params[0].nodeval<bool>());
		vm.suspendUntil([&worldState]() { return worldState.roofView().intro() < 0.F; });
		return ska::NodeValue{};
	});
	m_builder.bindField("roofAct", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.roofView().act(std::clamp(Int(params[0]), 0, 2), static_cast<unsigned int>(std::max(0, Int(params[1]))));
		return ska::NodeValue{};
	});
	m_builder.bindField("roofPlant", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.roofView().plant(Int(params[0])) };
	});
	m_builder.bindField("roofTarget", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.roofView().bolts().target()) };
	});
	m_builder.bindField("roofGrounded", [&vm, &worldState](std::vector<ska::NodeValue>) {
		// 1 : down, -1 : the team beaten, the player gone
		const auto state = [&worldState]() {
			const auto& roof = worldState.roofView();
			return !roof.there() || roof.bolts().act() != chunks::RoofBolts::Act::Grounding || !Team{ worldState.getSaveGame().getPathName() }.firstAble().has_value() ? -1 : roof.bolts().done() ? 1 : 0;
		};
		vm.suspendUntil([state]() { return state() != 0; }, [state]() { return ska::NodeValue{ state() == 1 }; });
		return ska::NodeValue{};
	});
	m_builder.bindField("roofCalm", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.roofView().setCalm(params[0].nodeval<bool>());
		return ska::NodeValue{};
	});
	m_builder.bindField("roofStorm", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ worldState.roofView().storm() };
	});
	m_builder.bindField("roofBurst", [&vm, &worldState](std::vector<ska::NodeValue>) {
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
	m_builder.bindField("walked", [&worldState](std::vector<ska::NodeValue> params) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& block : worldState.walkedBlocks({ Int(params[0]), Int(params[1]) }, ska::Rectangle{ Int(params[2]), Int(params[3]), Int(params[4]), Int(params[5]) })) {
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
				result.emplace(Int((*list)[k]), Int((*list)[k + 1]));
			}
			return result;
		};
		if (Int(params[0]) > 0) {
			worldState.charge().take(Int(params[0]), blocks(1), blocks(2));
		} else {
			worldState.charge().drop();
		}
		return ska::NodeValue{};
	});
	m_builder.bindField("charged", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.charge().left()) };
	});
	m_builder.bindField("roofMoment", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.roofView().freezeIntro(static_cast<float>(Int(params[0])));
		return ska::NodeValue{};
	});
	m_builder.bindField("roofTime", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.roofView().setTime(static_cast<unsigned int>(std::max(0, Int(params[0]))));
		return ska::NodeValue{};
	});
	m_builder.bindField("place", [&worldState](std::vector<ska::NodeValue>) {
		const auto player = worldState.playerPosition();
		if (!player) {
			return ska::NodeValue{ ska::Integer{ 1 } };
		}
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.placeAt(static_cast<int>((player->x + 24.F) / 48.F), static_cast<int>((player->y + 36.F) / 48.F))) };
	});
	// The minutes played (the regrowth of what lies on the ground : Levels/item.miniska)
	m_builder.bindField("played", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.played() / 60000) };
	});
	// The Etudes of the borders (World/Borders) : "<crossing> <land a> <land b> <x> <y> <kind>" each (kind : borders::Etude, 1 the dam .. 6 the
	// amphora) ; the lands of a crossing [a, b] ([] : none)
	m_builder.bindField("etudes", [&worldState](std::vector<ska::NodeValue>) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto* edges = worldState.bordersOf(); edges != nullptr) {
			const auto& crossings = edges->plan().crossings;
			for (auto k = 0u; k < crossings.size(); k++) {
				const auto kind = borders::EtudeOf(crossings[k]);
				if (kind == borders::Etude::None) {
					continue;
				}
				const auto& c = crossings[k];
				result->push_back(ska::NodeValue{ std::make_shared<std::string>(std::to_string(k) + " " + std::to_string(static_cast<int>(c.a)) + " " + std::to_string(static_cast<int>(c.b)) + " "
					+ std::to_string(c.at.first) + " " + std::to_string(c.at.second) + " " + std::to_string(static_cast<int>(kind))) });
			}
		}
		return ska::NodeValue{ std::move(result) };
	});
	m_builder.bindField("crossing", [&worldState](std::vector<ska::NodeValue> params) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		const auto k = Int(params[0]);
		if (const auto* edges = worldState.bordersOf(); edges != nullptr && k >= 0 && static_cast<std::size_t>(k) < edges->plan().crossings.size()) {
			const auto& c = edges->plan().crossings[static_cast<std::size_t>(k)];
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(static_cast<int>(c.a)) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(static_cast<int>(c.b)) });
		}
		return ska::NodeValue{ std::move(result) };
	});
	// The level of the zone where the trainer is (the infinite world : its chunk ; else the level of the team), Levels/field.miniska fishing
	m_builder.bindField("zoneLevel", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.zoneLevel()) };
	});
	// The peak the trainer stands on (Places::peaks : its land, -1 : none ; Levels/season.miniska : its winter stays)
	m_builder.bindField("onPeak", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.onPeak()) };
	});
	// The people of the world (Levels/people.miniska) : what they know of where they stand
	m_builder.bindField("landAt", [&worldState](std::vector<ska::NodeValue> params) {
		const auto* edges = worldState.bordersOf();
		return ska::NodeValue{ static_cast<ska::Integer>(edges == nullptr ? -1 : static_cast<int>(edges->landAt(Int(params[0]), Int(params[1])))) };
	});
	m_builder.bindField("crossings", [&worldState](std::vector<ska::NodeValue>) {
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
	m_builder.bindField("landmark", [](std::vector<ska::NodeValue> params) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		auto in = std::ifstream{ WorldDirectory() + String(params[0]) + ".landmark" };
		auto x = 0, y = 0;
		if (in >> x >> y) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(y) });
		}
		return ska::NodeValue{ std::move(result) };
	});
	m_builder.bindField("villages", [&worldState](std::vector<ska::NodeValue> params) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (auto* infinite = worldState.plan(); infinite != nullptr) {
			const auto x = Int(params[0]), y = Int(params[1]), w = Int(params[2]), h = Int(params[3]);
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
	m_builder.bindField("villageSpots", [&worldState](std::vector<ska::NodeValue> params) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (auto* infinite = worldState.plan(); infinite != nullptr) {
			const auto* village = infinite->villageOf(Int(params[0]), Int(params[1]));
			const auto count = Int(params[2]);
			const auto roll = static_cast<std::uint32_t>(Int(params[3]));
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
	m_builder.bindField("camera", [&worldState](std::vector<ska::NodeValue>) {
		const auto& display = worldState.getCamera().getDisplay();
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		result->push_back(ska::NodeValue{ static_cast<ska::Integer>(display.x) });
		result->push_back(ska::NodeValue{ static_cast<ska::Integer>(display.y) });
		return ska::NodeValue{ std::move(result) };
	});
	m_builder.bindField("placeAt", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.placeAt(Int(params[0]), Int(params[1]))) };
	});
	m_builder.bindField("quiet", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.holdSpawns(params[0].nodeval<bool>());
		return ska::NodeValue{};
	});
	m_builder.bindField("scene", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.storm().scene(Int(params[0])) };
	});
	m_builder.bindField("stormHeart", [&worldState](std::vector<ska::NodeValue>) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto at = worldState.storm().heartAt()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(std::lround(at->first / 48.F)) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(std::lround(at->second / 48.F)) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	m_builder.bindField("plantRod", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.storm().plant(static_cast<float>(Int(params[0])) + 0.5F, static_cast<float>(Int(params[1])) + 0.5F) };
	});
	m_builder.bindField("stormWild", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.storm().wavesAlive()) };
	});
	m_builder.bindField("stormRing", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.storm().ring()) };
	});
	m_builder.bindField("storm", [&worldState](std::vector<ska::NodeValue>) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto center = worldState.storm().center()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(center->first) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(center->second) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(worldState.storm().held().size()) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	m_builder.bindField("season", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.season()) };
	});
	m_builder.bindField("bossDirection", [&worldState](std::vector<ska::NodeValue>) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto boss = worldState.nearestBoss()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(boss->x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(boss->y) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	m_builder.bindField("envoyDirection", [&worldState](std::vector<ska::NodeValue>) {
		auto result = std::make_shared<ska::NodeValueArrayRaw>();
		if (const auto boss = worldState.nearestEnvoy()) {
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(boss->x) });
			result->push_back(ska::NodeValue{ static_cast<ska::Integer>(boss->y) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(result) } };
	});
	m_builder.bindField("originX", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.originOf(worldState.getMapName()).x) };
	});

	m_builder.bindField("originY", [&worldState](std::vector<ska::NodeValue>) {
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
	m_builder.bindField("blockX", [feetBlock](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(feetBlock(params[0]).x) };
	});

	m_builder.bindField("blockY", [feetBlock](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(feetBlock(params[0]).y) };
	});

	m_builder.bindField("blockHasProperty", [&worldState](std::vector<ska::NodeValue> params) {
		const auto& world = worldState.getWorld();
		const auto layer = Int(params[0]);
		const auto x = Int(params[1]);
		const auto y = Int(params[2]);
		const auto property = static_cast<unsigned int>(Int(params[3]));
		if (layer < 0 || x < 0 || y < 0) {
			return ska::NodeValue{ false };
		}
		const auto* block = world.getCollisionProfile().getBlock(static_cast<std::size_t>(layer), static_cast<std::size_t>(x), static_cast<std::size_t>(y));
		return ska::NodeValue{ block != nullptr && (block->properties.bitMask & property) == property };
	});

	m_builder.bindField("trap", [&entityManager, &worldState](std::vector<ska::NodeValue> params) {
		auto trap = TrapComponent{};
		trap.from = { Int(params[1]), Int(params[2]) };
		trap.to = { Int(params[3]), Int(params[4]) };
		trap.period = static_cast<unsigned int>(std::max(100, Int(params[5])));
		trap.out = static_cast<unsigned int>(std::max(0, Int(params[6])));
		trap.soon = static_cast<unsigned int>(std::max(0, Int(params[7])));
		trap.age = static_cast<unsigned int>(std::max(0, Int(params[8])));
		trap.hidden = trap.out > trap.period;
		const auto name = "trap_" + std::to_string(trap.from.x) + "_" + std::to_string(trap.from.y);
		if (worldState.getEntityLocator().getEntityId(name) == nullptr) {
			TrapSystem::place(entityManager, Int(params[0]), name, trap, worldState.getWorld().getBlockSize());
		}
		return ska::NodeValue{};
	});
	m_builder.bindField("paperBlock", [&entityManager, &worldState](std::vector<ska::NodeValue> params) {
		const auto x = Int(params[0]), y = Int(params[1]), state = Int(params[2]);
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
	m_builder.bindField("haunt", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.haunt().start(static_cast<std::uint32_t>(Int(params[0])), Int(params[1]), Int(params[2]), Int(params[3]), params[4].nodeval<bool>(), Int(params[5]), params[6].nodeval<bool>());
		return ska::NodeValue{};
	});
	m_builder.bindField("hauntSolve", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ worldState.haunt().solve() };
	});
	m_builder.bindField("forget", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.forgetMaps(String(params[0]));
		return ska::NodeValue{};
	});
	m_builder.bindField("haunted", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.haunt().draw()) };
	});
	m_builder.bindField("paintedAt", [&worldState](std::vector<ska::NodeValue> params) {
		const auto* painted = worldState.painted();
		return ska::NodeValue{ painted == nullptr || painted->painted(Int(params[0]), Int(params[1])) };
	});
	m_builder.bindField("paintAt", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.paintAt(Int(params[0]), Int(params[1]), static_cast<float>(Int(params[2])));
		return ska::NodeValue{};
	});
	m_builder.bindField("villagePainted", [&entityManager, &worldState](std::vector<ska::NodeValue>) {
		const auto player = worldState.playerPosition();
		if (!player) {
			return ska::NodeValue{ -ska::Integer{ 1 } };
		}
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.villagePainted(static_cast<int>((player->x + 24.F) / 48.F), static_cast<int>((player->y + 24.F) / 48.F))) };
	});
	m_builder.bindField("village", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.inVillage(Int(params[0]), Int(params[1])) };
	});
	m_builder.bindField("biome", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.biome(Int(params[0]), Int(params[1]))) };
	});
	m_builder.bindField("journey", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ std::make_shared<std::string>(worldState.journey(Int(params[0]), Int(params[1]), Int(params[2]))) };
	});
	m_builder.bindField("paintedBlocks", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.paintedBlocks()) };
	});
	m_builder.bindField("blockFree", [&worldState](std::vector<ska::NodeValue> params) {
		const auto& world = worldState.getWorld();
		const auto x = Int(params[0]);
		const auto y = Int(params[1]);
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

	m_builder.bindField("shake", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.getCamera().shake(static_cast<unsigned int>(std::max(0, Int(params[0]))), Int(params[1]));
		return ska::NodeValue{};
	});

	m_builder.bindField("crumbling", [](std::vector<ska::NodeValue>) { NotAvailable("crumbling"); return ska::NodeValue{}; });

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

PartyScriptModule::PartyScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "party") {
	(void) entityManager;
	(void) ged;

	m_builder.bindField("addPokemon", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto id = Int(params[0]);
		return AfterStep(vm, [&worldState, id]() {
		const auto dataFile = "./Data/Monsters/" + std::to_string(id) + ".ini";
		if (!std::ifstream{ dataFile }.good()) {
			SLOG_STATIC(ska::LogLevel::Warn, GameScriptModule) << "Script : no data for the pokemon " << id << " (" << dataFile << ")";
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
			SLOG_STATIC(ska::LogLevel::Warn, GameScriptModule) << "Script : the team and the PC are full, the pokemon " << id << " is not added";
			return ska::NodeValue{ false };
		}
		worldState.carnetSyncTeam();
		return ska::NodeValue{ true };
		});
	});

	m_builder.bindField("move", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ Team{ worldState.getSaveGame().getPathName() }.move(Int(params[0]), Int(params[1])) };
	});

	m_builder.bindField("hurt", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto percent = Int(params[0]);
		return AfterStep(vm, [&worldState, percent]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			const auto index = team.firstAble();
			if (index.has_value()) {
				auto pokemon = *team.member(*index);
				const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon.id) + ".ini" };
				const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
				auto& rules = worldState.getBattleRules();
				const auto most = rules.maxHp(data.get<int>("BaseStats hp"), rules.level(pokemon.experience, needed));
				pokemon.hp = std::max(1, pokemon.hp - std::max(1, most * percent / 100));
				team.setMember(*index, pokemon);
			}
			return ska::NodeValue{};
		});
	});

	m_builder.bindField("strike", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto percent = Int(params[0]);
		return AfterStep(vm, [&worldState, percent]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			const auto index = team.firstAble();
			if (index.has_value()) {
				auto pokemon = *team.member(*index);
				const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon.id) + ".ini" };
				const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
				auto& rules = worldState.getBattleRules();
				const auto most = rules.maxHp(data.get<int>("BaseStats hp"), rules.level(pokemon.experience, needed));
				// (The last one standing keeps a breath)
				auto standing = 0;
				for (auto i = 0; i < static_cast<int>(team.size()); i++) {
					standing += team.member(i)->hp > 0 ? 1 : 0;
				}
				pokemon.hp = std::max(standing > 1 ? 0 : 1, pokemon.hp - std::max(1, most * percent / 100));
				team.setMember(*index, pokemon);
			}
			return ska::NodeValue{};
		});
	});

	m_builder.bindField("release", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ Team{ worldState.getSaveGame().getPathName() }.remove(Int(params[0])) };
	});

	m_builder.bindField("boxed", [&worldState](std::vector<ska::NodeValue>) { return ska::NodeValue{ worldState.boxed() }; });
	m_builder.bindField("boxSize", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(Team::Box(worldState.getSaveGame().getPathName()).size()) };
	});
	m_builder.bindField("size", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(Team{ worldState.getSaveGame().getPathName() }.size()) };
	});

	m_builder.bindField("setLevel", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		const auto level = Int(params[1]);
		return AfterStep(vm, [&worldState, index, level]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			auto pokemon = team.member(index);
			if (!pokemon.has_value() || level < 1 || level > 100) {
				return ska::NodeValue{ false };
			}
			auto& rules = worldState.getBattleRules();
			const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" };
			const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
			pokemon->experience = rules.levelExperience(level, needed);
			// The first moves it learns, none forgotten for a later one (a player who says no ; the latest ones : a new Pokemon)
			auto learned = LearnableSkills(data);
			std::stable_sort(learned.begin(), learned.end(), [](const LearnableSkill& a, const LearnableSkill& b) { return a.level < b.level; });
			// (But the ones of the level 1, the first to be forgotten, once there are others)
			const auto others = std::count_if(learned.begin(), learned.end(), [level](const LearnableSkill& s) { return s.level > 1 && s.level <= level; });
			if (others >= MovesetSize) {
				learned.erase(std::remove_if(learned.begin(), learned.end(), [](const LearnableSkill& s) { return s.level <= 1; }), learned.end());
			}
			pokemon->skills.clear();
			for (const auto& skill : learned) {
				if (skill.level <= level && pokemon->skills.size() < static_cast<std::size_t>(MovesetSize)) {
					pokemon->skills.push_back(skill.index);
				}
			}
			// (Its file keeps the slots it is not given : none there)
			pokemon->skills.resize(static_cast<std::size_t>(MovesetSize), -1);
			pokemon->hp = rules.maxHp(data.exists("BaseStats hp") ? data.get<int>("BaseStats hp") : 10, level);
			team.setMember(index, *pokemon);
			return ska::NodeValue{ true };
		});
	});
	m_builder.bindField("speciesOf", [](std::vector<ska::NodeValue> params) {
		const auto file = "./Data/Monsters/" + std::to_string(Int(params[0])) + ".ini";
		if (!std::ifstream{ file }.good()) {
			return ska::NodeValue{ std::make_shared<std::string>() };
		}
		const auto data = ska::IniReader{ file };
		return ska::NodeValue{ std::make_shared<std::string>(data.exists("Description name") ? data.get<std::string>("Description name") : std::string{}) };
	});
	m_builder.bindField("hasType", [&worldState](std::vector<ska::NodeValue> params) {
		const auto pokemon = Team{ worldState.getSaveGame().getPathName() }.member(Int(params[0]));
		if (!pokemon.has_value()) {
			return ska::NodeValue{ false };
		}
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" };
		const auto is = [&data, type = String(params[1])](const std::string& key) { return data.exists(key) && data.get<std::string>(key) == type; };
		return ska::NodeValue{ is("Description type1") || is("Description type2") };
	});
	m_builder.bindField("species", [&worldState](std::vector<ska::NodeValue> params) {
		const auto pokemon = Team{ worldState.getSaveGame().getPathName() }.member(Int(params[0]));
		if (!pokemon.has_value()) {
			return ska::NodeValue{ std::make_shared<std::string>() };
		}
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" };
		return ska::NodeValue{ std::make_shared<std::string>(data.exists("Description name") ? data.get<std::string>("Description name") : std::to_string(pokemon->id)) };
	});

	m_builder.bindField("hp", [&worldState](std::vector<ska::NodeValue> params) {
		const auto pokemon = Team{ worldState.getSaveGame().getPathName() }.member(Int(params[0]));
		return ska::NodeValue{ static_cast<ska::Integer>(pokemon.has_value() ? pokemon->hp : 0) };
	});

	m_builder.bindField("skills", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		return AfterStep(vm, [&worldState, index]() {
			auto names = std::make_shared<ska::NodeValueArrayRaw>();
			const auto pokemon = Team{ worldState.getSaveGame().getPathName() }.member(index);
			if (pokemon.has_value()) {
				const auto learnable = LearnableSkills(ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" });
				for (const auto skill : TeamMoveset(worldState, index)) {
					const auto found = std::find_if(learnable.begin(), learnable.end(), [skill](const LearnableSkill& s) { return s.index == skill; });
					names->push_back(ska::NodeValue{ std::make_shared<std::string>(found != learnable.end() ? found->name : "?") });
				}
			}
			return ska::NodeValue{ ska::NodeValueArray{ std::move(names) } };
		});
	});

	m_builder.bindField("learnable", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		const auto from = Int(params[1]);
		const auto to = Int(params[2]);
		return AfterStep(vm, [&worldState, index, from, to]() {
			auto skills = std::make_shared<ska::NodeValueArrayRaw>();
			const auto pokemon = Team{ worldState.getSaveGame().getPathName() }.member(index);
			if (pokemon.has_value()) {
				const auto known = TeamMoveset(worldState, index);
				for (const auto skill : LearnedBetween(ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" }, from, to, known)) {
					skills->push_back(ska::NodeValue{ static_cast<ska::Integer>(skill) });
				}
			}
			return ska::NodeValue{ ska::NodeValueArray{ std::move(skills) } };
		});
	});

	m_builder.bindField("skillName", [&worldState](std::vector<ska::NodeValue> params) {
		const auto pokemon = Team{ worldState.getSaveGame().getPathName() }.member(Int(params[0]));
		const auto skill = Int(params[1]);
		auto name = std::string{};
		if (pokemon.has_value()) {
			for (const auto& s : LearnableSkills(ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" })) {
				if (s.index == skill) {
					name = s.name;
				}
			}
		}
		return ska::NodeValue{ std::make_shared<std::string>(name) };
	});

	m_builder.bindField("learn", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		const auto skill = Int(params[1]);
		const auto slot = Int(params[2]);
		return AfterStep(vm, [&worldState, index, skill, slot]() {
			auto team = Team{ worldState.getSaveGame().getPathName() };
			auto pokemon = team.member(index);
			if (!pokemon.has_value()) {
				return ska::NodeValue{ false };
			}
			pokemon->skills = TeamMoveset(worldState, index);
			if (std::find(pokemon->skills.begin(), pokemon->skills.end(), skill) != pokemon->skills.end()) {
				return ska::NodeValue{ false };
			}
			if (slot < 0) {
				if (static_cast<int>(pokemon->skills.size()) >= MovesetSize) {
					return ska::NodeValue{ false };
				}
				pokemon->skills.push_back(skill);
			} else if (slot < static_cast<int>(pokemon->skills.size())) {
				pokemon->skills[static_cast<std::size_t>(slot)] = skill;
			} else {
				return ska::NodeValue{ false };
			}
			team.setMember(index, *pokemon);
			SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Team : the Pokemon " << index << " learns the skill " << skill << (slot >= 0 ? " instead of the slot " + std::to_string(slot) : std::string{});
			return ska::NodeValue{ true };
		});
	});

	m_builder.bindField("level", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		return AfterStep(vm, [&worldState, index]() {
			const auto pokemon = Team{ worldState.getSaveGame().getPathName() }.member(index);
			if (!pokemon.has_value()) {
				return ska::NodeValue{ ska::Integer{ 0 } };
			}
			const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" };
			const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
			return ska::NodeValue{ static_cast<ska::Integer>(worldState.getBattleRules().level(pokemon->experience, needed)) };
		});
	});

	m_builder.bindField("heal", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		const auto amount = Int(params[1]);
		return AfterStep(vm, [&worldState, index, amount]() {
			HealTeamMember(worldState.getSaveGame().getPathName(), index, amount, worldState.getBattleRules());
			return ska::NodeValue{};
		});
	});

	m_builder.bindField("evolution", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		const auto level = Int(params[1]);
		return ska::NodeValue{ static_cast<ska::Integer>(TeamEvolution(worldState, index, level)) };
	});

	m_builder.bindField("evolve", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto index = Int(params[0]);
		const auto into = Int(params[1]);
		return AfterStep(vm, [&worldState, index, into]() { return ska::NodeValue{ EvolveTeamMember(worldState, index, into) }; });
	});

	m_builder.bindField("pokemonOut", [](std::vector<ska::NodeValue>) { NotAvailable("pokemonOut"); return ska::NodeValue{}; });

	m_builder.generate();
}

InterfaceScriptModule::InterfaceScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "interface") {
	(void) entityManager;
	(void) ged;
	(void) worldState;

	m_builder.bindField("hideInterface", [&ged](std::vector<ska::NodeValue> params) {
		auto event = InterfaceEvent{};
		event.hidden = params[0].nodeval<bool>();
		ged.ska::Observable<InterfaceEvent>::notifyObservers(event);
		return ska::NodeValue{};
	});

	m_builder.bindField("shop", [](std::vector<ska::NodeValue>) { NotAvailable("shop"); return ska::NodeValue{}; });

	

	m_builder.generate();
}

BattleScriptModule::~BattleScriptModule() = default;

BattleScriptModule::BattleScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "battle"),
	m_wild(std::make_unique<WildPokemons>(entityManager)) {

	// The wild Pokemon on the map : "<monster> <level> <block x> <block y> <attitude>" each
	m_builder.bindField("wild", [this, &entityManager, &worldState](std::vector<ska::NodeValue>) {
		auto lines = std::make_shared<ska::NodeValueArrayRaw>();
		const auto blockSize = static_cast<float>(worldState.getWorld().getBlockSize());
		for (const auto entity : m_wild->getEntities()) {
			if (!entityManager.hasComponent<ska::PositionComponent>(entity) || !entityManager.hasComponent<FightComponent>(entity)) {
				continue;
			}
			const auto& position = entityManager.getComponent<ska::PositionComponent>(entity);
			const auto& fight = entityManager.getComponent<FightComponent>(entity);
			const auto& wild = entityManager.getComponent<WildPokemonComponent>(entity);
			lines->push_back(ska::NodeValue{ std::make_shared<std::string>(std::to_string(fight.opponentScriptId) + " " + std::to_string(fight.level) + " " +
				std::to_string(std::lround(static_cast<float>(position.x) / blockSize)) + " " + std::to_string(std::lround(static_cast<float>(position.y) / blockSize)) + " " +
				Bearing(AttitudeName(wild.attitude), wild.grade, wild.pack, wild.lair)) });
		}
		return ska::NodeValue{ std::move(lines) };
	});

	// A wild Pokemon arrives near the player now (flying in, out of a hideout, walking in)
	m_builder.bindField("spawnWild", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.spawnWild(Int(params[0]), Int(params[1])) };
	});
	m_builder.bindField("guard", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.guard(Int(params[0]), Int(params[1]), String(params[2]), { Int(params[3]), Int(params[4]) });
		return ska::NodeValue{};
	});
	m_builder.bindField("guardLair", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.guard(Int(params[0]), Int(params[1]), String(params[2]), { Int(params[3]), Int(params[4]) }, String(params[5]));
		return ska::NodeValue{};
	});
	m_builder.bindField("guarded", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.guarded(String(params[0])) };
	});
	m_builder.bindField("ambush", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.ambush(Int(params[0]), Int(params[1]), String(params[2]), String(params[3]), { Int(params[4]), Int(params[5]) });
		return ska::NodeValue{};
	});
	m_builder.bindField("wildIn", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.wildIn({ Int(params[0]), Int(params[1]), Int(params[2]), Int(params[3]) })) };
	});
	m_builder.bindField("waitClear", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		const auto blocks = ska::Rectangle{ Int(params[0]), Int(params[1]), Int(params[2]), Int(params[3]) };
		const auto map = worldState.getMapName();
		// 1 : clear, -1 : the team beaten, the player gone
		const auto state = [&worldState, blocks, map]() {
			if (worldState.battleStage() != nullptr) {
				return 0;
			}
			const auto player = worldState.playerPosition();
			const auto x = player ? static_cast<int>(std::lround(player->x / 48.F)) : -1, y = player ? static_cast<int>(std::lround(player->y / 48.F)) : -1;
			// (In its walls : in a doorway, it is out)
			if (worldState.getMapName() != map || x <= blocks.x || y <= blocks.y || x >= blocks.x + blocks.w - 1 || y >= blocks.y + blocks.h - 1
				|| !Team{ worldState.getSaveGame().getPathName() }.firstAble().has_value()) {
				return -1;
			}
			return worldState.wildIn(blocks) == 0 ? 1 : 0;
		};
		vm.suspendUntil([state]() { return state() != 0; }, [state]() { return ska::NodeValue{ state() == 1 }; });
		return ska::NodeValue{};
	});
	m_builder.bindField("spawnGraded", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.spawnWild(Int(params[0]), Int(params[1]), String(params[2])) };
	});

	// The arrivals (Data/Battle/arrivals.miniska) : the script does not wait, the wild Pokemon is there once arrived
	m_builder.bindField("land", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.land(Int(params[0]), Int(params[1]), String(params[2]), { Int(params[3]), Int(params[4]) }, Int(params[5])) };
	});
	m_builder.bindField("emerge", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.emerge(Int(params[0]), Int(params[1]), String(params[2]), { Int(params[3]), Int(params[4]) }, { Int(params[5]), Int(params[6]) }, Int(params[7]), String(params[8])) };
	});
	m_builder.bindField("drop", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.drop(Int(params[0]), Int(params[1]), String(params[2]), { Int(params[3]), Int(params[4]) }, { Int(params[5]), Int(params[6]) }, Int(params[7])) };
	});
	m_builder.bindField("difficulty", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.getBattleRules().setDifficulty(Int(params[0]));
		return ska::NodeValue{};
	});
	m_builder.bindField("walkIn", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.walkIn(Int(params[0]), Int(params[1]), String(params[2])) };
	});

	// A battle against wild Pokemon (the first one, and the others of its group), the script waits for its end
	auto prepareBattle = [&vm, &entityManager, &ged, &worldState](const std::vector<std::pair<int, unsigned int>>& monsters, bool canFlee, Grade grade = Grade::Ordinary, std::optional<ska::Point<int>> from = std::nullopt) {
		if (worldState.battleStage() != nullptr) {
			SLOG_STATIC(ska::LogLevel::Error, GameScriptModule) << "Script : a battle cannot start during a battle";
			return false;
		}
		if (monsters.empty()) {
			throw std::runtime_error("a battle needs at least one wild pokemon");
		}
		for (const auto& [monster, level] : monsters) {
			if (!std::ifstream{ "./Data/Monsters/" + std::to_string(monster) + ".ini" }.good()) {
				throw std::runtime_error("no data for the pokemon " + std::to_string(monster) + " (Data/Monsters)");
			}
		}
		const auto* trainer = worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
		if (trainer == nullptr || !entityManager.hasComponent<ska::PositionComponent>(*trainer)) {
			throw std::runtime_error("a battle needs the player on the map");
		}

		// The wild Pokemon appears near the player (3 blocks on its right : the Pokemon of the player appears between them ;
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
			// No Pokemon of the team can fight : no battle, lost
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

	m_builder.bindField("start", [startBattle](std::vector<ska::NodeValue> params) {
		const auto level = Int(params[1]);
		return startBattle({ { Int(params[0]), static_cast<unsigned int>(level < 1 ? 1 : level) } }, true);
	});

	// (The rules of the grade are scripts : called out of the step of this one, then the battle is waited for)
	const auto startGraded = [&vm, prepareBattle, &worldState](std::vector<ska::NodeValue> params) {
		const auto from = params.size() > 4 ? std::make_optional(ska::Point<int>{ Int(params[3]), Int(params[4]) }) : std::nullopt;
		const auto grade = GradeFromName(String(params[2]));
		const auto monster = Int(params[0]);
		const auto base = Int(params[1]);
		if (!std::ifstream{ "./Data/Monsters/" + std::to_string(monster) + ".ini" }.good()) {
			throw std::runtime_error("no data for the pokemon " + std::to_string(monster) + " (Data/Monsters)");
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
	m_builder.bindField("waitOver", [&vm, &worldState](std::vector<ska::NodeValue>) {
		if (worldState.battleStage() != nullptr) {
			vm.suspendUntil([&worldState]() { return worldState.battleStage() == nullptr; });
		}
		return ska::NodeValue{};
	});

	// (The tools : the Pokemon of the player played by the keys in the battle going on, not by the AI of SAD_BATTLE_AUTOPLAY)
	m_builder.bindField("keys", [&entityManager, &worldState](std::vector<ska::NodeValue> params) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || !entityManager.hasComponent<FighterComponent>(stage->player)) {
			return ska::NodeValue{ false };
		}
		entityManager.getComponent<FighterComponent>(stage->player).controlledByAI = !params[0].nodeval<bool>();
		return ska::NodeValue{ true };
	});

	m_builder.bindField("startWith", [startBattle](std::vector<ska::NodeValue> params) {
		const auto& monsters = params[0].nodeval<ska::NodeValueArray>();
		const auto& levels = params[1].nodeval<ska::NodeValueArray>();
		if (monsters == nullptr || levels == nullptr || monsters->size() != levels->size()) {
			throw std::runtime_error("Battle.startWith : one level for each pokemon");
		}
		auto group = std::vector<std::pair<int, unsigned int>>{};
		for (std::size_t index = 0; index < monsters->size(); index++) {
			const auto level = (*levels)[index].nodeval<ska::Integer>();
			group.emplace_back(static_cast<int>((*monsters)[index].nodeval<ska::Integer>()), static_cast<unsigned int>(level < 1 ? 1 : level));
		}
		return startBattle(group, params[2].nodeval<bool>());
	});

	// (The tools : a fighter of the battle going on, its middle at a pixel ; 0 the player's, 1 the first wild one)
	m_builder.bindField("put", [&entityManager, &worldState](std::vector<ska::NodeValue> params) {
		auto* stage = worldState.battleStage();
		const auto index = static_cast<std::size_t>(std::max(0, Int(params[0])));
		if (stage == nullptr || index >= stage->fighters.size() || !entityManager.hasComponent<ska::PositionComponent>(stage->fighters[index]) || !entityManager.hasComponent<ska::HitboxComponent>(stage->fighters[index])) {
			return ska::NodeValue{ false };
		}
		const auto fighter = stage->fighters[index];
		const auto& position = entityManager.getComponent<ska::PositionComponent>(fighter);
		const auto middle = ska::PositionComponent::getCenterPosition(position, entityManager.getComponent<ska::HitboxComponent>(fighter));
		CustomEntityManager::place(entityManager, worldState.getSpace(), fighter,
			ska::Point<float>{ static_cast<float>(position.x) + static_cast<float>(Int(params[1])) - middle.x, static_cast<float>(position.y) + static_cast<float>(Int(params[2])) - middle.y });
		return ska::NodeValue{ true };
	});
	m_builder.bindField("battles", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.battles()) };
	});

	m_builder.bindField("lastWon", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ worldState.lastBattleWon() };
	});

	m_builder.bindField("lastFled", [&worldState](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ worldState.lastBattleFled() };
	});

	// A message of the battle (the dialog window) : the script waits until the player closes it. With SAD_BATTLE_AUTOPLAY
	// (nobody plays), it closes by itself after a moment, as if the action key was pressed
	m_builder.bindField("message", [&vm, &ged](std::vector<ska::NodeValue> params) {
		auto closed = std::make_shared<bool>(false);
		ShowDialog(ged, String(params[0]), false, [closed](bool) { *closed = true; });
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
	m_builder.bindField("announce", [&worldState](std::vector<ska::NodeValue> params) {
		if (auto* stage = worldState.battleStage(); stage != nullptr) {
			stage->announce(String(params[0]));
		}
		return ska::NodeValue{};
	});

	// The scene of an evolution : the script waits for its end
	m_builder.bindField("evolve", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		auto* stage = worldState.battleStage();
		const auto member = Team{ worldState.getSaveGame().getPathName() }.member(Int(params[0]));
		if (stage == nullptr || !member.has_value()) {
			return ska::NodeValue{ false };
		}
		stage->evolution = BattleEvolution{};
		stage->evolution.active = true;
		stage->evolution.from = member->id;
		stage->evolution.to = Int(params[1]);
		vm.suspendUntil([&worldState]() {
			const auto* current = worldState.battleStage();
			return current == nullptr || current->evolution.time >= BattleEvolution::Duration;
		}, []() { return ska::NodeValue{ true }; });
		return ska::NodeValue{};
	});

	m_builder.bindField("item", [&worldState](std::vector<ska::NodeValue> params) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight || stage->turn.active()) {
			return ska::NodeValue{ false };
		}
		stage->itemRequested = Int(params[0]);
		return ska::NodeValue{ true };
	});

	m_builder.bindField("fillBond", [&worldState](std::vector<ska::NodeValue>) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight) {
			return ska::NodeValue{ false };
		}
		stage->bond = BattleStage::BondFull;
		return ska::NodeValue{ true };
	});

	m_builder.bindField("switchTo", [&worldState](std::vector<ska::NodeValue> params) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight || stage->turn.active()) {
			return ska::NodeValue{ false };
		}
		stage->switchRequested = Int(params[0]);
		return ska::NodeValue{ true };
	});

	// The arena of the master turns against the player (its second phase : Data/Battle/steps.miniska turn) : waves of zones painted
	// near the Pokemon of the player, struck by a skill (Data/Skills/<skill>.ini) of the master. "" : over
	m_builder.bindField("arena", [&worldState](std::vector<ska::NodeValue> params) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight) {
			return ska::NodeValue{ false };
		}
		const auto skill = String(params[0]);
		stage->hazards.clear();
		stage->arenaTurn = ArenaRules{};
		if (skill.empty()) {
			return ska::NodeValue{ true };
		}
		SkillFactory::Load(stage->arenaTurn.skill, "./Data/Skills/" + skill + ".ini", worldState.getWorld().getBlockSize());
		if (stage->arenaTurn.skill.name.empty()) {
			return ska::NodeValue{ false };
		}
		stage->arenaTurn.period = static_cast<unsigned int>(std::max(500, Int(params[1])));
		stage->arenaTurn.warning = static_cast<unsigned int>(std::max(200, Int(params[2])));
		stage->arenaTurn.radius = static_cast<float>(std::max(8, Int(params[3])));
		stage->arenaTurn.count = std::max(1, Int(params[4]));
		stage->arenaTurn.next = stage->arenaTurn.period / 2;
		stage->arenaTurn.on = true;
		return ska::NodeValue{ true };
	});

	m_builder.bindField("clashFloor", [&worldState](std::vector<ska::NodeValue> params) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr) {
			return ska::NodeValue{ false };
		}
		stage->clashFloor = std::max(0, std::min(99, Int(params[0])));
		return ska::NodeValue{ true };
	});

	m_builder.bindField("clash", [&worldState](std::vector<ska::NodeValue>) {
		auto* stage = worldState.battleStage();
		if (stage == nullptr || stage->phase() != BattlePhase::Fight || stage->turn.active()) {
			return ska::NodeValue{ false };
		}
		stage->clashRequested = true;
		return ska::NodeValue{ true };
	});

	m_builder.generate();
}

SaveScriptModule::SaveScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "save") {
	(void) ged;

	m_builder.bindField("save", [&entityManager, &worldState](std::vector<ska::NodeValue>) {
		const auto* trainer = worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
		if (trainer == nullptr || !entityManager.hasComponent<ska::PositionComponent>(*trainer)) {
			return ska::NodeValue{ false };
		}
		worldState.saveGame();
		return ska::NodeValue{ true };
	});
	// The tools : the save kept aside under a name, put back and read again in place (a clean state for each case)
	m_builder.bindField("snapshot", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.snapshot(String(params[0])) };
	});
	m_builder.bindField("restore", [&vm, &worldState](std::vector<ska::NodeValue> params) {
		if (!worldState.restore(String(params[0]))) {
			return ska::NodeValue{ false };
		}
		// (Its chunks' characters at the next step : the script waits for them)
		vm.suspendUntil([&worldState]() { return !worldState.restoring(); }, []() { return ska::NodeValue{ true }; });
		return ska::NodeValue{};
	});

	m_builder.generate();
}

InventoryScriptModule::InventoryScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "inventory") {
	(void) entityManager;
	(void) ged;
	auto& bag = worldState.getBag();

	m_builder.bindField("count", [&bag](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(bag.count(Int(params[0]))) };
	});
	m_builder.bindField("items", [&bag](std::vector<ska::NodeValue>) {
		auto items = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto item : bag.items()) {
			items->push_back(ska::NodeValue{ static_cast<ska::Integer>(item) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(items) } };
	});
	m_builder.bindField("description", [](std::vector<ska::NodeValue> params) {
		const auto data = Bag::data(Int(params[0]));
		return ska::NodeValue{ std::make_shared<std::string>(data.has_value() ? data->description : "") };
	});
	m_builder.bindField("add", [&bag](std::vector<ska::NodeValue> params) {
		bag.add(Int(params[0]), Int(params[1]));
		return ska::NodeValue{};
	});
	m_builder.bindField("remove", [&bag](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ bag.remove(Int(params[0]), Int(params[1])) };
	});
	m_builder.bindField("money", [&bag](std::vector<ska::NodeValue>) {
		return ska::NodeValue{ static_cast<ska::Integer>(bag.money()) };
	});
	m_builder.bindField("earn", [&bag](std::vector<ska::NodeValue> params) {
		bag.earn(Int(params[0]));
		return ska::NodeValue{};
	});
	m_builder.bindField("pay", [&bag](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ bag.pay(Int(params[0])) };
	});
	m_builder.bindField("name", [](std::vector<ska::NodeValue> params) {
		const auto item = Bag::data(Int(params[0]));
		return ska::NodeValue{ std::make_shared<std::string>(item.has_value() ? item->name : "") };
	});
	m_builder.bindField("price", [](std::vector<ska::NodeValue> params) {
		const auto item = Bag::data(Int(params[0]));
		return ska::NodeValue{ static_cast<ska::Integer>(item.has_value() ? item->price : 0) };
	});
	m_builder.bindField("use", [&vm, &bag, &worldState](std::vector<ska::NodeValue> params) {
		const auto item = Int(params[0]);
		const auto pokemon = Int(params[1]);
		return AfterStep(vm, [&bag, &worldState, item, pokemon]() {
			return ska::NodeValue{ UseItem(worldState, bag, item, pokemon) };
		});
	});

	m_builder.generate();
}

GameScriptModules::GameScriptModules(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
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
	clash(vm, entityManager, worldState) {
}

CarnetScriptModule::CarnetScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "carnet") {
	(void) entityManager;
	(void) ged;
	m_builder.bindField("stage", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().stage(Int(params[0]))) };
	});
	m_builder.bindField("count", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().count(static_cast<Carnet::Stage>(std::clamp(Int(params[0]), 1, 3)))) };
	});
	m_builder.bindField("species", [&worldState](std::vector<ska::NodeValue>) {
		auto species = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto id : worldState.getCarnet().species()) {
			species->push_back(ska::NodeValue{ static_cast<ska::Integer>(id) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(species) } };
	});
	// The notes of a species (0 : none) : the level of the zone it was seen first in, the highest level met, its battles
	m_builder.bindField("zone", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().entry(Int(params[0])).zone) };
	});
	m_builder.bindField("highest", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().entry(Int(params[0])).level) };
	});
	m_builder.bindField("battles", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(worldState.getCarnet().entry(Int(params[0])).fought) };
	});
	m_builder.bindField("types", [](std::vector<ska::NodeValue> params) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		const auto file = "./Data/Monsters/" + std::to_string(Int(params[0])) + ".ini";
		if (std::ifstream{ file }.good()) {
			const auto data = ska::IniReader{ file };
			for (const auto* key : { "Description type1", "Description type2" }) {
				if (data.exists(key) && data.get<std::string>(key) != "Aucun") {
					values->push_back(ska::NodeValue{ std::make_shared<std::string>(data.get<std::string>(key)) });
				}
			}
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	});
	m_builder.bindField("claimed", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.getCarnet().claimed(*params[0].nodeval<ska::StringShared>()) };
	});
	m_builder.bindField("claims", [&worldState](std::vector<ska::NodeValue> params) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& text : worldState.getCarnet().claims(*params[0].nodeval<ska::StringShared>())) {
			values->push_back(ska::NodeValue{ std::make_shared<std::string>(text) });
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	});
	m_builder.bindField("claim", [&worldState](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ worldState.getCarnet().claim(*params[0].nodeval<ska::StringShared>()) };
	});
	m_builder.bindField("see", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.carnetSee(Int(params[0]), 0);
		return ska::NodeValue{};
	});
	m_builder.generate();
}

WalkerScriptModule::WalkerScriptModule(ska::scripting::ScriptVM& vm, CustomEntityManager& entityManager, PokemonGameEventDispatcher& ged, WorldState& worldState) :
	GameScriptModule(vm, "walker") {
	(void) ged;
	// Nothing without the development console : a game played does not walk by itself
	const auto order = [&vm, &worldState](const std::function<void(Walker&)>& give) {
		// (The web : its console is DevHooks, SAD_WEB_CONSOLE)
		if (!ska::DevConsole::get().opened() && std::getenv("SAD_WEB_CONSOLE") == nullptr) {
			throw std::runtime_error("Walker : only with the development console (SKA_CONSOLE, SAD_WEB_CONSOLE)");
		}
		if (worldState.walker().busy()) {
			throw std::runtime_error("Walker : an order is already going on");
		}
		give(worldState.walker());
		vm.suspendUntil([&worldState]() { return !worldState.walker().busy(); }, [&worldState]() { return ska::NodeValue{ std::make_shared<std::string>(worldState.walker().answer()) }; });
		return ska::NodeValue{};
	};
	m_builder.bindField("to", [order](std::vector<ska::NodeValue> params) {
		const auto block = ska::Point<int>{ Int(params[0]), Int(params[1]) };
		return order([block](Walker& walker) { walker.to(block); });
	});
	m_builder.bindField("use", [order](std::vector<ska::NodeValue> params) {
		const auto block = ska::Point<int>{ Int(params[0]), Int(params[1]) };
		const auto side = Int(params[2]);
		return order([block, side](Walker& walker) { walker.use(block, side); });
	});
	m_builder.bindField("useNamed", [order, &entityManager, &worldState](std::vector<ska::NodeValue> params) {
		const auto* entity = worldState.getEntityLocator().getEntityId(String(params[0]));
		if (entity == nullptr || !entityManager.hasComponent<ska::PositionComponent>(*entity)) {
			throw std::runtime_error("Walker : no \"" + String(params[0]) + "\" on the map");
		}
		const auto& position = entityManager.getComponent<ska::PositionComponent>(*entity);
		const auto block = ska::Point<int>{ static_cast<int>(std::lround(static_cast<float>(position.x) / 48.F)), static_cast<int>(std::lround(static_cast<float>(position.y) / 48.F)) };
		const auto side = Int(params[1]);
		return order([block, side](Walker& walker) { walker.use(block, side); });
	});
	m_builder.bindField("settle", [order](std::vector<ska::NodeValue>) { return order([](Walker& walker) { walker.settle(); }); });
	m_builder.bindField("way", [&worldState](std::vector<ska::NodeValue> params) {
		if (!ska::DevConsole::get().opened() && std::getenv("SAD_WEB_CONSOLE") == nullptr) {
			throw std::runtime_error("Walker : only with the development console (SKA_CONSOLE, SAD_WEB_CONSOLE)");
		}
		return ska::NodeValue{ std::make_shared<std::string>(worldState.walker().way({ Int(params[0]), Int(params[1]) })) };
	});
	m_builder.bindField("care", [&worldState](std::vector<ska::NodeValue> params) {
		worldState.walker().care(params[0].nodeval<bool>());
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
		made.parent = Int(parent);
		return made;
	};
	const auto add = [screen](Ui::ScreenNode made) {
		return ska::NodeValue{ static_cast<ska::Integer>(screen().add(std::move(made))) };
	};
	const auto box = [](const std::vector<ska::NodeValue>& params, std::size_t from) {
		return Ui::ScreenBox{ Int(params[from]), Int(params[from + 1]), Int(params[from + 2]), Int(params[from + 3]) };
	};
	const auto find = [screen](const ska::NodeValue& id, const std::function<void(Ui::ScreenNode&)>& change) {
		auto* found = screen().find(Int(id));
		if (found != nullptr) {
			change(*found);
		} else if (screen().active()) {
			throw std::runtime_error("no node " + std::to_string(Int(id)) + " on the screen");
		}
		return ska::NodeValue{};
	};

	m_builder.bindField("open", [&vm, &worldState, screen](std::vector<ska::NodeValue>) {
		const auto size = worldState.getCamera().getScreenSize();
		const auto available = worldState.battleStage() == nullptr && !worldState.menuOpen();
		const auto opened = available && screen().open(vm.context().life, size.x, size.y);
		// (The tools read it)
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "Screen : " << (opened ? "opened" : "not opened") << " by " << vm.context().name;
		return ska::NodeValue{ opened };
	});
	m_builder.bindField("openBattle", [&vm, &worldState, screen](std::vector<ska::NodeValue>) {
		const auto size = worldState.getCamera().getScreenSize();
		return ska::NodeValue{ worldState.battleStage() != nullptr && screen().open(vm.context().life, size.x, size.y, true) };
	});
	m_builder.bindField("limit", [screen](std::vector<ska::NodeValue> params) {
		screen().limit(static_cast<unsigned int>(std::max(0, Int(params[0]))));
		return ska::NodeValue{};
	});
	m_builder.bindField("track", [find](std::vector<ska::NodeValue> params) {
		const auto name = String(params[1]);
		return find(params[0], [&name](Ui::ScreenNode& n) { n.track = name; });
	});
	m_builder.bindField("hotkey", [find](std::vector<ska::NodeValue> params) {
		const auto key = Int(params[1]);
		return find(params[0], [key](Ui::ScreenNode& n) { n.hotkey = key; });
	});
	m_builder.bindField("close", [screen](std::vector<ska::NodeValue>) { screen().close(); return ska::NodeValue{}; });
	m_builder.bindField("width", [screen](std::vector<ska::NodeValue>) { return ska::NodeValue{ static_cast<ska::Integer>(screen().width()) }; });
	m_builder.bindField("height", [screen](std::vector<ska::NodeValue>) { return ska::NodeValue{ static_cast<ska::Integer>(screen().height()) }; });
	m_builder.bindField("push", [screen](std::vector<ska::NodeValue>) { screen().push(); return ska::NodeValue{}; });
	m_builder.bindField("pop", [screen](std::vector<ska::NodeValue>) { screen().pop(); return ska::NodeValue{}; });
	m_builder.bindField("clear", [screen](std::vector<ska::NodeValue>) { screen().clear(); return ska::NodeValue{}; });

	m_builder.bindField("fill", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Fill, params[0]);
		made.color = Ui::GamePalette().parse(String(params[1]));
		made.box = box(params, 2);
		return add(std::move(made));
	});
	m_builder.bindField("panel", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Panel, params[0]);
		made.image = String(params[1]);
		made.corner = Int(params[2]);
		made.alpha = std::clamp(Int(params[3]), 0, 255);
		made.box = box(params, 4);
		return add(std::move(made));
	});
	m_builder.bindField("item", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Item, params[0]);
		made.key = String(params[1]);
		made.image = String(params[2]);
		made.focusedImage = String(params[3]);
		made.corner = Int(params[4]);
		made.alpha = std::clamp(Int(params[5]), 0, 255);
		made.box = box(params, 6);
		return add(std::move(made));
	});
	m_builder.bindField("text", [node, add](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Text, params[0]);
		made.text = String(params[1]);
		made.size = std::clamp(Int(params[2]), 6, 96);
		made.color = made.focusedColor = Ui::GamePalette().parse(String(params[3]));
		made.outline = Int(params[4]);
		made.align = String(params[5]);
		if (made.align != "left" && made.align != "center" && made.align != "right") {
			throw std::runtime_error("\"" + made.align + "\" is not an alignment (left, center, right)");
		}
		made.box = Ui::ScreenBox{ Int(params[6]), Int(params[7]), 0, 0 };
		return add(std::move(made));
	});
	m_builder.bindField("sprite", [node, add](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Sprite, params[0]);
		made.monster = Int(params[1]);
		made.scale = static_cast<float>(params[2].nodeval<double>());
		made.box = Ui::ScreenBox{ Int(params[3]), Int(params[4]), 0, 0 };
		return add(std::move(made));
	});
	m_builder.bindField("bar", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Bar, params[0]);
		made.ratio = static_cast<float>(params[1].nodeval<double>());
		made.color = Ui::GamePalette().parse(String(params[2]));
		made.box = box(params, 3);
		return add(std::move(made));
	});
	m_builder.bindField("image", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Image, params[0]);
		made.file = String(params[1]);
		made.box = box(params, 2);
		return add(std::move(made));
	});
	m_builder.bindField("sheet", [node, add](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Sheet, params[0]);
		made.monster = Int(params[1]);
		made.scale = static_cast<float>(params[2].nodeval<double>());
		made.alpha = std::clamp(Int(params[3]), 0, 255);
		made.box = Ui::ScreenBox{ Int(params[4]), Int(params[5]), 0, 0 };
		return add(std::move(made));
	});
	m_builder.bindField("exists", [](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ std::ifstream{ String(params[0]) }.good() };
	});
	m_builder.bindField("paragraph", [node, add](std::vector<ska::NodeValue> params) {
		// (The big texts : fewer letters a line, higher lines)
		const auto large = Ui::LargeText();
		const auto letters = std::max(1, Int(params[2]));
		const auto lines = Ui::Wrap(String(params[1]), static_cast<std::size_t>(large ? std::max(1, letters * 10 / 13) : letters));
		const auto lineHeight = large ? Int(params[3]) * 5 / 4 : Int(params[3]);
		for (auto i = 0; i < static_cast<int>(lines.size()); i++) {
			auto made = node(Ui::NodeKind::Text, params[0]);
			made.text = lines[static_cast<std::size_t>(i)];
			made.size = std::clamp(Int(params[4]), 6, 96);
			made.color = made.focusedColor = Ui::GamePalette().parse(String(params[5]));
			made.align = "left";
			made.box = Ui::ScreenBox{ Int(params[6]), Int(params[7]) + i * lineHeight, 0, 0 };
			add(std::move(made));
		}
		return ska::NodeValue{ static_cast<ska::Integer>(lines.size()) };
	});
	m_builder.bindField("group", [find](std::vector<ska::NodeValue> params) {
		const auto group = String(params[1]);
		return find(params[0], [&group](Ui::ScreenNode& n) { n.group = group; });
	});
	m_builder.bindField("adjustable", [find](std::vector<ska::NodeValue> params) {
		return find(params[0], [](Ui::ScreenNode& n) { n.adjustable = true; });
	});
	m_builder.bindField("slider", [find](std::vector<ska::NodeValue> params) {
		return find(params[0], [](Ui::ScreenNode& n) { n.slider = true; });
	});
	m_builder.bindField("whenFocused", [find](std::vector<ska::NodeValue> params) {
		return find(params[0], [](Ui::ScreenNode& n) { n.onlyFocused = true; });
	});
	m_builder.bindField("bob", [find](std::vector<ska::NodeValue> params) {
		return find(params[0], [](Ui::ScreenNode& n) { n.bob = true; });
	});
	m_builder.bindField("slid", [screen](std::vector<ska::NodeValue>) { return ska::NodeValue{ static_cast<ska::Integer>(screen().slid()) }; });
	m_builder.bindField("setText", [find](std::vector<ska::NodeValue> params) {
		const auto text = String(params[1]);
		return find(params[0], [&text](Ui::ScreenNode& n) { n.text = text; });
	});
	m_builder.bindField("focusColor", [find](std::vector<ska::NodeValue> params) {
		const auto color = Ui::GamePalette().parse(String(params[1]));
		return find(params[0], [&color](Ui::ScreenNode& n) { n.focusedColor = color; });
	});
	m_builder.bindField("slide", [find](std::vector<ska::NodeValue> params) {
		const auto x = Int(params[1]);
		const auto y = Int(params[2]);
		return find(params[0], [x, y](Ui::ScreenNode& n) { n.slideX = x; n.slideY = y; });
	});
	m_builder.bindField("focus", [screen](std::vector<ska::NodeValue> params) { screen().focus(String(params[0])); return ska::NodeValue{}; });
	m_builder.bindField("focused", [screen](std::vector<ska::NodeValue>) { return ska::NodeValue{ std::make_shared<std::string>(screen().focused()) }; });
	m_builder.bindField("notice", [screen](std::vector<ska::NodeValue> params) { screen().notice(String(params[0])); return ska::NodeValue{}; });

	m_builder.bindField("stretch", [node, add, box](std::vector<ska::NodeValue> params) {
		auto made = node(Ui::NodeKind::Stretch, params[0]);
		made.image = String(params[1]);
		made.color = Ui::GamePalette().parse(String(params[2]));
		made.box = box(params, 3);
		return add(std::move(made));
	});
	m_builder.bindField("tint", [find](std::vector<ska::NodeValue> params) {
		const auto color = Ui::GamePalette().parse(String(params[1]));
		return find(params[0], [&color](Ui::ScreenNode& n) { n.tinted = true; n.color = n.focusedColor = color; });
	});
	m_builder.bindField("font", [find](std::vector<ska::NodeValue> params) {
		const auto name = String(params[1]);
		if (name != "text" && name != "title" && name != "note") {
			throw std::runtime_error("\"" + name + "\" is not a font (text, title, note)");
		}
		return find(params[0], [&name](Ui::ScreenNode& n) { n.font = name == "title" ? 1 : (name == "note" ? 2 : 0); });
	});
	m_builder.bindField("large", [](std::vector<ska::NodeValue>) { return ska::NodeValue{ Ui::LargeText() }; });
	m_builder.bindField("part", [find, box](std::vector<ska::NodeValue> params) {
		const auto part = box(params, 1);
		return find(params[0], [&part](Ui::ScreenNode& n) { n.part = part; });
	});
	m_builder.bindField("fromRight", [find](std::vector<ska::NodeValue> params) {
		return find(params[0], [](Ui::ScreenNode& n) { n.fromRight = true; });
	});
	m_builder.bindField("health", [find](std::vector<ska::NodeValue> params) {
		return find(params[0], [](Ui::ScreenNode& n) { n.health = true; });
	});
	m_builder.bindField("pulse", [find](std::vector<ska::NodeValue> params) {
		const auto color = Ui::GamePalette().parse(String(params[1]));
		return find(params[0], [&color](Ui::ScreenNode& n) { n.pulses = true; n.pulseColor = color; });
	});
	m_builder.bindField("swell", [find](std::vector<ska::NodeValue> params) {
		const auto by = static_cast<float>(params[1].nodeval<double>());
		return find(params[0], [by](Ui::ScreenNode& n) { n.swell = by; });
	});
	const auto bind = [this, find](const std::string& verb, std::string Ui::ScreenNode::* name) {
		m_builder.bindField(verb, [find, name](std::vector<ska::NodeValue> params) {
			const auto value = String(params[1]);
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

	m_builder.bindField("wait", [&vm, &screen = worldState.screen()](std::vector<ska::NodeValue>) {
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
	m_builder.bindField("load", [&vm, &worldState, loaded, storage](std::vector<ska::NodeValue> params) {
		const auto box = params[0].nodeval<bool>();
		const auto from = std::max(0, Int(params[1]));
		const auto count = Int(params[2]);
		return AfterStep(vm, [&worldState, loaded, storage, box, from, count]() {
			const auto kept = storage();
			const auto& team = box ? kept.box() : kept.team();
			auto& sheets = loaded->sheets[box ? 1 : 0];
			sheets.clear();
			loaded->from[box ? 1 : 0] = from;
			for (auto index = from; index < std::min(team.size(), from + count); index++) {
				// (The moveset of a Pokemon of the team is chosen and saved, the first time)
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
			const auto at = Int(params[1]) - loaded->from[side];
			if (at < 0 || at >= static_cast<int>(loaded->sheets[side].size())) {
				throw std::runtime_error("Storage." + name + " : the place " + std::to_string(Int(params[1])) + " is not loaded (Storage.load)");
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
			if (!type.empty() && type != "Aucun") {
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

	m_builder.bindField("size", [storage, number](std::vector<ska::NodeValue> params) {
		const auto kept = storage();
		return number(params[0].nodeval<bool>() ? kept.box().size() : kept.team().size());
	});
	m_builder.bindField("capacity", [number](std::vector<ska::NodeValue> params) { return number(params[0].nodeval<bool>() ? Team::BoxSize : Team::MaxSize); });
	m_builder.bindField("spares", [storage](std::vector<ska::NodeValue> params) { return ska::NodeValue{ storage().team().spares(Int(params[0])) }; });
	m_builder.bindField("canExchange", [storage](std::vector<ska::NodeValue> params) { return ska::NodeValue{ storage().canExchange(Int(params[0]), Int(params[1])) }; });
	const auto done = [](const char* what, bool ok) {
		SLOG_STATIC(ska::LogLevel::Info, GameScriptModule) << "PC : " << what << (ok ? "" : " refused");
		return ska::NodeValue{ ok };
	};
	m_builder.bindField("deposit", [storage, done](std::vector<ska::NodeValue> params) { return done("put", storage().deposit(Int(params[0]))); });
	m_builder.bindField("withdraw", [storage, done](std::vector<ska::NodeValue> params) { return done("taken back", storage().withdraw(Int(params[0]))); });
	m_builder.bindField("exchange", [storage, done](std::vector<ska::NodeValue> params) { return done("exchanged", storage().exchange(Int(params[0]), Int(params[1]))); });
	m_builder.bindField("release", [storage, done](std::vector<ska::NodeValue> params) { return done("released", storage().release(params[0].nodeval<bool>(), Int(params[1]))); });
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
	m_builder.bindField("volume", [volume](std::vector<ska::NodeValue> params) {
		return ska::NodeValue{ static_cast<ska::Integer>(std::lround(volume(String(params[0])))) };
	});
	m_builder.bindField("setVolume", [&settings, unknown](std::vector<ska::NodeValue> params) {
		const auto& name = String(params[0]);
		const auto value = static_cast<float>(std::clamp(Int(params[1]), 0, 100)) / 100.F;
		if (name == "master") { settings.setMasterVolume(value); }
		else if (name == "music") { settings.setMusicVolume(value); }
		else if (name == "sound") { settings.setSoundVolume(value); }
		else { throw unknown(name); }
		return ska::NodeValue{};
	});
	m_builder.bindField("active", [&settings, unknown](std::vector<ska::NodeValue> params) {
		const auto& name = String(params[0]);
		if (name == "weather") { return ska::NodeValue{ settings.getWeatherActive() }; }
		if (name == "fog") { return ska::NodeValue{ settings.getFogActive() }; }
		throw unknown(name);
	});
	m_builder.bindField("setActive", [&settings, unknown](std::vector<ska::NodeValue> params) {
		const auto& name = String(params[0]);
		const auto value = params[1].nodeval<bool>();
		if (name == "weather") { settings.setWeather(value); }
		else if (name == "fog") { settings.setFog(value); }
		else { throw unknown(name); }
		return ska::NodeValue{};
	});
	m_builder.generate();
}
