#include "Dungeon/Layout.h"
#include "Core/Data/Events/SoundEvent.h"
#include <array>
#include <cctype>
#include "Generation/Noise.h"
#include <algorithm>
#include <chrono>
#include <set>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "Game/__internalConfig/LoggerConfig.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include <chipmunk/chipmunk.h>
#include "../Dev/Walker.h"
#include <cmath>
#include "Graphic/System/GraphicSystem.h"
#include "Graphic/Texture.h"
#include "Graphic/System/ShadowSystem.h"
#include "Graphic/System/AnimationSystem.h"
#include "Graphic/System/DeleterSystem.h"
#include "../Control/ExploreCameraStrategy.h"
#include "../Control/GridMovementComponent.h"
#include "../../Graphic/CharsetSheet.h"
#include "Core/Utils/TimeUtils.h"
#include "Base/Values/Strings/StringUtils.h"
#include "Core/Utils/RectangleUtils.h"
#include "Core/Rectangle.h"
#include "Base/IO/Readers/IniReader.h"
#include "AI/IARandomMovementComponent.h"
#include "AI/IADefinedMovementComponent.h"
#include "WorldState.h"
#include "WildSpawner.h"
#include "Dungeon/Floors.h"
#include <cstdio>
#include "../../Graphic/GUI/MemoryPictures.h"
#include "Generation/InfiniteFiles.h"
#include "Peddlers.h"
#include "Storm.h"
#include "Roof.h"
#include "Haunt.h"
#include "Charge.h"
#include "Game/Gameplay/Control/TrainerThings.h"
#include "../Mobs/MobDraw.h"
#include "Chunks/Season.h"
#include "Generation/Region.h"
#include "DevHooks.h"
#include "../Control/GridMovementComponent.h"
#include "../Mobs/WildCreatureComponent.h"
#include "../Data/Settings.h"
#include "../../Utils/IDs.h"
#include "Core/Exceptions/CorruptedFileException.h"
#include "../Fight/FightComponent.h"
#include "../CustomEntityManager.h"
#include "Core/Draw/DrawableContainer.h"
#include "../../Graphic/CreatureAnimationSystem.h"
#include "../../Script/ScriptConstants.h"
#include "Base/IO/Files/FileUtils.h"
#include "Scripting/ScriptVM.h"
#include "Scripting/EngineModule.h"
#include "../Fight/BattleRules.h"
#include "../Data/Team.h"
#include "../Control/InputHooks.h"
#include "Angler.h"
#include "../Control/PlayerControls.h"
#include "Graphic/GraphicComponent.h"
#include "../../Script/GameScriptModule.h"
#include "ChunkOwnedComponent.h"
#include "Core/ECS/Basics/Script/ScriptSleepComponent.h"
#include "Physic/SpaceSystem.h"
#include "Physic/MovementSystem.h"
#include "Core/CodeDebug/CodeDebug.h"
#include "Physic/ZGravityForceSystem.h"
#include "../Mobs/ArrivalComponent.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "MapNames.h"
#include "Sizes.h"
#include "Base/IO/Assets.h"
#include "Borders/Borders.h"
#include <string_view>

//#define PKMN_DRAW_DBG_SHAPES

WorldState::WorldState(CustomEntityManager& em, CreatureGameEventDispatcher& ed, Settings& settings) :
	SubObserver<ska::GameEvent>(std::bind(&WorldState::onGameEvent, this, std::placeholders::_1), ed),
	m_settings(settings), 
	m_saveManager(em, ed, DefaultSaveName()),
	m_bag(ed),
	m_worldBGM(DEFAULT_BGM), 
	m_eventDispatcher(ed),
	m_entityManager(em),
	m_entityLocator(ed),
	m_entityHandles(ed),
	m_correspondanceMapper("Resources/Chipsets/corr.png"),
	m_mapName(m_saveManager.getStartMapName()),
	m_world(ed, WorldStreamer::BlockSize),
	m_debugDrawer(ed, em, m_entityLocator, WorldStreamer::BlockSize) {

	m_chunkEntities = std::make_unique<ChunkEntities>(m_entityManager, *this);
	m_streamer = std::make_unique<WorldStreamer>(m_world, m_correspondanceMapper, *m_chunkEntities);
	m_streamer->setChosenSeasons([this](int rx, int ry) -> std::optional<chunks::Season> {
		const auto chosen = m_saveManager.getGameVariable("season_" + std::to_string(rx) + "_" + std::to_string(ry));
		if (chosen < 1 || chosen > chunks::SeasonCount) {
			return std::nullopt;
		}
		return static_cast<chunks::Season>(chosen - 1);
	});

	m_streamer->setCrossingSeasons([this](int k) { return static_cast<int>(m_saveManager.getGameVariable("passage_" + std::to_string(k))); });
	m_streamer->setVariables([this](const std::string& name) { return static_cast<int>(m_saveManager.getGameVariable(name)); });

	m_scripts = std::make_unique<ska::scripting::ScriptVM>();
	m_engineScriptModule = std::make_unique<ska::scripting::EngineModule>(*m_scripts, m_entityManager, m_entityLocator, m_entityHandles, &m_saveManager);
	// Scripts can hide a character (Engine.disableComponent(character, "GraphicComponent"))
	m_engineScriptModule->registerComponent<ska::GraphicComponent>("GraphicComponent");
	m_walker = std::make_unique<Walker>(m_entityManager, *this);
	m_wildlife = std::make_unique<WildSpawner>(*this);
	m_peddlers = std::make_unique<Peddlers>(m_entityManager, *this);
	m_storm = std::make_unique<Storm>(m_entityManager, *this);
	m_roof = std::make_unique<Roof>(m_entityManager, *this);
	m_haunt = std::make_unique<Haunt>(*this);
	m_charge = std::make_unique<Charge>(*this);
	m_angler = std::make_unique<Angler>(m_eventDispatcher, m_entityManager, *this);
	m_gameScriptModules = std::make_unique<GameScriptModules>(*m_scripts, m_entityManager, m_eventDispatcher, *this);
	// The code sent to the development console (tools/ska-console eval) sees the game modules, under their usual names
	for (const auto* prelude : { "GameDialog = import \"bind:game.dialog\"", "Character = import \"bind:game.character\"",
		"Map = import \"bind:game.map\"", "Party = import \"bind:game.party\"", "Interface = import \"bind:game.interface\"",
		"Battle = import \"bind:game.battle\"", "Save = import \"bind:game.save\"", "Bag = import \"bind:game.inventory\"", "Carnet = import \"bind:game.carnet\"", "Walker = import \"bind:game.walker\"", "Audio = import \"bind:game.audio\"" }) {
		m_scripts->addConsolePrelude(prelude);
	}
	m_battleRules = std::make_unique<BattleRules>(*m_scripts);
	m_scripts->declareEvent("battle.won");
	m_scripts->declareEvent("battle.lost");
	m_scripts->declareEvent("battle.fled");
	m_scripts->declareEvent(InputHooks::Action);
	m_scripts->declareEvent(InputHooks::Jump);

	ska::IniReader reader(SaveDirectory() + m_saveManager.getPathName() + "/trainer.ini");

	m_posHero.x = reader.get<int>("Trainer start_posx");
	m_posHero.y = reader.get<int>("Trainer start_posy");
}

std::string WorldState::getMapName() const {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr || !m_streamer->entered()) {
		return m_mapName;
	}
	const auto& position = const_cast<CustomEntityManager&>(m_entityManager).getComponent<ska::PositionComponent>(*trainer);
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	return m_streamer->mapAt({ static_cast<int>((static_cast<float>(position.x) + size / 2.F) / size), static_cast<int>((static_cast<float>(position.y) + size / 2.F) / size) });
}

bool WorldState::loadedOnce() const{
	return m_loadedOnce;
}

std::vector<ska::IniReader>& WorldState::mobSettings() {
	return m_world.getMobSettings();
}

void WorldState::onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) {
	m_debugDrawer.graphicUpdate(ellapsedTime);
	// The world is drawn with the zoom of the camera (ex : the battles), the interface (GUI) is not
	drawables.setWorldZoom(m_cameraSystem->getZoom(), WorldInterfacePriority);
	m_fade.setScreenSize(m_screenSize);
	drawables.add(m_fade);


	/* Hello, world */
	m_world.graphicUpdate(m_cameraSystem->getDisplay(), drawables);
	m_streamer->graphicUpdate(m_cameraSystem->getDisplay(), drawables);
	//TODO enlever la météo de world
	m_world.getWeather().graphicUpdate(m_cameraSystem->getDisplay(), drawables);
	m_world.getFog().graphicUpdate(m_cameraSystem->getDisplay(), drawables);
	/*
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	{
		if (trainer != nullptr) {
			m_posHero = m_entityManager.getComponent<ska::PositionComponent>(*trainer);
			//m_posHero = m_debugDrawer.getPosition();
			
			m_posHeroPolygon.setOffset(ska::Point<int> { static_cast<int>(m_posHero.x - m_cameraSystem->getDisplay().x), static_cast<int>(m_posHero.y - m_cameraSystem->getDisplay().y)});
			m_posHeroPolygon.setPriority(std::numeric_limits<int>::max());
			drawables.add(m_posHeroPolygon);
		}
	}*/
}

void WorldState::onEventUpdate(const unsigned int timeStep) {
	// The scripts the chunks start as they come, compiled as the game begins (the first chunk met walking compiled them in its frame :
	// 130 ms on a phone)
	if (!m_scriptsPrepared) {
		m_scriptsPrepared = true;
		for (const auto* file : { StartFile, LeavesFile, FossilFile, FactionFile, BrazierFile, ShrubFile, InkFile, CrackFile, PeopleFile }) {
			getScripts().prepare(file);
		}
	}
	if (!m_villageMargin) {
		m_villageMargin = std::max(0, m_battleRules->villageMargin());
		m_villageAreas.clear();
		// (And how the wild chromis walk to or from the trainer : react, also called by a script that creates one)
		for (const auto runs : { false, true }) {
			m_chargeStep[runs ? 1 : 0] = m_battleRules->reactStep("aggressive", runs);
			m_flightStep[runs ? 1 : 0] = m_battleRules->reactStep("fearful", runs);
		}
		m_flightSight = m_battleRules->flightSight();
	}
	if (!m_chunksToRestore.empty()) {
		if (m_streamer != nullptr) {
			m_chunkEntities->restoreFrom(m_chunksToRestore, m_streamer->loaded());
		}
		m_chunksToRestore.clear();
	}
	DevHooks::update(*this, m_entityManager, timeStep);
	m_walker->update(timeStep);
	m_peddlers->update(m_streamer->entered() ? m_streamer->plan() : nullptr, m_streamer->seed(), m_chunkEntities->time(), timeStep);
	m_storm->update(m_streamer->entered() ? m_chunkEntities->time() : -1, timeStep);
	m_roof->update(timeStep);
	m_charge->update();
	m_haunt->update(timeStep);
	m_angler->update(timeStep);
	// The wild chromis asked by the scripts, out of their run
	m_wildlife->update();
	// The chunks come : what their season hides there
	for (const auto& chunk : m_streamer->takeArrived()) {
		for (const auto* file : { StartFile, LeavesFile, FossilFile, FactionFile, BrazierFile, ShrubFile, InkFile, CrackFile, PeopleFile }) {
			auto context = ska::scripting::ScriptContext{};
			context.name = file;
			getScripts().start(file, { "arrive", chunk.name, std::to_string(chunk.blocks.x), std::to_string(chunk.blocks.y), std::to_string(static_cast<int>(chunk.season)),
				std::to_string(chunk.roll), std::to_string(chunk.door ? chunk.door->x : -1), std::to_string(chunk.door ? chunk.door->y : -1),
				std::to_string(chunk.atelier ? chunk.atelier->x : -1), std::to_string(chunk.atelier ? chunk.atelier->y : -1) }, context);
		}
	}
	// The rooms of the houses come : who lives there
	for (const auto& [room, kind] : m_streamer->takeRooms()) {
		auto context = ska::scripting::ScriptContext{};
		context.name = PeopleFile;
		getScripts().start(PeopleFile, { "room", room, kind }, context);
	}
	updatePainted(timeStep);
	updateEndurance(timeStep);
	keepStanding();
	refreshHeard(timeStep);
	m_streamer->updateAnimations();
	m_fade.update(timeStep);
	m_debugDrawer.eventUpdate(timeStep);
}

const ska::EntityLocator& WorldState::getEntityLocator() const {
	return m_entityLocator;
}

ska::TileWorld& WorldState::getWorld() {
	return m_world;
}

bool WorldState::onGameEvent(ska::GameEvent& ge) {
	if (ge.getEventType() == ska::GameEventType::GAME_WINDOW_READY ||
		ge.getEventType() == ska::GameEventType::GAME_WINDOW_RESIZED) {

		m_screenSize = { static_cast<int>(ge.windowWidth), static_cast<int>(ge.windowHeight) };
		m_debugDrawer.setupUI();
	}

	return true;
}

void WorldState::beforeLoad(ska::State* lastState) {
	m_firstState = lastState == nullptr;

	auto cameraSystem = std::make_unique<ska::CameraSystem>(m_entityManager, m_eventDispatcher, std::make_unique<ExploreCameraStrategy>(m_entityManager, *this), m_screenSize.x, m_screenSize.y);
	m_cameraSystem = cameraSystem.get();
	addLogic(std::move(cameraSystem));

	auto graphicSystem = std::make_unique<ska::GraphicSystem>(m_entityManager, m_eventDispatcher, *m_cameraSystem);
	m_graphicSystem = graphicSystem.get();
	m_debugDrawer.setGraphicSystem(m_graphicSystem);
	// The characters in the air are drawn over the tree tops, the hops stay on the ground (Utils/IDs.h)
	graphicSystem->setAirLayer(AirHeight, AirPriority);
	graphicSystem->setSilhouettePriority(SilhouettePriority);
	addGraphic(std::move(graphicSystem));

	auto shadowSystem = std::make_unique<ska::ShadowSystem>(m_entityManager, *m_cameraSystem);
	m_shadowSystem = shadowSystem.get();
	addGraphic(std::move(shadowSystem));
	
	auto spaceSystem = std::make_unique<ska::cp::SpaceSystem>(m_entityManager);
	m_spaceSystem = spaceSystem.get();
	addLogic(std::move(spaceSystem));
	addLogic(DevHooks::lose(*this, m_entityManager));

	addLogic(std::make_unique<ska::cp::MovementSystem>(m_entityManager, m_spaceSystem->getSpace()));
	addLogic(std::make_unique<ska::InputSystem>(m_entityManager, m_eventDispatcher));
	addLogic(std::make_unique<ska::DeleterSystem>(m_entityManager));
	addLogic(std::make_unique<ska::ZGravityForceSystem>(m_entityManager, 0.90F));
	auto animSystemPtr = std::make_unique<CreatureAnimationSystem>(m_entityManager);
	auto& animSystem = *animSystemPtr.get();
	addLogic(std::move(animSystemPtr));

	m_walkASM = &animSystem.setup(true, std::make_unique<ska::WalkAnimationStateMachine>(m_entityManager));

	animSystem.setup<ska::JumpAnimationStateMachine>(false, std::make_unique<ska::JumpAnimationStateMachine>(m_entityManager));
	animSystem.setup<ska::RunAnimationStateMachine>(false, std::make_unique<ska::RunAnimationStateMachine>(m_entityManager, Charset::RunColumn));
	animSystem.setup<ska::PoseAnimationStateMachine>(false, std::make_unique<ska::PoseAnimationStateMachine>(m_entityManager));

	// In the air : the jump ; on the ground, the player walking freely (GridMovementComponent::gait, a sheet with the run :
	// Charset) runs, and shows a pose between its gaits (setting off, pushing off, braking) ; the others walk
	const auto inAir = [this](const ska::EntityId& e) {
		return m_entityManager.getComponent<ska::PositionComponent>(e).z > 1;
	};
	const auto gaits = [this, inAir](const ska::EntityId& e) -> const GridMovementComponent* {
		if (inAir(e) || !m_entityManager.hasComponent<GridMovementComponent>(e)) {
			return nullptr;
		}
		const auto& grid = m_entityManager.getComponent<GridMovementComponent>(e);
		const auto& animation = m_entityManager.getComponent<ska::AnimationComponent>(e);
		const auto& graphic = m_entityManager.getComponent<ska::GraphicComponent>(e);
		// Moved by its keys right now (not a script, not a battle)
		const auto driven = animation.drivenUntil > ska::TimeUtils::getTicks();
		return grid.mode == GridMovementComponent::Mode::Keys && driven && !graphic.animatedSprites.empty() && Charset::hasGaits(graphic.animatedSprites[0]) ? &grid : nullptr;
	};
	// (And the trainer fishing : the pose of its line, World/Angler)
	const auto posing = [this, gaits](const ska::EntityId& e) {
		if (m_angler != nullptr && m_angler->posing(e)) {
			return true;
		}
		const auto* grid = gaits(e);
		return grid != nullptr && grid->poseUntil > ska::TimeUtils::getTicks();
	};
	const auto running = [gaits, posing](const ska::EntityId& e) {
		const auto* grid = gaits(e);
		return grid != nullptr && grid->gait == 2 && !posing(e);
	};
	const auto walking = [inAir, posing, running](const ska::EntityId& e) {
		return !inAir(e) && !posing(e) && !running(e);
	};

	animSystem.link<ska::WalkAnimationStateMachine, ska::JumpAnimationStateMachine>(inAir);
	animSystem.link<ska::WalkAnimationStateMachine, ska::RunAnimationStateMachine>(running);
	animSystem.link<ska::WalkAnimationStateMachine, ska::PoseAnimationStateMachine>(posing);
	animSystem.link<ska::RunAnimationStateMachine, ska::WalkAnimationStateMachine>(walking);
	animSystem.link<ska::RunAnimationStateMachine, ska::JumpAnimationStateMachine>(inAir);
	animSystem.link<ska::RunAnimationStateMachine, ska::PoseAnimationStateMachine>(posing);
	animSystem.link<ska::PoseAnimationStateMachine, ska::WalkAnimationStateMachine>(walking);
	animSystem.link<ska::PoseAnimationStateMachine, ska::RunAnimationStateMachine>(running);
	animSystem.link<ska::PoseAnimationStateMachine, ska::JumpAnimationStateMachine>(inAir);
	animSystem.link<ska::JumpAnimationStateMachine, ska::WalkAnimationStateMachine>([inAir](const ska::EntityId& e) {
		return !inAir(e);
	});

	SettingsChangeEvent sce(SettingsChangeEventType::ALL, m_settings);
	m_eventDispatcher.ska::Observable<SettingsChangeEvent>::notifyObservers(sce);

	m_collisionEventSender = std::make_unique<ska::cp::SpaceCollisionEventSender>(m_entityManager, m_spaceSystem->getSpace(), m_eventDispatcher, WorldStreamer::BlockSize);
}

void WorldState::afterLoad(ska::State* lastState) {
	m_saveManager.loadGame(DefaultSaveName());
	m_bag.load(m_saveManager.getPathName());
	m_carnet.load(m_saveManager.getPathName());
}

void WorldState::give(const std::string& thing) {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr) {
		return;
	}
	if (thing == "brush" && !m_entityManager.hasComponent<BrushComponent>(*trainer)) {
		m_entityManager.addComponent<BrushComponent>(*trainer, BrushComponent{});
	} else if (thing == "carnet" && !m_entityManager.hasComponent<CarnetComponent>(*trainer)) {
		m_entityManager.addComponent<CarnetComponent>(*trainer, CarnetComponent{});
		carnetSyncTeam(true);
	} else if (thing == "run" && !m_entityManager.hasComponent<RunnerComponent>(*trainer)) {
		m_entityManager.addComponent<RunnerComponent>(*trainer, RunnerComponent{});
	}
}

void WorldState::placeRack() {
	// A healing centre (a room with the counter of the nurse : Levels/nurse.miniska) : the rack of the canvases where the chromis that
	// do not travel wait, beside the counter (Levels/rack.miniska). Its blocks : the counter's, the first ones
	if (outdoors()) {
		return;
	}
	auto events = ska::Assets::stream(MapDirectory(getMapName()) + "/" + getMapName() + "E.txt");
	auto counter = std::optional<std::array<int, 4>>{};
	for (auto line = std::string{}; std::getline(events, line);) {
		if (line.find("Levels/nurse.miniska") == std::string::npos) {
			continue;
		}
		auto in = std::istringstream{ line };
		auto x = 0, y = 0;
		if (in >> x >> y) {
			counter = counter ? std::array<int, 4>{ std::min((*counter)[0], x), std::min((*counter)[1], y), std::max((*counter)[2], x), std::max((*counter)[3], y) } : std::array<int, 4>{ x, y, x, y };
		}
	}
	if (!counter) {
		return;
	}
	auto context = ska::scripting::ScriptContext{};
	context.name = RackFile;
	getScripts().start(RackFile, { "place", std::to_string((*counter)[0]), std::to_string((*counter)[1]), std::to_string((*counter)[2]), std::to_string((*counter)[3]) }, context);
}

bool WorldState::starting() {
	// (A new game, its start not over : Levels/start.miniska ; the saves from before it have a team)
	return !m_carnet.claimed("depart_fini") && (m_carnet.claimed("depart_ouvert") || Team{ m_saveManager.getPathName() }.size() == 0);
}

int WorldState::villagePainted(const int x, const int y) {
	if (!inVillage(x, y) || painted() == nullptr) {
		return -1;
	}
	// (The box of the village of that block : inVillage, cached)
	for (const auto& [cell, area] : m_villageAreas) {
		if (!area || x < (*area)[0] || y < (*area)[1] || x > (*area)[2] || y > (*area)[3]) {
			continue;
		}
		auto all = 0, done = 0;
		for (auto by = (*area)[1]; by <= (*area)[3]; by++) {
			for (auto bx = (*area)[0]; bx <= (*area)[2]; bx++) {
				all++;
				done += m_painted.painted(bx, by) ? 1 : 0;
			}
		}
		return all > 0 ? done * 100 / all : -1;
	}
	return -1;
}

bool WorldState::holds(const std::string& thing) {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr) {
		return false;
	}
	return thing == "brush" ? m_entityManager.hasComponent<BrushComponent>(*trainer) : thing == "carnet" && m_entityManager.hasComponent<CarnetComponent>(*trainer);
}

void WorldState::paintAt(const int x, const int y, const float radius) {
	if (painted() == nullptr) {
		return;
	}
	m_painted.paint(x, y, std::min(radius, 160.F));
	m_paintedChanged = true;
	savePainted();
}

void WorldState::equipTrainer() {
	// (The first map is entered before the save is read whole : what was claimed first)
	if (m_carnet.saveName() != m_saveManager.getPathName()) {
		m_carnet.load(m_saveManager.getPathName());
	}
	if (!starting() || m_carnet.claimed("depart_pinceau")) {
		give("brush");
	}
	// (The run : earned ; the saves from before the start had it)
	if (m_carnet.claimed("course") || (!m_carnet.claimed("depart_ouvert") && Team{ m_saveManager.getPathName() }.size() > 0)) {
		give("run");
	}
	if (!starting()) {
		give("carnet");
		// (The chromis of the team at the start are in the Carnet without a notice)
		m_carnetNews.clear();
	}
}

std::vector<std::pair<std::string, ska::Point<float>>> WorldState::charactersNamed(const std::string& prefix) {
	auto result = std::vector<std::pair<std::string, ska::Point<float>>>{};
	for (const auto entity : m_entityManager.entities()) {
		if (m_entityManager.hasComponent<ChunkOwnedComponent>(entity) && m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			const auto& name = m_entityManager.getComponent<ChunkOwnedComponent>(entity).name;
			if (name.compare(0, prefix.size(), prefix) == 0) {
				const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);
				result.emplace_back(name, ska::Point<float>{ static_cast<float>(position.x), static_cast<float>(position.y) });
			}
		}
	}
	return result;
}

bool WorldState::inVillage(const int x, const int y) {
	auto* infinite = plan();
	if (infinite == nullptr || !outdoors()) {
		return false;
	}
	// (Asked in the step of the game, not in a script that asks for a block : onEventUpdate)
	const auto margin = m_villageMargin.value_or(BattleRules::VillageMargin);
	// (A village can reach over the edge of its cell : the cells around too)
	const auto ci = worldgen::FloorDiv(x, worldgen::VillageCell), cj = worldgen::FloorDiv(y, worldgen::VillageCell);
	for (auto j = cj - 1; j <= cj + 1; j++) {
		for (auto i = ci - 1; i <= ci + 1; i++) {
			auto found = m_villageAreas.find({ i, j });
			if (found == m_villageAreas.end()) {
				auto area = std::optional<std::array<int, 4>>{};
				if (const auto* village = infinite->village(i, j); village != nullptr) {
					auto box = std::array<int, 4>{ village->v.center.first, village->v.center.second, village->v.center.first, village->v.center.second };
					for (const auto* blocks : { &village->v.footprint, &village->v.yard, &village->v.cells, &village->v.road, &village->v.pondRing }) {
						for (const auto& [bx, by] : *blocks) {
							box = { std::min(box[0], bx), std::min(box[1], by), std::max(box[2], bx), std::max(box[3], by) };
						}
					}
					area = std::array<int, 4>{ box[0] - margin, box[1] - margin, box[2] + margin, box[3] + margin };
				}
				found = m_villageAreas.emplace(std::make_pair(i, j), area).first;
			}
			if (const auto& a = found->second; a && x >= (*a)[0] && y >= (*a)[1] && x <= (*a)[2] && y <= (*a)[3]) {
				return true;
			}
		}
	}
	return false;
}

int WorldState::biome(const int x, const int y) {
	return outdoors() ? m_streamer->biomeAt({ x, y }) : -1;
}

bool WorldState::afloat() {
	return m_saveManager.getGameVariable("surfing") != 0;
}

bool WorldState::boating() {
	// (The rank of a land whose base faction gives the boat : Data/World/factions boat)
	if (!afloat()) {
		return false;
	}
	for (auto land = 0; land < borders::LandCount(); land++) {
		const auto* kind = borders::FactionKindOf(borders::Like(land));
		if (kind != nullptr && kind->boat > 0 && m_carnet.claimed("rang_" + borders::KeyOf(land) + "_" + std::to_string(kind->boat))) {
			return true;
		}
	}
	return false;
}

namespace {
	bool OfType(const int species, const std::string& type) {
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(species) + ".ini" };
		for (const auto* key : { "Description type1", "Description type2" }) {
			if (data.exists(key) && data.get<std::string>(key) == type) {
				return true;
			}
		}
		return false;
	}
}

bool WorldState::swims(const int species) { return OfType(species, "water"); }

bool WorldState::flies(const int species) { return OfType(species, "flying"); }

long long WorldState::played() const {
	return m_chunkEntities->time();
}

const borders::Borders* WorldState::bordersOf() const {
	return m_streamer != nullptr ? m_streamer->borders() : nullptr;
}

bool WorldState::waterOnly(const int species) {
	const auto file = "./Data/Monsters/" + std::to_string(species) + ".ini";
	if (!ska::Assets::exists(file)) {
		return false;
	}
	const auto data = ska::IniReader{ file };
	const auto text = [&data](const std::string& key) { return data.exists(key) ? data.get<std::string>(key) : std::string{}; };
	return text("Description type1") == "water" && text("Description lives") != "both";
}

std::optional<int> WorldState::fighterIndex() {
	const auto team = Team{ m_saveManager.getPathName() };
	if (!afloat() || boating()) {
		return team.firstAble();
	}
	for (auto index = 0; index < team.size(); index++) {
		const auto creature = team.member(index);
		if (creature && creature->hp > 0 && (swims(creature->id) || flies(creature->id))) {
			return index;
		}
	}
	return std::nullopt;
}

bool WorldState::holdsCarnet() {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	return trainer != nullptr && m_entityManager.hasComponent<CarnetComponent>(*trainer);
}

WorldState::Place WorldState::placeAt(const int x, const int y) {
	const auto* edges = m_streamer != nullptr && outdoors() ? m_streamer->borders() : nullptr;
	if (edges == nullptr) {
		return Place::Land;
	}
	if (edges->blankAt(x, y)) {
		return Place::Blank;
	}
	// (A blank hole not cleared : World/Dungeon/Places hole)
	if (m_streamer->holeAt(x, y)) {
		return Place::Hole;
	}
	const auto land = edges->landAt(x, y);
	// (The place of its land : Data/World/lands.miniska PLACE)
	const auto place = borders::PlaceOf(land);
	return place == "valley" ? Place::Valley : place == "beyond" ? Place::Beyond : Place::Land;
}

bool WorldState::inHole() {
	const auto player = playerPosition();
	if (!player || !outdoors()) {
		return false;
	}
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	return placeAt(static_cast<int>((player->x + size / 2.F) / size), static_cast<int>((player->y + size * 0.75F) / size)) == Place::Hole;
}

bool WorldState::trainerRuns() {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr || !m_entityManager.hasComponent<RunnerComponent>(*trainer)) {
		return false;
	}
	// (Always, once earned : running is loud instead, heardFar)
	return true;
}

bool WorldState::holdsBrush() {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	return trainer != nullptr && m_entityManager.hasComponent<BrushComponent>(*trainer);
}

void WorldState::carnetChanged(const int species, const Carnet::Stage stage) {
	m_carnetNews.emplace_back(species, stage);
	auto context = ska::scripting::ScriptContext{};
	context.name = CarnetFile;
	getScripts().start(CarnetFile, { "stage", std::to_string(species), stage == Carnet::Stage::Seen ? "seen" : stage == Carnet::Stage::Fought ? "fought" : "caught" }, context);
}

void WorldState::carnetSee(const int species, const int level) {
	if (holdsCarnet() && m_carnet.mark(species, Carnet::Stage::Seen, zoneLevel(), level)) {
		carnetChanged(species, Carnet::Stage::Seen);
	}
}

void WorldState::carnetFight(const int species, const int level) {
	if (!holdsCarnet()) {
		return;
	}
	m_carnet.fought(species, level);
	if (m_carnet.mark(species, Carnet::Stage::Fought, zoneLevel(), level)) {
		carnetChanged(species, Carnet::Stage::Fought);
	}
}

void WorldState::carnetSyncTeam(const bool given) {
	// (Just given : its component is there from the next update)
	if (!given && !holdsCarnet()) {
		return;
	}
	const auto sync = [this](const std::optional<TeamMember>& member) {
		if (member.has_value() && m_carnet.stage(member->id) != Carnet::Stage::Caught) {
			m_carnet.caught(member->id);
			if (m_carnet.mark(member->id, Carnet::Stage::Caught)) {
				carnetChanged(member->id, Carnet::Stage::Caught);
			}
		}
	};
	const auto team = Team{ m_saveManager.getPathName() };
	for (auto index = 0; index < team.size(); index++) {
		sync(team.member(index));
	}
	// (The last one sent to the PC)
	const auto box = Team::Box(m_saveManager.getPathName());
	if (const auto count = box.size(); count > 0) {
		sync(box.member(count - 1));
	}
}

std::vector<std::pair<int, Carnet::Stage>> WorldState::takeCarnetNews() {
	auto news = std::move(m_carnetNews);
	m_carnetNews.clear();
	return news;
}

void WorldState::updateStreaming(const unsigned int ellapsedTime) {
	// The bodies released two steps ago : no system has their entities any more
	for (const auto body : m_releasing) {
		getSpace().removeBody(body);
	}
	m_releasing = std::move(m_released);
	m_released.clear();
	m_chunkEntities->tick(ellapsedTime);
	const auto position = playerPosition();
	if (!position.has_value() || !m_streamer->entered()) {
		return;
	}
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	m_streamer->update({ static_cast<int>((position->x + size / 2.F) / size), static_cast<int>((position->y + size / 2.F) / size) });
}

void WorldState::saveGame() {
	const auto position = playerPosition();
	if (!position.has_value()) {
		return;
	}
	const auto size = static_cast<int>(WorldStreamer::BlockSize);
	const auto block = ska::Point<int>{ (static_cast<int>(position->x) + size / 2) / size, (static_cast<int>(position->y) + size / 2) / size };
	const auto map = getMapName();
	const auto origin = originOf(map);
	m_saveManager.saveGame(map, block.x - origin.x, block.y - origin.y);
	m_chunkEntities->save(SaveDirectory() + m_saveManager.getPathName(), m_streamer->loaded(), m_streamer->unmade());
	savePainted();
	SLOG(ska::LogLevel::Info) << "Game saved (" << map << ", " << block.x - origin.x << ", " << block.y - origin.y << ")";
}

namespace {
	// The files of a save but its world and its snapshots, copied from a folder to another (what is in "to" and not in "from" removed)
	bool CopySave(const std::filesystem::path& from, const std::filesystem::path& to) {
		namespace fs = std::filesystem;
		auto error = std::error_code{};
		if (!fs::is_directory(from, error)) {
			return false;
		}
		fs::create_directories(to, error);
		const auto kept = [](const fs::path& p) { return p.filename() == "World" || p.extension() == ".snapshots"; };
		for (const auto& entry : fs::directory_iterator{ to, error }) {
			if (!kept(entry.path())) {
				fs::remove_all(entry.path(), error);
			}
		}
		for (const auto& entry : fs::directory_iterator{ from, error }) {
			if (!kept(entry.path())) {
				fs::copy(entry.path(), to / entry.path().filename(), fs::copy_options::recursive | fs::copy_options::overwrite_existing, error);
			}
		}
		return !error;
	}
}

int WorldState::footing(const int x, const int y) {
	if (m_streamer != nullptr && outdoors()) {
		return m_streamer->footingAt(x, y);
	}
	// (An ice cave of a massif, w_glace_ : the ice of the frozen lake's chipset on its ground, dungeon::Tile::LakeIce)
	if (m_mapName.rfind("w_glace_", 0) == 0 && x >= 0 && y >= 0 && static_cast<std::size_t>(x) < m_world.getBlocksX() && static_cast<std::size_t>(y) < m_world.getBlocksY()) {
		const auto* block = m_world.getCollisionProfile().getBlock(0, x, y);
		constexpr auto Ice = static_cast<int>(dungeon::Tile::LakeIce);
		if (block != nullptr && block->id.x == dungeon::FirstColumn + Ice % dungeon::ChipsetTiles && block->id.y == Ice / dungeon::ChipsetTiles) {
			return WorldStreamer::Ice;
		}
	}
	return WorldStreamer::Ground;
}

bool WorldState::snapshot(const std::string& name) {
	saveGame();
	const auto save = std::filesystem::path{ SaveDirectory() + m_saveManager.getPathName() };
	const auto ok = CopySave(save, save.string() + ".snapshots/" + name);
	SLOG(ska::LogLevel::Info) << "Snapshot : " << name << (ok ? "" : " failed");
	return ok;
}

bool WorldState::restore(const std::string& name) {
	const auto save = std::filesystem::path{ SaveDirectory() + m_saveManager.getPathName() };
	if (!CopySave(save.string() + ".snapshots/" + name, save)) {
		SLOG(ska::LogLevel::Warn) << "Snapshot : no " << name;
		return false;
	}
	// (Read again in place : what afterLoad and the first map read)
	m_saveManager.loadGame(m_saveManager.getPathName());
	m_bag.load(m_saveManager.getPathName());
	m_carnet.load(m_saveManager.getPathName());
	{
		auto file = ska::Assets::stream(save.string() + "/painted.txt");
		m_painted.load(file);
	}
	m_storm->load();
	m_endurance.fill();
	// (The characters and the wild chromis kept with the chunks : as recorded then ; at the next step, between the scripts : their arrival
	// asks the rules of the battles, scripts)
	m_chunksToRestore = save.string();
	SLOG(ska::LogLevel::Info) << "Snapshot : " << name << " restored";
	return true;
}

namespace {
	// What closes a way, by its drawing (Levels/dungeon.miniska, puzzle.miniska, room.miniska) : known again when a map comes back
	bool Closes(const int sprite) {
		static const auto closing = std::set<int>{
			// The doors, the obstacles of the types, the gates and the bars, a shortcut's
			910, 911, 912, 913, 914, 915, 917, 934, 935, 936, 937, 961,
			// The hedges, the brambles, the curtains of lianas, the water of a basin, a log, a rock, the slag
			962, 963, 965, 967, 968, 969, 973,
			// A bush of a thicket (Levels/bramble.miniska) : with its own body, the player slipped between two of them, one above the
			// other (23 pixels, its feet 22)
			1062,
			// Nothing drawn, it blocks : the tent of an outpost, the structures (their picture is a landmark), the trunk of the tree of the
			// first dungeon : the same gap
			921,
			// The pillars of the tower (its puzzles : what is drawn of them is walked around by the block)
			1043, 1049, 1050, 1051, 1052 };
		return closing.count(-sprite) != 0;
	}
	// The abilities (Levels/abilities.miniska) as the obstacles on the way of a masterpiece : the brambles, the boulder, the fossil, the updraft,
	// the burrow, the stone, the ice wall, the basin, placed by Levels/dungeon.miniska (outdoors, those that stand alone keep their own body)
	bool ClosesInDungeon(const int sprite, const std::string& script) {
		return script == "Levels/dungeon.miniska" && -sprite >= 1062 && -sprite <= 1071;
	}
}

ska::EntityId WorldState::addCharacter(const int sprite, const ska::Point<int> block, const std::string& name, const std::string& script, std::vector<std::string> arguments) {
	const auto character = CustomEntityManager::createMovingCharacterNG(m_entityManager, getSpace(), block, sprite, WorldStreamer::BlockSize, name, Closes(sprite) || ClosesInDungeon(sprite, script));
	if (!script.empty()) {
		auto sleeping = ska::ScriptSleepComponent{};
		sleeping.name = script;
		sleeping.triggeringType = ska::ScriptTriggerType::ACTION;
		sleeping.period = 1000;
		sleeping.args = arguments;
		m_entityManager.addComponent<ska::ScriptSleepComponent>(character, std::move(sleeping));
	}
	auto owned = ChunkOwnedComponent{};
	owned.sprite = sprite;
	owned.name = name;
	owned.script = script;
	owned.arguments = std::move(arguments);
	m_entityManager.addComponent<ChunkOwnedComponent>(character, std::move(owned));
	return character;
}

void WorldState::anchor(const ska::EntityId entity) {
	// Its physics body is too heavy to be pushed (a fighter in a battle, a wild chromis charging) : it stays on its
	// block (the action key finds it in front of the player). Not kinematic : the constraint that ties it to its
	// control body would join two bodies of infinite mass (the solver divides by zero : its position is lost)
	constexpr auto AnchoredMass = 1e9;
	if (m_entityManager.hasComponent<ska::cp::HitboxComponent>(entity)) {
		const auto& hitbox = m_entityManager.getComponent<ska::cp::HitboxComponent>(entity);
		auto& body = getSpace().getBody(hitbox.bodyIndex);
		cpBodySetMass(&body.body(), AnchoredMass);
		cpBodySetMoment(&body.body(), INFINITY);
		body.setVelocity(ska::cp::Vect{ 0.F, 0.F });
	}
	if (m_entityManager.hasComponent<ChunkOwnedComponent>(entity)) {
		m_entityManager.getComponent<ChunkOwnedComponent>(entity).anchored = true;
	}
}

void WorldState::releaseBodies(const ska::EntityId entity) {
	if (!m_entityManager.hasComponent<ska::cp::HitboxComponent>(entity)) {
		return;
	}
	// Away from the map until then
	CustomEntityManager::place(m_entityManager, getSpace(), entity, ska::Point<float>{ -100000.F, -100000.F });
	const auto& hitbox = m_entityManager.getComponent<ska::cp::HitboxComponent>(entity);
	m_released.push_back(hitbox.bodyIndex);
	if (hitbox.controlBodyIndex != hitbox.bodyIndex) {
		m_released.push_back(hitbox.controlBodyIndex);
	}
}

void WorldState::removeCharacter(const ska::EntityId entity) {
	// (Touched, the fight not there yet)
	if (m_challenged == std::optional<ska::EntityId>{ entity } && m_battleStage == nullptr) {
		SLOG(ska::LogLevel::Warn) << "The wild chromis " << entity << " is about to be fought : it stays";
		return;
	}
	releaseBodies(entity);
	m_entityManager.removeEntity(entity);
}

void WorldState::beforeUnload() {
}

int WorldState::teamLevel() {
	const auto team = Team{ m_saveManager.getPathName() };
	const auto index = team.firstAble();
	if (!index.has_value()) {
		return 1;
	}
	const auto creature = team.member(*index);
	if (!creature.has_value()) {
		return 1;
	}
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" };
	const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
	return m_battleRules->level(creature->experience, needed);
}

ska::Point<int> WorldState::townBlock() {
	const auto reader = ska::IniReader{ SaveDirectory() + m_saveManager.getPathName() + "/trainer.ini" };
	if (reader.exists("World town_x") && reader.exists("World town_y")) {
		return { reader.get<int>("World town_x"), reader.get<int>("World town_y") };
	}
	// The worlds are 8 x 8 chunks of 40 blocks
	return { 160, 160 };
}

int WorldState::zoneLevel() {
	const auto player = playerPosition();
	if (!player || m_streamer == nullptr) {
		return 0;
	}
	const auto blockSize = static_cast<float>(m_world.getBlockSize());
	const auto x = static_cast<int>(player->x / blockSize);
	const auto y = static_cast<int>(player->y / blockSize);
	const auto zone = m_streamer->zoneAt({ x, y });
	// (The lands harder as the masterpieces are done : the zone too, its banner, its storms, what is cast in it)
	return zone > 0 ? std::min(100, zone + harderAt(x, y)) : zone;
}

int WorldState::harderIn(const int land) {
	if (land < 0 || land >= borders::LandCount() || m_carnet.claimed("chef_" + borders::KeyOf(land))) {
		return 0;
	}
	auto done = 0;
	for (auto other = 0; other < borders::LandCount(); other++) {
		done += m_carnet.claimed("chef_" + borders::KeyOf(other)) ? 1 : 0;
	}
	if (done == 0) {
		return 0;
	}
	if (m_harderLevels[done] < 0) {
		m_harderLevels[done] = m_battleRules->harder(done);
	}
	return m_harderLevels[done];
}

int WorldState::harderAt(const int x, const int y) {
	const auto* edges = m_streamer != nullptr ? m_streamer->borders() : nullptr;
	return edges == nullptr ? 0 : harderIn(static_cast<int>(edges->landAt(x, y)));
}

int WorldState::harder() {
	if (outdoors()) {
		const auto player = playerPosition();
		if (!player) {
			return 0;
		}
		const auto blockSize = static_cast<float>(m_world.getBlockSize());
		return harderAt(static_cast<int>(player->x / blockSize), static_cast<int>(player->y / blockSize));
	}
	// A dungeon : a small one of a land is w_<kind>_petit_<land><which> (DungeonFiles), the others w_<kind>_<rx>_<ry>[_<floor>], in
	// their region (the masterpiece of the home land in the valley, the towers in the Beyond : none) ; a room w_room_<x>_<y> at its door. The frozen lake and the
	// haunted cave (w_lac_, w_hantee_ : between the lands) : none
	const auto name = getMapName();
	if (name.rfind("w_lac_", 0) == 0 || name.rfind("w_hantee_", 0) == 0) {
		return 0;
	}
	const auto small = name.find("_petit_");
	if (small != std::string::npos) {
		const auto at = small + 7;
		return at < name.size() && name[at] >= '0' && name[at] <= '9' ? harderIn(name[at] - '0') : 0;
	}
	std::vector<int> numbers;
	std::size_t at = 0;
	while ((at = name.find('_', at)) != std::string::npos && numbers.size() < 3) {
		at++;
		std::size_t end = at;
		while (end < name.size() && (std::isdigit(static_cast<unsigned char>(name[end])) || (end == at && name[end] == '-'))) {
			end++;
		}
		if (end > at && (end == name.size() || name[end] == '_')) {
			numbers.push_back(std::stoi(name.substr(at, end - at)));
		} else if (!numbers.empty()) {
			break;
		}
	}
	if (numbers.size() < 2) {
		return 0;
	}
	if (name.rfind("w_room_", 0) == 0) {
		return harderAt(numbers[0], numbers[1]);
	}
	return harderAt(numbers[0] * worldgen::Region + worldgen::Region / 2, numbers[1] * worldgen::Region + worldgen::Region / 2);
}

std::optional<ska::Point<int>> WorldState::nearestBoss() {
	const auto player = playerPosition();
	if (!player || m_streamer == nullptr) {
		return std::nullopt;
	}
	const auto blockSize = static_cast<float>(m_world.getBlockSize());
	return m_streamer->nearestBoss({ static_cast<int>(player->x / blockSize), static_cast<int>(player->y / blockSize) });
}

int WorldState::biome() {
	const auto player = playerPosition();
	if (!player || !outdoors()) {
		return -1;
	}
	const auto blockSize = static_cast<float>(m_world.getBlockSize());
	return m_streamer->biomeAt({ static_cast<int>(player->x / blockSize), static_cast<int>(player->y / blockSize) });
}

int WorldState::season() {
	const auto player = playerPosition();
	if (!player || !outdoors()) {
		return -1;
	}
	const auto blockSize = static_cast<float>(m_world.getBlockSize());
	const auto season = m_streamer->seasonAt({ static_cast<int>(player->x / blockSize), static_cast<int>(player->y / blockSize) });
	return season ? static_cast<int>(*season) : -1;
}

int WorldState::paperKind(const int x, const int y) const {
	return m_streamer != nullptr ? m_streamer->paperKind(x, y) : 0;
}

int WorldState::paperAlpha(const int x, const int y, const int i, const int j) const {
	return m_streamer != nullptr ? m_streamer->paperAlpha(x, y, i, j) : 255;
}

std::string WorldState::homeMap() const {
	const auto home = m_streamer != nullptr ? m_streamer->home() : std::nullopt;
	return home ? mapnames::Chunk(worldgen::FloorDiv(home->x, worldgen::Chunk), worldgen::FloorDiv(home->y, worldgen::Chunk)) : std::string{};
}

ska::Point<int> WorldState::homeBlock() const {
	const auto home = m_streamer != nullptr ? m_streamer->home() : std::nullopt;
	return home ? ska::Point<int>{ worldgen::FloorMod(home->x, worldgen::Chunk), worldgen::FloorMod(home->y, worldgen::Chunk) } : ska::Point<int>{};
}

void WorldState::setPaperBlock(const int x, const int y, const int state) {
	auto& blocks = m_paperBlocks[getMapName()];
	if (state <= 0) {
		blocks.erase({ x, y });
	} else {
		blocks[{ x, y }] = state;
	}
}

const std::map<std::pair<int, int>, int>& WorldState::paperBlocks() const {
	static const auto none = std::map<std::pair<int, int>, int>{};
	const auto found = m_paperBlocks.find(getMapName());
	return found == m_paperBlocks.end() ? none : found->second;
}

void WorldState::updateEndurance(const unsigned int ellapsedTime) {
	// (A dab more for each season tint known)
	auto tints = 0;
	for (auto season = 0; season < 4; season++) {
		tints += m_carnet.claimed("teinte_" + std::to_string(season)) ? 1 : 0;
	}
	// (And one for each canvas of a painter's camp finished : Levels/camp.miniska, palette_<key of the land> ; the valley's too)
	for (const auto land : borders::LandsAndValley()) {
		tints += m_carnet.claimed("palette_" + borders::KeyOf(land)) ? 1 : 0;
		// (And one for each castle's guardian beaten : Levels/structure.miniska)
		tints += m_carnet.claimed("palette_chateau_" + borders::KeyOf(land)) ? 1 : 0;
	}
	m_endurance.setDabs(Endurance::FirstDabs + tints);
	const auto gait = m_trainerGait;
	m_trainerGait = 0;
	// The safe places : full (indoors, a village)
	const auto player = playerPosition();
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	m_enduranceSafe = !outdoors() || !player || inVillage(static_cast<int>((player->x + size / 2.F) / size), static_cast<int>((player->y + size * 0.75F) / size));
	m_clock += ellapsedTime;
	if (m_enduranceSafe) {
		m_endurance.fill();
		m_endurance.update(ellapsedTime, false, false);
		return;
	}
	// (On a peak the cold keeps the paint from coming back : the climb is a budget of dabs ; on one of the Beyond the blizzard takes it, told
	// as the trainer steps onto it : Levels/peak.miniska)
	const auto peak = onPeak();
	const auto blizzard = peak == static_cast<int>(borders::Beyond());
	const auto told = m_blizzardTold;
	m_blizzardTold = blizzard;
	if (blizzard && !told) {
		auto context = ska::scripting::ScriptContext{};
		context.name = PeakFile;
		getScripts().start(PeakFile, { "blizzard" }, context);
	}
	// A crevasse of the massif under its feet : the snow gives way, it falls into the ice cave (Levels/crevasse.miniska : its first floor,
	// <cave>.entry), once as it steps on it
	{
		const auto bx = static_cast<int>((player->x + size / 2.F) / size), by = static_cast<int>((player->y + size * 0.75F) / size);
		const auto onCrevasse = peak >= 0 && m_streamer->footingAt(bx, by) == WorldStreamer::Crevasse;
		if (onCrevasse && !m_onCrevasse) {
			auto in = ska::Assets::stream(WorldDirectory() + m_streamer->caveOf(bx, by) + ".entry");
			auto map = std::string{};
			auto x = 0, y = 0;
			if (in >> map >> x >> y) {
				SLOG(ska::LogLevel::Info) << "Crevasse : at block (" << bx << ", " << by << "), the trainer falls into " << map;
				auto context = ska::scripting::ScriptContext{};
				context.name = CrevasseFile;
				getScripts().start(CrevasseFile, { "fall", map, std::to_string(x), std::to_string(y) }, context);
			}
		}
		m_onCrevasse = onCrevasse;
	}
	m_endurance.update(ellapsedTime, gait == 2, gait == 1, peak >= 0, blizzard);
}

int WorldState::onPeak() {
	const auto player = playerPosition();
	if (m_streamer == nullptr || !outdoors() || !player) {
		return -1;
	}
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	return m_streamer->peakAt(static_cast<int>((player->x + size / 2.F) / size), static_cast<int>((player->y + size * 0.75F) / size));
}

bool WorldState::mayClimb() {
	// (The crampons in the bag : the tool of the ability climb, Data/World/factions tools=, Levels/abilities.miniska)
	constexpr auto Crampons = 51;
	if (onPeak() < 0 || m_bag.count(Crampons) > 0) {
		return true;
	}
	if (m_iceTold == 0 || m_clock - m_iceTold > 8000) {
		m_iceTold = m_clock == 0 ? 1 : m_clock;
		auto context = ska::scripting::ScriptContext{};
		context.name = PeakFile;
		getScripts().start(PeakFile, { "ice" }, context);
	}
	return false;
}

bool WorldState::enduranceShown() {
	return !m_enduranceSafe && (!m_endurance.full() || m_endurance.refused() > 0);
}

std::string WorldState::journey(const int width, const int height, const int scale) {
	// (Indoors the streamer has no seed : the world of the save has one)
	m_journeyMarks.clear();
	if (m_streamer == nullptr || !worldgen::InfiniteSeed(WorldDirectory())) {
		return "";
	}
	auto middle = m_journeyAt;
	const auto player = playerPosition();
	if (outdoors() && m_streamer->infinite() && player) {
		const auto size = static_cast<float>(WorldStreamer::BlockSize);
		middle = ska::Point<int>{ static_cast<int>((player->x + size / 2.F) / size), static_cast<int>((player->y + size * 0.75F) / size) };
	}
	// (A game loaded in a room : the room is named by its door, w_room_<x>_<y>)
	if (!middle) {
		const auto map = getMapName();
		if (const auto door = mapnames::RoomDoor(map)) {
			middle = ska::Point<int>{ door->first, door->second };
		}
	}
	if (!middle) {
		return "";
	}
	const auto view = chunks::JourneyView{ middle->x, middle->y, std::clamp(width, 16, 1024), std::clamp(height, 16, 1024), std::clamp(scale, 1, 32) };
	// Its marks : what the world holds in the picture, the script names those found
	auto spots = std::vector<chunks::JourneySpot>{};
	const auto world = WorldDirectory();
	auto white = std::string{};
	ska::Assets::stream(world + "white.txt") >> white;
	for (const auto& name : ska::Assets::list(world)) {
		constexpr auto Extension = std::string_view{ ".landmark" };
		if (name.size() <= Extension.size() || name.compare(name.size() - Extension.size(), Extension.size(), Extension) != 0) {
			continue;
		}
		const auto id = name.substr(0, name.size() - Extension.size());
		auto in = ska::Assets::stream(world + name);
		auto x = 0, y = 0;
		if (in >> x >> y) {
			spots.push_back({ (id == white ? "white " : "place ") + id, x, y, {} });
		}
	}
	const auto* edges = bordersOf();
	if (edges != nullptr) {
		const auto& crossings = edges->plan().crossings;
		for (auto k = 0u; k < crossings.size(); k++) {
			const auto& c = crossings[k];
			const auto& etude = borders::EtudeOf(c);
			// (Its middle is on the paper : found from a bank, its stones)
			spots.push_back({ !etude.empty() ? "etude " + std::to_string(k) + " " + etude
				: "crossing " + std::to_string(k) + " " + std::to_string(static_cast<int>(c.a)) + " " + std::to_string(static_cast<int>(c.b)),
				c.at.first, c.at.second, { c.at, c.stoneA, c.stoneB } });
		}
	}
	if (auto* infinite = plan(); infinite != nullptr) {
		const auto left = view.middleX - (view.width / 2) * view.scale, top = view.middleY - (view.height / 2) * view.scale;
		for (auto j = worldgen::FloorDiv(top, worldgen::VillageCell); j <= worldgen::FloorDiv(top + view.height * view.scale - 1, worldgen::VillageCell); j++) {
			for (auto i = worldgen::FloorDiv(left, worldgen::VillageCell); i <= worldgen::FloorDiv(left + view.width * view.scale - 1, worldgen::VillageCell); i++) {
				if (const auto* village = infinite->village(i, j); village != nullptr) {
					spots.push_back({ "village " + std::string{ village->first ? "1 " : "0 " } + village->v.name, village->v.center.first, village->v.center.second, {} });
				}
			}
		}
	}
	// (The envoys where they stood : their chunk came once)
	{
		const auto left = view.middleX - (view.width / 2) * view.scale, top = view.middleY - (view.height / 2) * view.scale;
		for (const auto& chunk : m_streamer->envoysIn(left, top, left + view.width * view.scale - 1, top + view.height * view.scale - 1)) {
			const auto x = static_cast<int>(m_saveManager.getGameVariable("envoye_" + chunk + "_x"));
			const auto y = static_cast<int>(m_saveManager.getGameVariable("envoye_" + chunk + "_y"));
			if (x > 0 && y > 0) {
				spots.push_back({ "envoy " + std::to_string(dungeon::FactionOf(x / worldgen::Region, y / worldgen::Region)) + " " + chunk, x, y, {} });
			}
		}
	}
	m_journeyMarks.clear();
	const auto landAt = [edges](const int x, const int y) {
		const auto land = edges == nullptr ? borders::PaperLand() : edges->landAt(x, y);
		return land == borders::PaperLand() ? -1 : static_cast<int>(land);
	};
	for (const auto& mark : chunks::JourneyMarks(m_painted, view, spots, landAt)) {
		m_journeyMarks.push_back(std::to_string(mark.px) + " " + std::to_string(mark.py) + " " + mark.what);
	}
	return Ui::MemoryPictures::put("journey", chunks::Journey(m_painted, view, [this](const int x, const int y) { return m_streamer->groundAt(x, y); }));
}

const chunks::Painted* WorldState::painted() {
	return outdoors() && m_streamer->infinite() ? &m_painted : nullptr;
}

int WorldState::heardFar(const int sight) const {
	return std::min(16, sight * m_heard / 100);
}

void WorldState::refreshHeard(const unsigned int ellapsedTime) {
	m_heardAge += ellapsedTime;
	if (m_heardAge < 500) {
		return;
	}
	m_heardAge = 0;
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr || !outdoors() || !m_entityManager.hasComponent<GridMovementComponent>(*trainer) || m_entityManager.getComponent<GridMovementComponent>(*trainer).gait != 2) {
		m_heard = 100;
		return;
	}
	const auto gap = zoneLevel() - teamLevel();
	auto found = m_heardOf.find(gap);
	if (found == m_heardOf.end()) {
		found = m_heardOf.emplace(gap, m_battleRules->heard(gap)).first;
	}
	if (found->second != m_heard && found->second > 100) {
		SLOG(ska::LogLevel::Info) << "Run : the trainer runs " << gap << " levels below the zone, heard " << found->second << " % as far";
	}
	m_heard = found->second;
}

void WorldState::keepStanding() {
	const auto player = playerPosition();
	if (!player || !outdoors() || m_streamer == nullptr || !m_streamer->entered() || battleStage() != nullptr) {
		m_standing.reset();
		return;
	}
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	const auto here = ska::Point<int>{ static_cast<int>((player->x + size / 2.F) / size), static_cast<int>((player->y + size * 0.75F) / size) };
	const auto present = m_streamer->present(here.x, here.y);
	if (present && m_streamer->standable(here.x, here.y)) {
		m_standing = here;
		m_journeyAt = here;
		return;
	}
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (!m_standing || trainer == nullptr) {
		return;
	}
	SLOG(ska::LogLevel::Info) << "Invariant : the trainer " << (present ? "on the paper" : "on a chunk still to come") << " at block (" << here.x << ", " << here.y << "), put back on (" << m_standing->x << ", " << m_standing->y << ")";
	CustomEntityManager::place(m_entityManager, getSpace(), *trainer, ska::Point<float>{ m_standing->x * size, m_standing->y * size });
}

void WorldState::updatePainted(const unsigned int ellapsedTime) {
	if (const auto land = m_saveManager.getGameVariable(LandToPaint); land > 0 && painted() != nullptr && bordersOf() != nullptr) {
		m_saveManager.setGameVariable(LandToPaint, 0);
		paintLand(land - 1);
	}
	m_painted.update(ellapsedTime);
	m_paintedAge += ellapsedTime;
	// (Saved as it changes, not with the game : a place seen stays seen ; not at each step)
	if (m_painted.dirty() && m_paintedAge >= 5000) {
		savePainted();
	}
	const auto player = playerPosition();
	if (!player || painted() == nullptr) {
		return;
	}
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	const auto x = static_cast<int>((player->x + size / 2.F) / size);
	const auto y = static_cast<int>((player->y + size / 2.F) / size);
	// The start of a new game : all sketch, until the trainer has its brush (then its village is its lesson : no big first stroke)
	if (!holdsBrush()) {
		return;
	}
	// The place the game starts from is known
	// (How far the brush paints, by the place : Data/World/brush.miniska ; nothing in a blank hole)
	const auto radius = static_cast<float>(m_battleRules->brushRadius(static_cast<int>(placeAt(x, y)), m_carnet.claimed("grand_pinceau"), m_painted.empty() && !starting(), m_storm->brushWeak()));
	if (radius <= 0.F) {
		return;
	}
	m_paintedChanged = m_painted.paint(x, y, radius) > 0 || m_paintedChanged;
	// The start of a new game : the share of its village painted, for the lesson of the brush (Levels/start.miniska, depart_village_peint)
	m_villageCount += ellapsedTime;
	if (m_paintedChanged && m_villageCount >= 500 && starting()) {
		m_villageCount = 0;
		if (const auto share = villagePainted(x, y); share >= 0) {
			m_saveManager.setGameVariable("depart_village_peint", share);
		}
	}
	// A share reached : its reward (Levels/painted.miniska ; counted from time to time, not during a battle nor a message)
	m_paintedCount += ellapsedTime;
	const auto region = worldgen::RegionOf(x, y);
	if (region != m_paintedRegion) {
		m_paintedRegion = region;
		m_paintedTold = 0;
		m_paintedChanged = true;
	}
	if (m_paintedChanged && m_paintedCount >= 1500 && m_battleStage == nullptr && trainerControlled()) {
		m_paintedCount = 0;
		m_paintedChanged = false;
		const auto percent = paintedPercent();
		// (The shares that reward are the script's)
		auto step = ska::Integer{ 0 };
		try {
			step = getScripts().call<ska::Integer>(PaintedFile, "step", { ska::NodeValue{ static_cast<ska::Integer>(percent) } });
		} catch (std::exception& e) {
			SLOG(ska::LogLevel::Error) << "Painted : no step for " << percent << "% (" << e.what() << ")";
		}
		if (step > m_paintedTold) {
			m_paintedTold = step;
			auto context = ska::scripting::ScriptContext{};
			context.name = PaintedFile;
			getScripts().start(PaintedFile, { std::to_string(region.first), std::to_string(region.second), std::to_string(percent) }, context);
		}
	}
}

void WorldState::savePainted() {
	m_paintedAge = 0;
	// (Written beside, then put in its place : a game stopped meanwhile keeps the one before)
	const auto path = SaveDirectory() + m_saveManager.getPathName() + "/painted.txt";
	{
		auto file = std::ofstream{ path + ".new", std::ios::trunc };
		m_painted.save(file);
		// (What the storm holds, with what it took)
		m_storm->save();
	}
	auto error = std::error_code{};
	std::filesystem::rename(path + ".new", path, error);
	if (error) {
		SLOG(ska::LogLevel::Error) << "Painted : " << path << " cannot be written (" << error.message() << ")";
	}
}

int WorldState::paint(const int radius) {
	const auto player = playerPosition();
	if (!player || painted() == nullptr) {
		return 0;
	}
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	const auto x = static_cast<int>((player->x + size / 2.F) / size);
	const auto y = static_cast<int>((player->y + size / 2.F) / size);
	if (radius > 0) {
		m_painted.paint(x, y, static_cast<float>(std::min(radius, 160)));
	} else {
		const auto region = worldgen::RegionOf(x, y);
		const auto side = worldgen::RegionChunks * units::ChunkBlocks;
		m_painted.paintAll(region.first * side, region.second * side, side, side);
	}
	m_paintedChanged = true;
	savePainted();
	return paintedPercent();
}

int WorldState::paintLand(const int land) {
	if (land < 0 || land >= borders::LandCount()) {
		return 0;
	}
	const auto* edges = bordersOf();
	// (Indoors, the bottom of its masterpiece : painted as the trainer steps out, before their eyes ; kept by the save : peindre_terre, 1 + it)
	if (edges == nullptr || painted() == nullptr) {
		m_saveManager.setGameVariable(LandToPaint, land + 1);
		SLOG(ska::LogLevel::Info) << "Painted : the land " << land << ", once outdoors";
		return 0;
	}
	const auto target = static_cast<borders::Land>(land);
	const auto& plan = edges->plan();
	// (The lands lie between the valley and the outer line, wavy : within it and some more, around the start)
	const auto reach = std::max(plan.outer * 3 / 2, edges->reach()) + 120;
	constexpr auto Chunk = units::ChunkBlocks;
	const auto from = std::chrono::steady_clock::now();
	auto cells = 0;
	for (auto cy = worldgen::FloorDiv(plan.start.second - reach, Chunk); cy <= worldgen::FloorDiv(plan.start.second + reach, Chunk); cy++) {
		for (auto cx = worldgen::FloorDiv(plan.start.first - reach, Chunk); cx <= worldgen::FloorDiv(plan.start.first + reach, Chunk); cx++) {
			// A chunk with none of its 9 samples in the land : out of it
			auto any = false;
			for (auto k = 0; k < 9 && !any; k++) {
				any = edges->landAt(cx * Chunk + (k % 3) * (Chunk - 1) / 2, cy * Chunk + (k / 3) * (Chunk - 1) / 2) == target;
			}
			if (!any) {
				continue;
			}
			for (auto y = cy * Chunk; y < (cy + 1) * Chunk; y += chunks::Painted::Cell) {
				for (auto x = cx * Chunk; x < (cx + 1) * Chunk; x += chunks::Painted::Cell) {
					if (edges->landAt(x, y) == target) {
						cells += m_painted.paintAll(x, y, chunks::Painted::Cell, chunks::Painted::Cell);
					}
				}
			}
		}
	}
	m_paintedChanged = true;
	savePainted();
	SLOG(ska::LogLevel::Info) << "Painted : the land " << land << ", " << cells << " cells, " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - from).count() << " ms";
	return cells;
}

int WorldState::paintedPercent() {
	const auto player = playerPosition();
	if (!player || painted() == nullptr) {
		return 0;
	}
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	const auto region = worldgen::RegionOf(static_cast<int>(player->x / size), static_cast<int>(player->y / size));
	const auto side = worldgen::RegionChunks * units::ChunkBlocks;
	return m_painted.percent(region.first * side, region.second * side, side, side);
}

worldgen::Infinite* WorldState::plan() {
	return m_streamer != nullptr && m_streamer->entered() ? m_streamer->plan() : nullptr;
}

bool WorldState::outdoors() {
	return m_streamer != nullptr && m_streamer->entered() && m_streamer->outdoors();
}

bool WorldState::waterBlock(const int x, const int y) const {
	if (x < 0 || y < 0 || static_cast<std::size_t>(x) >= m_world.getBlocksX() || static_cast<std::size_t>(y) >= m_world.getBlocksY()) {
		return false;
	}
	const auto* ground = m_world.getCollisionProfile().getBlock(0, static_cast<std::size_t>(x), static_cast<std::size_t>(y));
	return ground != nullptr && (ground->properties.bitMask & ska::TilePropertiesType::TILE_PROPERTY_WATER) != 0;
}

bool WorldState::freeBlock(const int x, const int y, const bool water) {
	if (x < 0 || y < 0 || static_cast<std::size_t>(x) >= m_world.getBlocksX() || static_cast<std::size_t>(y) >= m_world.getBlocksY()) {
		return false;
	}
	if (waterBlock(x, y) != water) {
		return false;
	}
	// (the water itself blocks the walk : in the water, only what stands in it does, a reef)
	const auto& collisions = m_world.getCollisionProfile();
	if (water) {
		const auto* middle = collisions.getBlock(1, static_cast<std::size_t>(x), static_cast<std::size_t>(y));
		if (middle != nullptr && (middle->solidCells() & ska::CollisionProfile::StandCells) != 0) {
			return false;
		}
	} else if (collisions.collide(1, static_cast<std::size_t>(x), static_cast<std::size_t>(y))) {
		return false;
	}
	// Nobody there (a character, another wild chromis), no solid part of a tile : where a character stands on the block (the
	// middle of its lower half : ska CollisionProfile::StandCells)
	const auto blockSize = static_cast<double>(m_world.getBlockSize());
	const auto margin = 2.;
	return !getSpace().shapeIn(cpBBNew(x * blockSize + blockSize / 4. + margin, y * blockSize + blockSize / 2. + margin,
		x * blockSize + 3. * blockSize / 4. - margin, (y + 1) * blockSize - margin));
}

bool WorldState::playerFree() {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	return trainer != nullptr && HasPlayerControls(m_entityManager, *trainer);
}

std::optional<ska::Point<float>> WorldState::playerPosition() {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr || !m_entityManager.hasComponent<ska::PositionComponent>(*trainer)) {
		return std::nullopt;
	}
	const auto& position = m_entityManager.getComponent<ska::PositionComponent>(*trainer);
	return ska::Point<float>{ static_cast<float>(position.x), static_cast<float>(position.y) };
}

std::vector<cpBB> WorldState::postsNear(const cpBB& box) {
	auto posts = std::vector<cpBB>{};
	if (!dungeon()) {
		return posts;
	}
	for (const auto entity : m_entityManager.entities()) {
		if (!m_entityManager.hasComponent<ChunkOwnedComponent>(entity) || !m_entityManager.getComponent<ChunkOwnedComponent>(entity).anchored
			|| !m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			continue;
		}
		const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);
		const auto x = std::round(static_cast<double>(position.x) / 48.) * 48., y = std::round(static_cast<double>(position.y) / 48.) * 48.;
		const auto post = cpBBNew(x + 5., y + 3., x + 43., y + 47.);
		if (post.l < box.r + 96. && post.r > box.l - 96. && post.b < box.t + 96. && post.t > box.b - 96.) {
			posts.push_back(post);
		}
	}
	return posts;
}

std::string WorldState::dungeonKind() const {
	for (auto faction = 0; faction < dungeon::Factions; faction++) {
		const auto kind = dungeon::KindOf(faction);
		if (!kind.empty() && mapnames::IsDungeon(m_mapName, kind)) {
			return kind;
		}
	}
	return {};
}

std::vector<ska::Point<int>> WorldState::walkedBlocks(const ska::Point<int> from, const ska::Rectangle& area) {
	// (A step of the search, pixels ; what the solver lets a body sink into another)
	constexpr auto Step = 1;
	constexpr auto Slop = 0.6;
	const auto size = static_cast<int>(m_world.getBlockSize());
	constexpr auto Feet = CustomEntityManager::TrainerShape;
	const auto offset = CustomEntityManager::physicsShapeOffset({ Feet, Feet }, size);
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	const auto columns = area.w * size / Step, rows = area.h * size / Step;
	// What a place of its feet (their corner) meets : the characters (not itself), the walls
	auto closed = std::vector<char>(static_cast<std::size_t>(columns * rows), 0);
	const auto close = [&](const cpBB& box) {
		const auto x0 = static_cast<int>(std::floor((box.l - Feet + Slop - area.x * size) / Step)) + 1, x1 = static_cast<int>(std::ceil((box.r - Slop - area.x * size) / Step)) - 1;
		const auto y0 = static_cast<int>(std::floor((box.b - Feet + Slop - area.y * size) / Step)) + 1, y1 = static_cast<int>(std::ceil((box.t - Slop - area.y * size) / Step)) - 1;
		for (auto y = std::max(0, y0); y <= std::min(rows - 1, y1); y++) {
			for (auto x = std::max(0, x0); x <= std::min(columns - 1, x1); x++) {
				closed[static_cast<std::size_t>(y * columns + x)] = 1;
			}
		}
	};
	for (const auto entity : m_entityManager.entities()) {
		if ((trainer != nullptr && entity == *trainer) || !m_entityManager.hasComponent<ska::cp::HitboxComponent>(entity)) {
			continue;
		}
		const auto shape = m_entityManager.getComponent<ska::cp::HitboxComponent>(entity).shapeIndex;
		if (!cpShapeGetSensor(&getSpace().getShape(shape).shape())) {
			close(getSpace().shapeBox(shape));
		}
	}
	// (The walls by small squares : those of a tile are of 12 pixels)
	constexpr auto Cell = 4;
	for (auto y = 0; y < area.h * size; y += Cell) {
		for (auto x = 0; x < area.w * size; x += Cell) {
			const auto l = static_cast<double>(area.x * size + x), b = static_cast<double>(area.y * size + y);
			if (getSpace().staticShapeIn(cpBBNew(l + 1., b + 1., l + Cell - 1., b + Cell - 1.))) {
				close(cpBBNew(l, b, l + Cell, b + Cell));
			}
		}
	}
	auto seen = std::vector<char>(closed.size(), 0);
	auto queue = std::vector<int>{};
	const auto start = ((from.y - area.y) * size + offset.y) / Step * columns + ((from.x - area.x) * size + offset.x) / Step;
	if (start < 0 || start >= static_cast<int>(closed.size()) || closed[static_cast<std::size_t>(start)]) {
		return {};
	}
	queue.push_back(start);
	seen[static_cast<std::size_t>(start)] = 1;
	auto blocks = std::set<std::pair<int, int>>{};
	for (auto i = std::size_t{ 0 }; i < queue.size(); i++) {
		const auto x = queue[i] % columns, y = queue[i] / columns;
		blocks.emplace((area.y * size + y * Step + Feet / 2) / size, (area.x * size + x * Step + Feet / 2) / size);
		for (const auto& [dx, dy] : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
			const auto nx = x + dx, ny = y + dy;
			const auto n = static_cast<std::size_t>(ny * columns + nx);
			if (nx >= 0 && ny >= 0 && nx < columns && ny < rows && !closed[n] && !seen[n]) {
				seen[n] = 1;
				queue.push_back(static_cast<int>(n));
			}
		}
	}
	auto result = std::vector<ska::Point<int>>{};
	for (const auto& [y, x] : blocks) {
		result.push_back({ x, y });
	}
	return result;
}

std::vector<ska::Point<float>> WorldState::litPillars() {
	// (Their sprites, lit : Levels/puzzle.miniska)
	auto result = std::vector<ska::Point<float>>{};
	for (const auto entity : m_entityManager.entities()) {
		if (!m_entityManager.hasComponent<ChunkOwnedComponent>(entity) || !m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			continue;
		}
		const auto sprite = m_entityManager.getComponent<ChunkOwnedComponent>(entity).sprite;
		if (sprite == -1048 || sprite == -1050 || sprite == -1052 || sprite == -1055) {
			const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);
			result.push_back({ static_cast<float>(position.x) + 24.F, static_cast<float>(position.y) + 24.F });
		}
	}
	std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });
	return result;
}

bool WorldState::roof() const {
	return m_mapName.size() > 2 && m_mapName.compare(m_mapName.size() - 2, 2, "_9") == 0 && dungeonKind() == "fleche";
}

bool WorldState::dungeon() const {
	for (auto faction = 0; faction < dungeon::Factions; faction++) {
		if (const auto kind = dungeon::KindOf(faction); !kind.empty() && mapnames::IsDungeon(m_mapName, kind)) {
			return true;
		}
	}
	return false;
}

float WorldState::mapZoom() const {
	if (!dungeon() || m_cameraSystem == nullptr) {
		return MapZoom;
	}
	const auto screen = m_cameraSystem->getScreenSize();
	// (From the roof of a tower, wider : what is around it)
	const auto wide = roof() ? 0.76F : 1.F;
	return std::max(0.4F, wide * std::min(static_cast<float>(screen.x) / RoomPixelsX, static_cast<float>(screen.y) / RoomPixelsY));
}

std::optional<WorldStreamer::Envoy> WorldState::nearestEnvoy() {
	const auto player = playerPosition();
	if (!player || !outdoors()) {
		return std::nullopt;
	}
	const auto size = static_cast<float>(m_world.getBlockSize());
	return m_streamer->nearestEnvoy({ static_cast<int>(player->x / size), static_cast<int>(player->y / size) }, [this](const std::string& chunk) { return envoyDone(chunk); });
}

bool WorldState::envoyDone(const std::string& chunk) const {
	return m_carnet.claimed("tache_" + chunk + "_" + std::to_string(EnvoyTasks - 1));
}

//TODO SRP
ska::Point<int> WorldState::reinit(const std::string& map, const std::optional<ska::Point<int>> localBlock) {
	if (!m_recordsLoaded) {
		m_chunkEntities->load(SaveDirectory() + m_saveManager.getPathName());
		m_recordsLoaded = true;
		auto file = ska::Assets::stream(SaveDirectory() + m_saveManager.getPathName() + "/painted.txt");
		m_painted.load(file);
		m_storm->load();
	}
	//DEBUT CLEAN UP
	// The chunks of the world left keep their entities
	m_streamer->leave();
	m_spaceSystem->reset();
	// The bodies went with the space
	m_released.clear();
	m_releasing.clear();

	auto trainer = m_entityLocator.getEntityId("trainer");
	if (trainer != nullptr) {
		auto donotDelete = std::unordered_set<ska::EntityId>{};
		donotDelete.emplace(*trainer);

		m_entityManager.removeEntities(donotDelete);
		m_entityManager.refresh();
	}
	//FIN CLEAN UP

	//DEBUT WORLD
	m_mapName = map;
	const auto size = static_cast<int>(WorldStreamer::BlockSize);
	// No block given : the player is where it was (the same map again), else where the save left it
	auto block = localBlock.value_or(m_posHero);
	const auto trainerId = trainer == nullptr ? std::optional<ska::EntityId>{} : std::optional<ska::EntityId>{ *trainer };

	//DEBUT PLAYER
	// Before the chunks : their entities react to it
	auto player = ska::EntityId{};
	if (!trainerId.has_value()) {
		player = CustomEntityManager::createTrainerNG(m_entityManager, m_spaceSystem->getSpace(), block, WorldStreamer::BlockSize);
		auto& pShape = m_spaceSystem->getSpace().getShape(m_entityManager.getComponent<ska::cp::HitboxComponent>(player).shapeIndex);
		pShape.setBounciness(0.F);
		equipTrainer();
	} else {
		player = *trainerId;
		CustomEntityManager::fillTrainer(m_entityManager, m_spaceSystem->getSpace(), player);
	}
	//FIN PLAYER

	const auto worldBlock = m_streamer->enter(map, block, m_spaceSystem->getSpace());
	CustomEntityManager::place(m_entityManager, m_spaceSystem->getSpace(), player,
		ska::Point<float>{ static_cast<float>(worldBlock.x * size), static_cast<float>(worldBlock.y * size) });

	auto hitboxHero = std::vector<ska::Rectangle> {};
	const auto& hcHero = m_entityManager.getComponent<ska::HitboxComponent>(player);
	hitboxHero.push_back({ hcHero.xOffset, hcHero.yOffset, static_cast<int>(hcHero.width), static_cast<int>(hcHero.height) });
	m_posHeroPolygon = ska::Polygon<int>{ std::move(hitboxHero) };
	//FIN WORLD

	const auto wet = m_firstState ? ska::WorldEventType::WORLD_CREATE : ska::WorldEventType::WORLD_CHANGE;
	// With the music of the place (Data/Music/music.ini) : the sound module plays it, faded into the one played
	m_placeMusic = m_musics.place(map);
	m_worldBGM = ska::Music{ m_placeMusic };
	auto we = ska::WorldEvent{ wet, m_worldBGM };
	we.blocksWidth = m_world.getBlocksX();
	we.blocksHeight = m_world.getBlocksY();
	we.blockSize = m_world.getBlockSize();
	m_eventDispatcher.ska::Observable<ska::WorldEvent>::notifyObservers(we);
	// On the water (a reload, a teleport) : on its Water chromis
	auto context = ska::scripting::ScriptContext{};
	context.name = SurfFile;
	getScripts().start(SurfFile, {}, context);
	placeRack();
	return worldBlock;
}

bool WorldState::prepareMap(const std::string& map, const ska::Point<int> position) {
	const auto size = static_cast<int>(WorldStreamer::BlockSize);
	return m_streamer == nullptr || m_streamer->prepare(map, { position.x / size, position.y / size });
}

ska::cp::Space& WorldState::getSpace() {
	assert(m_spaceSystem != nullptr && "Bad instantiation of WorldState : state not loaded but trying to access its members");
	return m_spaceSystem->getSpace();
}

ska::ScriptRunner& WorldState::getScriptRunner() {
	return *m_scripts;
}

ska::scripting::ScriptVM& WorldState::getScripts() {
	return *m_scripts;
}

BattleRules& WorldState::getBattleRules() {
	return *m_battleRules;
}

void WorldState::emitPlayerHook(const std::string& event) {
	if (m_scripts->hooks(event) == 0) {
		return;
	}
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer != nullptr) {
		m_engineScriptModule->emit(event, *trainer);
	}
}

void WorldState::battleEnded(const BattleResult& result) {
	const auto won = result.won;
	m_battles++;
	m_lastBattleWon = won;
	m_lastBattleFled = result.fled;
	// The team keeps the hit points left and the experience won
	if (result.teamIndex >= 0) {
		auto team = Team{ m_saveManager.getPathName() };
		auto creature = team.member(result.teamIndex);
		if (creature.has_value()) {
			creature->hp = result.hpLeft;
			creature->experience += result.experience;
			// It evolved in the outro (Party.evolve) : the hit points it lost in the battle, out of its new maximum
			if (result.monster != 0 && creature->id != result.monster && result.hpLeft > 0) {
				const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(creature->id) + ".ini" };
				const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
				const auto maxHp = m_battleRules->maxHp(data.exists("BaseStats hp") ? data.get<int>("BaseStats hp") : 10, m_battleRules->level(creature->experience, needed));
				creature->hp = std::max(1, maxHp - std::max(0, result.maxHp - result.hpLeft));
			}
			team.setMember(result.teamIndex, *creature);
			SLOG(ska::LogLevel::Info) << "Battle : the chromis " << creature->id << " of the team has " << creature->hp << " hit points, " << creature->experience << " experience (+" << result.experience << ")";
		}
	}
	// The others sent out : their part of the experience (they keep the hit points they had going back)
	if (!result.shared.empty()) {
		auto team = Team{ m_saveManager.getPathName() };
		for (const auto& [index, experience] : result.shared) {
			auto creature = team.member(index);
			if (creature.has_value() && index != result.teamIndex) {
				creature->experience += experience;
				team.setMember(index, *creature);
				SLOG(ska::LogLevel::Info) << "Battle : the chromis " << creature->id << " of the team has " << creature->experience << " experience (+" << experience << ", shared)";
			}
		}
	}
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	m_engineScriptModule->emit(won ? "battle.won" : (result.fled ? "battle.fled" : "battle.lost"), trainer == nullptr ? std::optional<ska::EntityId>{} : std::optional<ska::EntityId>{ *trainer });
	// A chromis caught, one evolved : in the Carnet
	carnetSyncTeam();
}

WorldState::~WorldState() {
	if (m_painted.dirty()) {
		savePainted();
	}
}

SavegameManager& WorldState::getSaveGame() {
	return m_saveManager;
}

void WorldState::offerFishing() {
	const auto player = playerPosition();
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (!player || trainer == nullptr || m_angler->fishing() || m_battleStage != nullptr || afloat() || !m_entityManager.hasComponent<GridMovementComponent>(*trainer)) {
		return;
	}
	const auto facing = m_entityManager.getComponent<GridMovementComponent>(*trainer).facing % 4;
	const int ahead[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } };
	const auto x = static_cast<int>(std::lround(player->x / units::BlockLength));
	const auto y = static_cast<int>(std::lround(player->y / units::BlockLength));
	for (const auto k : { 1, 2 }) {
		const auto bx = x + ahead[facing][0] * k, by = y + ahead[facing][1] * k;
		if (waterBlock(bx, by)) {
			// (The ring of a peak over the water : not fished)
			if (outdoors() && m_streamer->ringAt(bx, by) != chunks::RingKind::None) {
				return;
			}
			// (Something in the water there : a reef, a swimmer)
			if (!freeBlock(bx, by, true)) {
				return;
			}
			// Cast out : up to 3 blocks from the trainer, while it is free water
			auto far = k;
			while (far < 3 && freeBlock(x + ahead[facing][0] * (far + 1), y + ahead[facing][1] * (far + 1), true)) {
				far++;
			}
			auto context = ska::scripting::ScriptContext{};
			context.name = FishingFile;
			getScripts().start(FishingFile, { "offer", std::to_string(x + ahead[facing][0] * far), std::to_string(y + ahead[facing][1] * far) }, context);
			return;
		}
		// (On the ground before the water : free, nobody to talk to)
		if (!freeBlock(bx, by, false)) {
			return;
		}
	}
}

int WorldState::ring(const int x, const int y) {
	return m_streamer != nullptr && outdoors() ? static_cast<int>(m_streamer->ringAt(x, y)) : 0;
}

void WorldState::offerRing() {
	const auto player = playerPosition();
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (!player || trainer == nullptr || m_streamer == nullptr || !outdoors() || m_battleStage != nullptr || !m_entityManager.hasComponent<GridMovementComponent>(*trainer)) {
		return;
	}
	const auto facing = m_entityManager.getComponent<GridMovementComponent>(*trainer).facing % 4;
	const int ahead[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } };
	// (The blocks of the world are those of the map ; the band or the pit in front, or past a block of its rim)
	const auto px = static_cast<int>(std::lround(player->x / units::BlockLength));
	const auto py = static_cast<int>(std::lround(player->y / units::BlockLength));
	for (const auto k : { 1, 2 }) {
		const auto x = px + ahead[facing][0] * k, y = py + ahead[facing][1] * k;
		const dungeon::Places::Ring* ring = nullptr;
		if (const auto kind = m_streamer->ringAt(x, y, &ring); kind == chunks::RingKind::Band || kind == chunks::RingKind::Pit) {
			// (Its kind's script, if it has one : Data/World/peaks/<kind>.ini script)
			if (ring != nullptr && !ring->kind.script.empty()) {
				const auto file = "./" + ring->kind.script;
				auto context = ska::scripting::ScriptContext{};
				context.name = file;
				getScripts().start(file, { "offer", std::to_string(x), std::to_string(y) }, context);
			}
			return;
		}
	}
}

bool WorldState::trainerControlled() {
	const auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	return trainer != nullptr && HasPlayerControls(m_entityManager, *trainer);
}

void WorldState::react(GridMovementComponent& grid, WildCreatureComponent::Attitude attitude, ska::EntityId trainer, int sight) {
	const auto fearful = attitude == WildCreatureComponent::Attitude::Fearful;
	const auto runs = trainerRuns() ? 1 : 0;
	ReactToPlayer(grid, attitude, trainer, fearful ? m_flightStep[runs] : m_chargeStep[runs], fearful ? m_flightSight : sight);
}

void WorldState::placeMusic(const std::string& file) {
	if (file.empty() || file == m_placeMusic) {
		return;
	}
	SLOG(ska::LogLevel::Info) << "Music of the place : " << file;
	m_placeMusic = file;
	m_worldBGM = ska::Music{ file };
	playMusic("");
}

void WorldState::jingle(const std::string& name) {
	const auto file = Musics::jingle(name);
	if (file.empty()) {
		return;
	}
	SLOG(ska::LogLevel::Info) << "Jingle " << name;
	auto music = ska::Music{ file };
	auto event = ska::SoundEvent{ &music, ska::SoundEventType::PLAY_JINGLE };
	m_eventDispatcher.ska::Observable<ska::SoundEvent>::notifyObservers(event);
}

void WorldState::playMusic(const std::string& file) {
	auto music = file.empty() ? m_worldBGM : ska::Music{ file };
	auto event = ska::SoundEvent{ &music, ska::SoundEventType::PLAY_MUSIC };
	m_eventDispatcher.ska::Observable<ska::SoundEvent>::notifyObservers(event);
}
