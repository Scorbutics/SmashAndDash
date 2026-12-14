#include "Audio/Music.h"
#include "Core/Data/Events/SoundEvent.h"
#include "Game/__internalConfig/LoggerConfig.h"
#include <set>
#include <algorithm>
#include <cmath>
#include "../System/TallGrassSystem.h"
#include "../System/SilhouetteSystem.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Graphic/System/CameraFixedStrategy.h"
#include "../World/WorldState.h"
#include "StateFight.h"
#include "../../Audio/Sfx.h"
#include "../../Graphic/MapLooks.h"
#include <optional>
#include "../World/ChunkOwnedComponent.h"
#include "StateGUIBattle.h"
#include "Base/Task/Task.h"
#include "Base/Task/CompoundTask.h"
#include "../Fight/FightComponent.h"
#include "../Data/CreatureDescriptor.h"
#include "Transition/Map/SummonTransition.h"
#include "../Fight/System/TrainerItemSystem.h"
#include "../Fight/System/TrainerCoachSystem.h"
#include "../Fight/System/BondSystem.h"
#include "../Fight/System/SwitchSystem.h"
#include "../Data/Team.h"
#include "../../Graphic/CharsetSheet.h"
#include "../Fight/System/ClashSystem.h"
#include "../Fight/Moveset.h"
#include "Transition/Map/DialogTransition.h"
#include "Transition/Map/LeapTransition.h"
#include "../Mobs/WildCreatureComponent.h"
#include "../Fight/System/FightStartSystem.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"

#include "../Fight/System/SkillRefreshSystem.h"
#include "../Fight/System/BattleSystem.h"
#include "../Fight/BattleRules.h"
#include "../Data/Tomes.h"
#include "../Fight/SkillFactory.h"
#include "Base/IO/Assets.h"
#include "../Control/MovementModeComponent.h"
#include "Core/ECS/Basics/Script/ScriptAwareComponent.h"
#include "../Control/WalkFeelSystem.h"
#include "../Control/FollowerSystem.h"
#include "../Fight/System/SkillHitSystem.h"
#include "../Fight/System/BattleDirectorSystem.h"
#include "../Fight/System/FighterSystem.h"
#include "../Fight/System/BattleCameraSystem.h"
#include "../Fight/FighterComponent.h"
#include "../Fight/BattleComponent.h"
#include "../Fight/SkillsHolderComponent.h"
#include "../CustomEntityManager.h"
#include "Physic/Space.h"
#include "Physic/Shape.h"
#include <chipmunk/chipmunk.h>
#include <cstdlib>
#include "Scripting/ScriptVM.h"

namespace {
	BattleComponent Fighter(BattleRules& rules, const ska::IniReader& data, int monster, int level) {
		const auto base = [&data](const std::string& statistic) {
			const auto key = "BaseStats " + statistic;
			return data.exists(key) ? data.get<int>(key) : 10;
		};
		auto fighter = BattleComponent{};
		fighter.monster = monster;
		fighter.level = level;
		fighter.maxHp = rules.maxHp(base("hp"), level);
		fighter.hp = fighter.maxHp;
		fighter.attack = rules.stat(base("attack"), level);
		fighter.defense = rules.stat(base("defense"), level);
		fighter.speAttack = rules.stat(base("spe_attack"), level);
		fighter.speDefense = rules.stat(base("spe_defense"), level);
		fighter.speed = rules.stat(base("speed"), level);
		fighter.type1 = data.exists("Description type1") ? data.get<std::string>("Description type1") : "plain";
		fighter.type2 = data.exists("Description type2") ? data.get<std::string>("Description type2") : "none";
		if (data.exists("Random weight_min") && data.exists("Random weight_max")) {
			fighter.weight = static_cast<int>((data.get<float>("Random weight_min") + data.get<float>("Random weight_max")) * 5.F);
		}
		SLOG_STATIC(ska::LogLevel::Info, StateFight) << "Battle : creature " << monster << " level " << level << ", " << fighter.maxHp << " hit points";
		return fighter;
	}

	// A chromis that crossed the page, still a sketch (Tomes.h) : its statistics (not its hit points) those of a lower level
	BattleComponent Sketched(BattleRules& rules, BattleComponent fighter, const ska::IniReader& data, const int level) {
		if (level >= fighter.level) {
			return fighter;
		}
		const auto base = [&data](const std::string& statistic) {
			const auto key = "BaseStats " + statistic;
			return data.exists(key) ? data.get<int>(key) : 10;
		};
		fighter.attack = rules.stat(base("attack"), level);
		fighter.defense = rules.stat(base("defense"), level);
		fighter.speAttack = rules.stat(base("spe_attack"), level);
		fighter.speDefense = rules.stat(base("spe_defense"), level);
		fighter.speed = rules.stat(base("speed"), level);
		SLOG_STATIC(ska::LogLevel::Info, StateFight) << "Battle : creature " << fighter.monster << " is a sketch, it fights as at level " << level;
		return fighter;
	}

	// The blessing of a chromis of the team (its file's [Blessing] skill, Party.bless : the Tomes), none : not blessed
	std::optional<SkillDescriptor> Blessing(const std::string& teamFile, const unsigned int blockSize) {
		if (!ska::Assets::exists(teamFile)) {
			return {};
		}
		const auto member = ska::IniReader{ teamFile };
		if (!member.exists("Blessing skill") || member.get<std::string>("Blessing skill").empty()) {
			return {};
		}
		auto skill = SkillDescriptor{};
		SkillFactory::Load(skill, "./Data/Skills/" + member.get<std::string>("Blessing skill") + ".ini", blockSize);
		if (skill.name.empty()) {
			return {};
		}
		return skill;
	}

	// A wild chromis of a grade (Mobs/Grade.h) : its hit points, its attack and defense statistics (not its speed) raised
	BattleComponent Graded(BattleRules& rules, BattleComponent fighter, Grade grade) {
		fighter.grade = static_cast<int>(grade);
		if (grade == Grade::Ordinary) {
			return fighter;
		}
		const auto percent = rules.gradeStats(GradeName(grade));
		const auto raise = [percent](int value) { return std::max(1, value * percent / 100); };
		fighter.maxHp = raise(fighter.maxHp);
		fighter.hp = fighter.maxHp;
		fighter.attack = raise(fighter.attack);
		fighter.defense = raise(fighter.defense);
		fighter.speAttack = raise(fighter.speAttack);
		fighter.speDefense = raise(fighter.speDefense);
		SLOG_STATIC(ska::LogLevel::Info, StateFight) << "Battle : the wild chromis is " << GradeName(grade) << " (" << percent << " %), " << fighter.maxHp << " hit points";
		return fighter;
	}
}

StateFight::StateFight(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& ws, ska::Point<int> fightPos, FightComponent fc) :
	m_eventDispatcher(ged),
	m_entityManager(em),
	m_worldState(ws),
	m_opponentScriptId(fc.opponentScriptId),
	m_creatureScriptId(fc.creatureScriptId),
	m_opponentLevel(fc.level < 1 ? 1 : static_cast<int>(fc.level)),
	m_creatureExperience(fc.creatureExperience),
	m_creatureHp(fc.creatureHp),
	m_creatureTeamIndex(fc.creatureTeamIndex),
	m_creaturePosition(fc.creaturePosition),
	m_opponent("./Data/Monsters/" + ska::StringUtils::intToStr(fc.opponentScriptId) + ".ini"),
	m_creature("./Data/Monsters/" + ska::StringUtils::intToStr(fc.creatureScriptId) + ".ini"),
	m_creatureId(fc.fighterCreature),
	m_trainerId(fc.trainer),
	m_opponentId(fc.fighterOpponent),
	m_sceneLoaded(false),
	m_loadState(0),
	m_ic(nullptr),
	m_skillFactory(ws, fc.level),
	m_loader(m_entityManager, m_eventDispatcher, m_worldState, m_creatureId, m_opponentId, m_trainerId, m_landing, &m_ic),
	m_fightPos(fightPos),
	m_companionsData(fc.companions),
	m_canFlee(fc.canFlee),
	m_trainerBattle(fc.trainerBattle),
	m_opponentGrade(fc.grade),
	m_companionGrades(fc.companionGrades),
	m_joined(fc.joined) {
	if (const auto* wild = m_entityManager.find<WildCreatureComponent>(m_opponentId); wild != nullptr) {
		m_opponentLair = wild->lair;
	}
	// The Carnet : the wild chromis fought (their notes)
	m_worldState.carnetFight(fc.opponentScriptId, static_cast<int>(fc.level));
	for (const auto& [monster, level] : fc.companions) {
		m_worldState.carnetFight(monster, static_cast<int>(level));
	}
}

bool StateFight::onGameEvent(ska::GameEvent& ge) {
	if(ge.getEventType() == ska::GameEventType::GAME_WINDOW_READY ||
		ge.getEventType() == ska::GameEventType::GAME_WINDOW_RESIZED) {
		m_screenSize = ska::Point<int>(ge.windowWidth, ge.windowHeight);
	}
	return true;
}

namespace {
	// A line of the dialogs of the battle, from the script of its steps (Data/Battle/steps.miniska : message), else the
	// fallback
	std::string StepMessage(WorldState& worldState, const std::string& step, const std::string& name, std::string fallback) {
		try {
			return worldState.getScripts().call<std::string>(BattleDirectorSystem::StepsFile, "message",
				{ ska::NodeValue{ std::make_shared<std::string>(step) }, ska::NodeValue{ std::make_shared<std::string>(name) } });
		} catch (std::exception& e) {
			SLOG_STATIC(ska::LogLevel::Warn, StateFight) << "Battle : no message for the step " << step << " : " << e.what();
			return fallback;
		}
	}
}

StateFight::~StateFight() {
	if (m_worldState.battleStage() == &m_stage) {
		m_worldState.setBattleStage(nullptr);
	}
}

// The camera, and what the map keeps showing under the battle
void StateFight::addMapSystems() {
	auto cameraSystem = std::make_unique<ska::CameraSystem>(m_entityManager, m_eventDispatcher, std::make_unique<ska::CameraFixedStrategy>(m_fightPos), m_screenSize.x, m_screenSize.y);
	m_cameraSystem = cameraSystem.get();
	addLogic(std::move(cameraSystem));	
	addLogic(std::make_unique<VesselSystem>(m_entityManager));
	// The fighters in tall grass too
	addLogic(std::make_unique<TallGrassSystem>(m_entityManager, m_worldState));
	// The characters hidden behind the objects of the map : their silhouette
	addLogic(std::make_unique<SilhouetteSystem>(m_entityManager, m_worldState));
}

// The fighters and the rules of this battle on its stage
void StateFight::setUpStage(BattleRules& rules) {
	// The fighters : the chromis of the player (keys, or the AI with SAD_BATTLE_AUTOPLAY), the wild chromis (AI)
	m_stage.player = m_creatureId;
	rules.forget();
	m_stage.dodge = rules.dodgeRules();
	m_stage.reading = rules.readingRules();
	m_stage.switching = rules.switchRules();
	m_stage.teamIndex = m_creatureTeamIndex;
	m_stage.sendOut(m_creatureTeamIndex);
	m_stage.bench = [this]() { return bench(); };
	m_stage.switchTo = [this](int index) { return switchTo(index); };
	m_stage.trainer = m_trainerId;
	for (const auto& [member, at] : m_joined) {
		m_stage.joined.push_back(member);
	}
	m_stage.freeTrainer = [this]() { freeTrainer(); };
	m_stage.fighters = { m_creatureId, m_opponentId };
	auto creatureState = FighterComponent{};
	creatureState.team = 0;
	creatureState.opponent = m_opponentId;
	creatureState.player = true;
	creatureState.controlledByAI = std::getenv("SAD_BATTLE_AUTOPLAY") != nullptr;
	m_stage.deck = m_worldState.boating();
	if (m_worldState.afloat() && !m_stage.deck) {
		creatureState.swims = WorldState::swims(m_creatureScriptId);
		creatureState.hovers = !creatureState.swims && WorldState::flies(m_creatureScriptId);
	}
	m_entityManager.addComponent<FighterComponent>(m_creatureId, std::move(creatureState));
	auto opponentState = FighterComponent{};
	opponentState.team = 1;
	opponentState.opponent = m_creatureId;
	// SAD_BATTLE_PASSIVE (environment) : the wild chromis do nothing (to test a battle : moving around, the drawing)
	opponentState.controlledByAI = std::getenv("SAD_BATTLE_PASSIVE") == nullptr;
	// The AI of the fighters do not decide at the same time
	opponentState.nextDecision = 150;
	m_entityManager.addComponent<FighterComponent>(m_opponentId, std::move(opponentState));
	createCompanions(rules);
	// The fighters move freely : sorted by their position, not by their block
	for (const auto fighter : m_stage.fighters) {
		if (m_entityManager.hasComponent<ska::GraphicComponent>(fighter)) {
			m_entityManager.getComponent<ska::GraphicComponent>(fighter).sortStep = 0;
		}
	}
	// (Here, not when the battle is asked : a script can ask for it, the rules are scripts too)
	// (A blank hole : closed in as a dungeon, its hard borders)
	m_stage.canFlee = rules.canFlee(m_worldState.dungeon() || m_worldState.inHole(), m_trainerBattle, m_canFlee);
	// (Far above the chromis of the player : longer to flee)
	m_stage.fleeDelay = rules.fleeTime(m_opponentLevel - rules.level(m_creatureExperience, m_creature.exists("Experience level_1_exp_needed") ? m_creature.get<int>("Experience level_1_exp_needed") : 0));
	SLOG(ska::LogLevel::Info) << "Battle : fleeing takes " << m_stage.fleeDelay << " ms out of the arena";
	m_stage.setSoundPlayer([this](BattleSound sound) { m_sounds.play(sound); });
	trainerBlocks(false);
	if (m_entityManager.hasComponent<ska::PositionComponent>(m_trainerId)) {
		const auto& position = m_entityManager.getComponent<ska::PositionComponent>(m_trainerId);
		m_stage.trainerHome = ska::Point<float>{ static_cast<float>(position.x), static_cast<float>(position.y) };
		SLOG(ska::LogLevel::Info) << "Battle : the fight found the trainer at " << position.x << "; " << position.y;
	}
}

BattleSystem& StateFight::addBattleSystems(BattleRules& rules, unsigned int blockSize) {
	// The director first : it updates the time of the battle (hit stops) used by the others
	addLogic(std::make_unique<BattleDirectorSystem>(m_entityManager, m_worldState, m_eventDispatcher, m_stage, m_creatureTeamIndex));
	auto battleSystem = std::make_unique<BattleSystem>(m_entityManager, m_eventDispatcher, rules, m_stage, blockSize);
	auto& battle = *battleSystem;
	addLogic(std::move(battleSystem));
	// The items of the trainer (a potion, a capture item)
	addLogic(std::make_unique<TrainerItemSystem>(m_entityManager, m_eventDispatcher, m_worldState, m_stage));
	// The trainer follows the fight from behind its chromis and comments it (Data/Battle/lines.miniska)
	addLogic(std::make_unique<TrainerCoachSystem>(m_entityManager, m_worldState, m_stage));
	// The bond between the trainer and its chromis : full, it unleashes the strongest skill of the chromis (a cinematic)
	addLogic(std::make_unique<BondSystem>(m_entityManager, m_eventDispatcher, m_worldState, m_stage, battle));
	// Switching creature (and the relay of the Lien)
	addLogic(std::make_unique<SwitchSystem>(m_entityManager, m_eventDispatcher, rules, m_stage, battle));
	// The turns of the classic battles : a clash, an opening (Data/Battle/clash.miniska)
	auto clashSystem = std::make_unique<ClashSystem>(m_entityManager, m_eventDispatcher, m_worldState, m_stage, blockSize);
	m_clash = clashSystem.get();
	addLogic(std::move(clashSystem));
	addLogic(std::make_unique<FighterSystem>(m_entityManager, m_eventDispatcher, m_worldState, m_stage));
	addLogic(std::make_unique<BattleCameraSystem>(m_entityManager, m_worldState.getCamera(), m_stage));
	addLogic(std::make_unique<SkillRefreshSystem>(m_entityManager, m_stage));
	addLogic(std::make_unique<SkillHitSystem>(m_entityManager, m_eventDispatcher, rules, m_stage));
	return battle;
}

// The statistics and the skills of the two fighters, the interface of the battle
void StateFight::loadFighters(BattleRules& rules, BattleSystem& battle) {
	// Statistics of the fighters : from their data and their level, with the battle rules (scripts)
	const auto experienceNeeded = m_creature.exists("Experience level_1_exp_needed") ? m_creature.get<int>("Experience level_1_exp_needed") : 0;
	const auto creatureLevel = rules.level(m_creatureExperience, experienceNeeded);
	auto creatureFighter = Fighter(rules, m_creature, m_creatureScriptId, creatureLevel);
	// The chromis of the team fights with its hit points left
	if (m_creatureTeamIndex >= 0) {
		const auto file = Team{ m_worldState.getSaveGame().getPathName() }.path(m_creatureTeamIndex);
		creatureFighter = Sketched(rules, std::move(creatureFighter), m_creature, tomes::SketchLevel(file, creatureLevel));
		creatureFighter.hp = std::max(1, std::min(m_creatureHp, creatureFighter.maxHp));
	}
	m_loader.setFighters(std::move(creatureFighter), Graded(rules, Fighter(rules, m_opponent, m_opponentScriptId, m_opponentLevel), m_opponentGrade));
	addSubState(std::make_unique<StateGUIBattle>(m_entityManager, m_stage, battle, m_worldState.getCamera(), m_worldState));
	m_looks = std::make_shared<MapLooks>(m_worldState);

	//TODO add IA input context ???
	//m_iaICM.addContext(ska::InputContextPtr());

	SkillsHolderComponent shc;
	const auto moveset = m_creatureTeamIndex >= 0 ? TeamMoveset(m_worldState, m_creatureTeamIndex) : std::vector<int>{};
	SkillFactory{ m_worldState, static_cast<unsigned int>(creatureLevel) }.loadSkills(m_creature, m_creatureId, shc, &moveset);
	m_entityManager.addComponent<SkillsHolderComponent>(m_creatureId, std::move(shc));
	if (m_creatureTeamIndex >= 0) {
		m_stage.blessing = Blessing(Team{ m_worldState.getSaveGame().getPathName() }.path(m_creatureTeamIndex), m_worldState.getWorld().getBlockSize());
	}

	SkillsHolderComponent shcOpponent;
	m_skillFactory.loadSkills(m_opponent, m_opponentId, shcOpponent);

	m_entityManager.addComponent<SkillsHolderComponent>(m_opponentId, std::move(shcOpponent));
	m_descriptor.load(m_opponent, "Description");
}

// The keys of the trainer move its chromis
void StateFight::takeControls() {
	// A copy for the chromis (the input of the trainer is held during the battle, maybe by a dialog already)
	if (const auto* input = m_entityManager.find<ska::InputComponent>(m_trainerId); input != nullptr) {
		m_input = *input;
	}
	// The chromis moves with the normal walk of the trainer (not its movement mode : ex "locked" during a cutscene)
	if (m_entityManager.hasComponent<MovementModeComponent>(m_trainerId)) {
		const auto& movementMode = m_entityManager.getComponent<MovementModeComponent>(m_trainerId);
		m_input.movePower = movementMode.walkPower;
	}
	// The jump key dodges in a battle (FighterSystem) : the chromis does not jump
	m_input.jumpPower = 0.F;
	// Its walk on the map is over : its drawing is back to normal (WalkFeelSystem)
	if (m_entityManager.hasComponent<ska::GraphicComponent>(m_trainerId)) {
		WalkFeelSystem::reset(m_entityManager.getComponent<ska::GraphicComponent>(m_trainerId));
	}
	// The chromis that follows the trainer comes out of its capture item in the battle : it comes back after it
	FollowerSystem::dismiss(m_entityManager, m_worldState);
	m_ic = &m_input;
	// The keys move the chromis : the input of the trainer is held until the end of the battle (as it was)
	m_entityManager.hold<ska::InputComponent>(m_trainerId);
}

void StateFight::queueIntro() {
	// The intro : the wild chromis touched jumps back (the room of the battle), it appears (a dialog), the trainer throws
	// its capture item next to it, the chromis of the player comes out of the light
	const auto blockPixels = static_cast<float>(m_worldState.getWorld().getBlockSize());
	const auto& trainerPosition = m_entityManager.getComponent<ska::PositionComponent>(m_trainerId);
	const auto& opponentPosition = m_entityManager.getComponent<ska::PositionComponent>(m_opponentId);
	const auto gap = static_cast<int>(std::lround((std::abs(static_cast<float>(trainerPosition.x - opponentPosition.x)) + std::abs(static_cast<float>(trainerPosition.y - opponentPosition.y))) / blockPixels));
	// The encounter : its sound and the music of the battle (by the grade of the wild chromis, Data/Music/music.ini), as the battle starts
	m_sounds.play(BattleSound::Encounter);
	// (Its cry : Sounds/Cries/<species>.ogg, tools/assets/sfx.py)
	Sfx::play("Cries/" + std::to_string(m_opponentScriptId), 0.8F);
	// (The guardian of a small dungeon : its own ; the one a script asked for : Battle.music, the being of the white tower)
	auto battleMusic = m_worldState.musics().battle(m_opponentGrade, !m_companionGrades.empty());
	const auto asked = m_worldState.takeBattleMusic();
	if (!asked.empty() && !m_worldState.musics().named(asked).empty()) {
		battleMusic = m_worldState.musics().named(asked);
		SLOG(ska::LogLevel::Info) << "Battle : its music, " << asked;
	} else if (m_opponentGrade == Grade::Boss && m_worldState.getMapName().find("_petit") != std::string::npos && !m_worldState.musics().named("guardian").empty()) {
		battleMusic = m_worldState.musics().named("guardian");
	}
	if (!battleMusic.empty()) {
		auto music = ska::Music{ battleMusic };
		auto event = ska::SoundEvent{ &music, ska::SoundEventType::PUSH_MUSIC };
		m_eventDispatcher.ska::Observable<ska::SoundEvent>::notifyObservers(event);
		m_musicPushed = true;
	}
	if (gap < IntroGap) {
		queueTask(std::make_unique<LeapTransition>(m_entityManager, m_worldState, m_opponentId, m_trainerId, IntroGap - gap));
	}
	queueTask(std::make_unique<DialogTransition>(0, m_entityManager, m_eventDispatcher, m_trainerId, StepMessage(m_worldState, "intro", m_descriptor.getName(), "Un " + m_descriptor.getName() + " sauvage apparaît !")));
	queueTask(std::make_unique<SummonTransition>(m_entityManager, [this]() { return throwPath(); }, m_landing));
	// (The chromis of the player out of its ball : its cry)
	queueTask(std::make_unique<ska::RunnableLambda>([this]() {
		Sfx::play("Cries/" + std::to_string(m_creatureScriptId), 0.7F);
		return false;
	}));
	queueTask(m_loader.load());
}

void StateFight::beforeLoad(ska::State* lastScene) {
	m_stage.mapZoom = m_worldState.mapZoom();
	if (m_worldState.dungeon()) {
		const auto room = m_worldState.roomArea();
		m_stage.mapCenter = ska::Point<float>{ static_cast<float>(room.x + room.w / 2), static_cast<float>(room.y + room.h / 2) };
	}
	m_stage.season = m_worldState.season();
	m_worldState.setBattleStage(&m_stage);
	/* If already loaded... */
	/*
	if (m_worldState.loadedOnce()) {
		m_entityManager.refreshEntities();
	}
	*/

	if (m_sceneLoaded) {
		return;
	}

	addMapSystems();
	auto& rules = m_worldState.getBattleRules();
	const auto blockSize = static_cast<unsigned int>(m_worldState.getWorld().getBlockSize());
	setUpStage(rules);
	loadFighters(rules, addBattleSystems(rules, blockSize));
	takeControls();
	queueIntro();
}

ska::Point<int> StateFight::landingBlock() {
	// The block next to the wild chromis, on the side of the trainer (throwPath)
	const auto blockSize = static_cast<int>(m_worldState.getWorld().getBlockSize());
	const auto& trainer = m_entityManager.getComponent<ska::PositionComponent>(m_trainerId);
	const auto& opponent = m_entityManager.getComponent<ska::PositionComponent>(m_opponentId);
	const auto dx = trainer.x - opponent.x;
	const auto dy = trainer.y - opponent.y;
	const auto horizontal = std::abs(dx) > std::abs(dy);
	return { static_cast<int>(opponent.x) / blockSize + (horizontal ? (dx >= 0 ? 1 : -1) : 0),
		static_cast<int>(opponent.y) / blockSize + (horizontal ? 0 : (dy >= 0 ? 1 : -1)) };
}

std::pair<ska::Point<float>, ska::Point<float>> StateFight::throwPath() {
	const auto center = [this](ska::EntityId entity) {
		return ska::PositionComponent::getCenterPosition(m_entityManager.getComponent<ska::PositionComponent>(entity), m_entityManager.getComponent<ska::HitboxComponent>(entity));
	};
	const auto blockSize = static_cast<float>(m_worldState.getWorld().getBlockSize());
	const auto from = center(m_trainerId);
	const auto opponent = center(m_opponentId);
	// The block next to the wild chromis, on the side of the trainer (on the axis where they are the farthest apart)
	const auto dx = from.x - opponent.x;
	const auto dy = from.y - opponent.y;
	const auto horizontal = std::abs(dx) > std::abs(dy);
	auto to = horizontal ? ska::Point<float>{ opponent.x + (dx >= 0.F ? blockSize : -blockSize), opponent.y } :
		ska::Point<float>{ opponent.x, opponent.y + (dy >= 0.F ? blockSize : -blockSize) };
	// Too close to the trainer (the wild chromis could not jump back) : between them
	if (std::abs(to.x - from.x) + std::abs(to.y - from.y) < blockSize * 0.9F) {
		to = ska::Point<float>{ (from.x + opponent.x) / 2.F, (from.y + opponent.y) / 2.F };
	}
	// Not free (a wall, the water, a character) : where its physics body already is (a free block next to the trainer,
	// FightStartSystem)
	const auto landing = ska::Point<int>{ static_cast<int>(to.x / blockSize), static_cast<int>(to.y / blockSize) };
	const auto own = ska::Point<int>{ m_creaturePosition.x / static_cast<int>(blockSize), m_creaturePosition.y / static_cast<int>(blockSize) };
	if (landing != own && !m_worldState.freeBlock(landing.x, landing.y)) {
		to = ska::Point<float>{ (static_cast<float>(own.x) + 0.5F) * blockSize, (static_cast<float>(own.y) + 0.5F) * blockSize };
	}
	// The trainer faces where it throws (0 : down, 1 : right, 2 : up, 3 : left)
	if (m_entityManager.hasComponent<ska::AnimationComponent>(m_trainerId)) {
		m_entityManager.getComponent<ska::AnimationComponent>(m_trainerId).state = horizontal ? (dx >= 0.F ? 3 : 1) : (dy >= 0.F ? 2 : 0);
	}
	return { from, to };
}

void StateFight::park(ska::EntityId entity) {
	if (m_entityManager.hasComponent<ska::cp::HitboxComponent>(entity)) {
		CustomEntityManager::place(m_entityManager, m_worldState.getSpace(), entity, ska::Point<float>{ -100000.F, -100000.F });
	}
}

void StateFight::onGraphicUpdate(unsigned int, ska::DrawableContainer& drawables) {
	if (m_looks != nullptr) {
		m_looks->graphicUpdate(drawables);
	}
}

void StateFight::beforeUnload() {
	if (m_clash != nullptr) {
		m_clash->leave();
	}
	// The music before the battle, where it was
	if (m_musicPushed) {
		auto event = ska::SoundEvent{ nullptr, ska::SoundEventType::POP_MUSIC };
		m_eventDispatcher.ska::Observable<ska::SoundEvent>::notifyObservers(event);
		m_musicPushed = false;
	}
	// (Read before the unloading takes its fight away)
	const auto* opponentFighter = m_entityManager.find<FighterComponent>(m_opponentId);
	const auto opponentBeaten = opponentFighter != nullptr && opponentFighter->knockedOut;
	// The end of the battle was played in the battle (BattlePhase::Outro) : the player plays again, on the map as it is
	auto finalTask = std::make_unique<ska::Task>([&, opponentBeaten](ska::Task&) {
		m_loadState = 0;
		m_entityManager.release<ska::InputComponent>(m_trainerId);
		// (It followed the fight : the block it stands on now was not walked onto, stairs or a doorstep would take it away)
		auto* aware = m_entityManager.find<ska::ScriptAwareComponent>(m_trainerId);
		const auto blockSize = static_cast<int>(m_worldState.getWorld().getBlockSize());
		if (aware != nullptr && blockSize > 0 && m_entityManager.hasComponent<ska::PositionComponent>(m_trainerId) && m_entityManager.hasComponent<ska::HitboxComponent>(m_trainerId)) {
			const auto center = ska::PositionComponent::getCenterPosition(m_entityManager.getComponent<ska::PositionComponent>(m_trainerId), m_entityManager.getComponent<ska::HitboxComponent>(m_trainerId));
			aware->enteredBlock = ska::Point<int>{ (static_cast<int>(center.x) + aware->standsAside) / blockSize, static_cast<int>(center.y) / blockSize };
		}
		SLOG(ska::LogLevel::Info) << "Battle over : the player controls the trainer again";
		// (A report : where the trainer and the camera are when the map goes on ; a lost position shows here)
		if (m_entityManager.hasComponent<ska::PositionComponent>(m_trainerId)) {
			const auto& trainer = m_entityManager.getComponent<ska::PositionComponent>(m_trainerId);
			const auto& display = m_worldState.getCamera().getDisplay();
			SLOG(ska::LogLevel::Info) << "Battle over : the trainer at " << trainer.x << "; " << trainer.y << ", the camera at " << display.x << "; " << display.y
				<< " (" << display.w << " x " << display.h << ", zoom " << m_worldState.getCamera().getZoom() << ")";
		}
		m_ic = nullptr;
		m_worldState.removeCharacter(m_creatureId);
		// The members of its pack set aside : not won, back where they stood (not those K.O. or caught in it), leaving the player alone a while
		const auto won = m_worldState.lastBattleWon();
		// (The guardian of a lair beaten : the lair is over, Levels/lair.miniska places it no more)
		if (won && !m_opponentLair.empty()) {
			m_worldState.getSaveGame().setGameVariable(m_opponentLair, 1);
		}
		for (auto k = std::size_t{ 0 }; k < m_joined.size(); k++) {
			const auto [member, at] = m_joined[k];
			if (!m_entityManager.hasComponent<ska::PositionComponent>(member)) {
				continue;
			}
			const auto* fighter = k < m_companions.size() ? m_entityManager.find<FighterComponent>(m_companions[k]) : nullptr;
			const auto beaten = fighter != nullptr && (fighter->knockedOut || fighter->captured);
			if (won || beaten) {
				m_worldState.removeCharacter(member);
				continue;
			}
			CustomEntityManager::place(m_entityManager, m_worldState.getSpace(), member, at);
			if (m_entityManager.hasComponent<WildCreatureComponent>(member)) {
				m_entityManager.getComponent<WildCreatureComponent>(member).calm = FightStartSystem::CalmAfterBattle;
			}
		}
		m_joined.clear();
		// The other wild chromis of the group existed for the battle only
		for (const auto companion : m_companions) {
			m_worldState.removeCharacter(companion);
		}
		m_companions.clear();
		// The fighters still on the map are drawn as they are : the effects of the battle are over (a flash, a shrink into a
		// capture item, a fade...), else they would stay as they were at its end (ex : a wild chromis of a few pixels)
		for (const auto fighter : m_stage.fighters) {
			if (m_entityManager.hasComponent<ska::GraphicComponent>(fighter)) {
				m_entityManager.getComponent<ska::GraphicComponent>(fighter).effect = ska::RenderEffect{};
			}
		}
		// A wild chromis made for the battle (a script : Battle.start), still there (the player fled, or lost) : gone with it
		if (!m_entityManager.hasComponent<WildCreatureComponent>(m_opponentId) && m_entityManager.hasComponent<ska::PositionComponent>(m_opponentId) &&
			m_entityManager.hasComponent<FightComponent>(m_opponentId)) {
			m_worldState.removeCharacter(m_opponentId);
		}
		// The wild chromis K.O. in a battle not won (the player fled from its pack, or lost to it) : beaten, it does not come back
		if (opponentBeaten && !won && m_entityManager.hasComponent<WildCreatureComponent>(m_opponentId)) {
			m_worldState.removeCharacter(m_opponentId);
		}
		// The wild chromis still there (the player fled, or lost) : it stands still, and leaves the player alone a while
		if (m_entityManager.hasComponent<WildCreatureComponent>(m_opponentId)) {
			if (m_entityManager.hasComponent<ska::GraphicComponent>(m_opponentId)) {
				m_entityManager.getComponent<ska::GraphicComponent>(m_opponentId).sortStep = static_cast<int>(m_worldState.getWorld().getBlockSize());
			}
			m_entityManager.getComponent<WildCreatureComponent>(m_opponentId).calm = FightStartSystem::CalmAfterBattle;
			if (m_entityManager.hasComponent<ska::PositionComponent>(m_opponentId)) {
				const auto& position = m_entityManager.getComponent<ska::PositionComponent>(m_opponentId);
				CustomEntityManager::place(m_entityManager, m_worldState.getSpace(), m_opponentId, ska::Point<float>{ static_cast<float>(position.x), static_cast<float>(position.y) });
			}
		}
		trainerBlocks(true);
		return false;
	});

	queueTask(m_loader.unload());
	queueTask(std::move(finalTask));
}

std::vector<BenchMember> StateFight::bench() const {
	auto others = std::vector<BenchMember>{};
	if (m_stage.teamIndex < 0) {
		return others;
	}
	const auto team = Team{ m_worldState.getSaveGame().getPathName() };
	// (On the water without a boat : one that swims or flies)
	const auto water = m_worldState.afloat() && !m_worldState.boating();
	for (auto index = 0; index < team.size(); index++) {
		const auto member = team.member(index);
		if (index == m_stage.teamIndex || !member || member->hp <= 0 || (water && !WorldState::swims(member->id) && !WorldState::flies(member->id))) {
			continue;
		}
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(member->id) + ".ini" };
		others.push_back({ index, data.exists("Description name") ? data.get<std::string>("Description name") : "?", member->hp });
	}
	return others;
}

bool StateFight::switchTo(int index) {
	const auto others = bench();
	if (std::none_of(others.begin(), others.end(), [index](const BenchMember& m) { return m.index == index; }) ||
		!m_entityManager.hasComponent<FighterComponent>(m_creatureId) || !m_entityManager.hasComponent<ska::GraphicComponent>(m_creatureId)) {
		return false;
	}
	auto& rules = m_worldState.getBattleRules();
	auto team = Team{ m_worldState.getSaveGame().getPathName() };
	// The one going back keeps what it has left
	if (auto leaving = team.member(m_stage.teamIndex)) {
		leaving->hp = std::max(0, m_entityManager.getComponent<BattleComponent>(m_creatureId).hp);
		team.setMember(m_stage.teamIndex, *leaving);
	}
	const auto member = team.member(index);
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(member->id) + ".ini" };
	const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
	const auto level = rules.level(member->experience, needed);
	auto coming = Sketched(rules, Fighter(rules, data, member->id, level), data, tomes::SketchLevel(team.path(index), level));
	coming.hp = std::max(1, std::min(member->hp, coming.maxHp));
	m_stage.teamIndex = index;
	m_stage.sendOut(index);
	m_entityManager.getComponent<BattleComponent>(m_creatureId) = std::move(coming);
	auto skills = SkillsHolderComponent{};
	const auto moveset = TeamMoveset(m_worldState, index);
	SkillFactory{ m_worldState, static_cast<unsigned int>(level) }.loadSkills(data, m_creatureId, skills, &moveset);
	m_entityManager.getComponent<SkillsHolderComponent>(m_creatureId) = std::move(skills);
	m_stage.blessing = Blessing(team.path(index), m_worldState.getWorld().getBlockSize());
	auto& sprite = m_entityManager.getComponent<ska::GraphicComponent>(m_creatureId).animatedSprites[0];
	Charset::load(sprite, member->id);
	sprite.setDelay(100);
	// A fighter anew : what the one before did, suffered, is gone with it
	auto& state = m_entityManager.getComponent<FighterComponent>(m_creatureId);
	auto fresh = FighterComponent{};
	fresh.team = state.team;
	fresh.opponent = state.opponent;
	fresh.player = true;
	fresh.controlledByAI = state.controlledByAI;
	fresh.appear = 0;
	fresh.shownHp = static_cast<float>(m_entityManager.getComponent<BattleComponent>(m_creatureId).hp);
	if (m_worldState.afloat() && !m_stage.deck) {
		fresh.swims = WorldState::swims(member->id);
		fresh.hovers = !fresh.swims && WorldState::flies(member->id);
	}
	state = fresh;
	m_stage.playerSerial++;
	m_stage.sound(BattleSound::BallOpen);
	Sfx::play("Cries/" + std::to_string(member->id), 0.7F);
	SLOG(ska::LogLevel::Info) << "Battle : " << "the trainer switches to the chromis " << member->id << " (the place " << index << " of the team)";
	return true;
}

void StateFight::createCompanions(BattleRules& rules) {
	// Next to the first wild chromis, one block below, above, two blocks below...
	if (m_companionsData.empty() || !m_entityManager.hasComponent<ska::PositionComponent>(m_opponentId)) {
		return;
	}
	const auto blockSize = static_cast<int>(m_worldState.getWorld().getBlockSize());
	const auto& origin = m_entityManager.getComponent<ska::PositionComponent>(m_opponentId);
	const auto ox = static_cast<int>(origin.x) / blockSize;
	const auto oy = static_cast<int>(origin.y) / blockSize;
	// The free blocks around the first wild chromis (not in a wall, the water, on a character : the physics would push them
	// apart, far, the chromis of the player out of the arena), the column next to it first, then wider ; not where the
	// Chromis of the player lands (the side of the trainer)
	const auto landing = landingBlock();
	auto candidates = std::vector<ska::Point<int>>{};
	for (auto k = 0; k < 6; k++) {
		candidates.push_back({ ox + 1, oy + (k / 2 + 1) * (k % 2 == 0 ? 1 : -1) });
	}
	for (auto radius = 1; radius <= 3; radius++) {
		for (auto y = oy - radius; y <= oy + radius; y++) {
			for (auto x = ox - radius; x <= ox + radius; x++) {
				if (std::max(std::abs(x - ox), std::abs(y - oy)) == radius) {
					candidates.push_back({ x, y });
				}
			}
		}
	}
	auto next = candidates.begin();
	auto index = 0;
	for (const auto& [monster, level] : m_companionsData) {
		while (next != candidates.end() && (*next == landing || !m_worldState.freeBlock(next->x, next->y))) {
			++next;
		}
		if (next == candidates.end()) {
			SLOG(ska::LogLevel::Info) << "Battle : no room for the other wild chromis of the group";
			break;
		}
		index++;
		const auto block = *next++;
		const auto companion = CustomEntityManager::createMovingCharacterNG(m_entityManager, m_worldState.getSpace(), block, monster, blockSize);
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(monster) + ".ini" };
		const auto companionLevel = static_cast<int>(level < 1 ? 1 : level);
		// Its grade (the leader of a pack) : its stats, its size
		const auto grade = static_cast<std::size_t>(index - 1) < m_companionGrades.size() ? m_companionGrades[static_cast<std::size_t>(index - 1)] : Grade::Ordinary;
		if (grade != Grade::Ordinary && m_entityManager.hasComponent<ska::GraphicComponent>(companion)) {
			auto& graphic = m_entityManager.getComponent<ska::GraphicComponent>(companion);
			graphic.effect.scaleX = graphic.effect.scaleY = static_cast<float>(rules.gradeScale(GradeName(grade))) / 100.F;
		}
		m_entityManager.addComponent<BattleComponent>(companion, Graded(rules, Fighter(rules, data, monster, companionLevel), grade));
		auto skills = SkillsHolderComponent{};
		SkillFactory{ m_worldState, static_cast<unsigned int>(companionLevel) }.loadSkills(data, companion, skills);
		m_entityManager.addComponent<SkillsHolderComponent>(companion, std::move(skills));
		auto state = FighterComponent{};
		state.team = 1;
		state.opponent = m_creatureId;
		state.controlledByAI = std::getenv("SAD_BATTLE_PASSIVE") == nullptr;
		state.nextDecision = static_cast<unsigned long>(150 + 90 * index);
		m_entityManager.addComponent<FighterComponent>(companion, std::move(state));
		m_companions.push_back(companion);
		m_stage.fighters.push_back(companion);
	}
	SLOG(ska::LogLevel::Info) << "Battle : " << m_companions.size() << " other wild chromis in the group";
}

void StateFight::freeWild() {
	// (Pushed by a fight into a wall, a pillar : it could not move any more)
	const auto& profile = m_worldState.getWorld().getCollisionProfile();
	const auto size = static_cast<float>(m_worldState.getWorld().getBlockSize());
	constexpr auto Near = 3;
	const auto home = m_stage.trainerHome ? std::make_optional(ska::Point<int>{ static_cast<int>(std::lround(m_stage.trainerHome->x / size)), static_cast<int>(std::lround(m_stage.trainerHome->y / size)) }) : std::nullopt;
	for (const auto entity : m_entityManager.entities()) {
		if (!m_entityManager.hasComponent<WildCreatureComponent>(entity) || !m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			continue;
		}
		const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);
		const auto x = static_cast<int>(std::lround(static_cast<float>(position.x) / size)), y = static_cast<int>(std::lround(static_cast<float>(position.y) / size));
		// (The parked ones, those in the water)
		if (x < 0 || y < 0 || static_cast<std::size_t>(x) >= m_worldState.getWorld().getBlocksX() || static_cast<std::size_t>(y) >= m_worldState.getWorld().getBlocksY()
			// (On the block of the trainer too : it is the one moved)
			|| m_worldState.waterBlock(x, y) || (!profile.collide(1, static_cast<std::size_t>(x), static_cast<std::size_t>(y)) && !(home && home->x == x && home->y == y))) {
			continue;
		}
		auto best = std::optional<std::pair<int, int>>{};
		auto least = 1e9F;
		for (auto by = y - Near; by <= y + Near; by++) {
			for (auto bx = x - Near; bx <= x + Near; bx++) {
				const auto far = std::hypot(static_cast<float>(bx - x), static_cast<float>(by - y));
				if (far < least && !(home && home->x == bx && home->y == by) && m_worldState.freeBlock(bx, by)) {
					least = far;
					best = std::make_pair(bx, by);
				}
			}
		}
		if (best) {
			SLOG(ska::LogLevel::Info) << "Battle over : a wild chromis was in a wall at block " << x << ", " << y << ", now at " << best->first << ", " << best->second;
			CustomEntityManager::place(m_entityManager, m_worldState.getSpace(), entity, { static_cast<float>(best->first) * size, static_cast<float>(best->second) * size });
		}
	}
}

void StateFight::freeTrainer() {
	// Back where the fight found it, whatever the fight walked it onto (TrainerCoachSystem walked it there ; a fight cut short : at once)
	if (m_stage.trainerHome && m_entityManager.hasComponent<ska::PositionComponent>(m_trainerId)) {
		CustomEntityManager::place(m_entityManager, m_worldState.getSpace(), m_trainerId, *m_stage.trainerHome);
	}
	freeWild();
}

void StateFight::trainerBlocks(bool blocks) {
	if (!m_entityManager.hasComponent<ska::cp::HitboxComponent>(m_trainerId)) {
		return;
	}
	const auto& hitbox = m_entityManager.getComponent<ska::cp::HitboxComponent>(m_trainerId);
	cpShapeSetSensor(&m_worldState.getSpace().getShape(hitbox.shapeIndex).shape(), blocks ? cpFalse : cpTrue);
}
