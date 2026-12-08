#include "Game/__internalConfig/LoggerConfig.h"
#include "FightStartSystem.h"
#include "Game/Gameplay/World/Storm.h"
#include <cmath>
#include "../../../Utils/IDs.h"
#include "Core/Utils/RectangleUtils.h"
#include "Core/Utils/TimeUtils.h"
#include "Core/ECS/Basics/Input/InputComponent.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "../../State/StateFight.h"
#include "../../World/WorldState.h"
#include "../../CustomEntityManager.h"
#include "../../Data/MapEvent.h"
#include "Core/ECS/EntityLocator.h"
#include "Base/IO/Readers/IniReader.h"
#include "../../Data/SavegameManager.h"
#include "../../Data/Team.h"
#include "../../../Script/ScriptConstants.h"
#include "Game/Gameplay/Fight/BattleRules.h"
#include "../../World/WildSpawner.h"

bool StartBattle(CustomEntityManager& cem, CreatureGameEventDispatcher& ged, WorldState& ws, ska::EntityId trainer, ska::EntityId opponent) {
	auto& fc = cem.getComponent<FightComponent>(opponent);
	// The chromis of the player : the first of its team able to fight
	const auto team = Team{ ws.getSaveGame().getPathName() };
	// (On the water : one that swims or flies)
	const auto teamIndex = ws.fighterIndex();
	if (!teamIndex.has_value()) {
		SLOG_STATIC(ska::LogLevel::Info, FightStartSystem) << "Battle : no chromis of the team can fight";
		return false;
	}
	const auto creature = *team.member(*teamIndex);
	fc.creatureScriptId = creature.id;
	fc.creatureExperience = creature.experience;
	fc.creatureHp = creature.hp;
	fc.creatureTeamIndex = *teamIndex;
	fc.trainer = trainer;
	const auto& pc = cem.getComponent<ska::PositionComponent>(opponent);
	const auto& pcPlayer = cem.getComponent<ska::PositionComponent>(trainer);
	const int blockSize = ws.getWorld().getBlockSize();
	// It appears next to the player, towards the wild chromis (it has no position until the capture item opens, but its physics
	// body is already there)
	const auto dx = pc.x - pcPlayer.x;
	const auto dy = pc.y - pcPlayer.y;
	const auto horizontal = std::abs(dx) >= std::abs(dy);
	fc.creaturePosition = ska::Point<int>(static_cast<int>(pcPlayer.x) + (horizontal ? (dx >= 0 ? blockSize : -blockSize) : 0),
		static_cast<int>(pcPlayer.y) + (horizontal ? 0 : (dy >= 0 ? blockSize : -blockSize)));
	// On a free block (not in a wall, the water, a character : the physics would push it far away, out of the arena) : the
	// one towards the wild chromis first, else another one around the trainer
	{
		const auto tx = static_cast<int>(pcPlayer.x) / blockSize;
		const auto ty = static_cast<int>(pcPlayer.y) / blockSize;
		const int around[][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } };
		if (!ws.freeBlock(fc.creaturePosition.x / blockSize, fc.creaturePosition.y / blockSize)) {
			for (const auto& side : around) {
				if (ws.freeBlock(tx + side[0], ty + side[1])) {
					fc.creaturePosition = ska::Point<int>((tx + side[0]) * blockSize, (ty + side[1]) * blockSize);
					break;
				}
			}
		}
	}
	fc.fighterCreature = CustomEntityManager::createMovingCharacterNG(cem, ws.getSpace(), ska::Point<int>(fc.creaturePosition.x / blockSize, fc.creaturePosition.y / blockSize), fc.creatureScriptId, blockSize);
	cem.removeComponent<ska::PositionComponent>(fc.fighterCreature);
	fc.fighterOpponent = opponent;
	SLOG_STATIC(ska::LogLevel::Info, FightStartSystem) << "Battle : creature " << fc.creatureScriptId << " against creature " << fc.opponentScriptId << " level " << fc.level;

	ws.setChallenged(opponent);
	MapEvent me(MapEventType::Switch_Battle);
	me.fightComponent = &fc;
	me.position = pcPlayer;
	ged.ska::Observable<MapEvent>::notifyObservers(me);
	return true;
}

FightStartSystem::FightStartSystem(CustomEntityManager& cem, CreatureGameEventDispatcher& ged, WorldState& ws, const ska::EntityLocator& entityLocator) :
	System(cem),
	m_cem(cem),
	m_worldScene(ws),
	m_entityLocator(entityLocator),
	m_ged(ged) {
	m_t0 = ska::TimeUtils::getTicks();
}

void FightStartSystem::refresh(unsigned int ellapsedTime) {
	auto* trainer = m_entityLocator.getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr || !m_cem.hasComponent<ska::PositionComponent>(*trainer)) {
		return;
	}
	const auto* trainerGrid = m_cem.hasComponent<GridMovementComponent>(*trainer) ? &m_cem.getComponent<GridMovementComponent>(*trainer) : nullptr;
	// (A floor of a dungeon : the time to step off the stairs)
	constexpr auto StairsTicks = 1500U;
	// Not right after the map appeared, nor while the player does not play (a cutscene, a map change)
	const auto ready = ska::TimeUtils::getTicks() - m_t0 >= BATTLE_START_TICKS + (m_worldScene.dungeon() ? StairsTicks : 0U) && m_cem.hasComponent<ska::InputComponent>(*trainer) &&
		!m_worldScene.getFade().running();

	const auto dungeon = m_worldScene.dungeon();
	const auto beside = [this, trainer](const ska::EntityId wild) {
		const auto& here = m_cem.getComponent<ska::PositionComponent>(wild);
		const auto& there = m_cem.getComponent<ska::PositionComponent>(*trainer);
		return std::hypot(static_cast<float>(here.x - there.x), static_cast<float>(here.y - there.y)) < 72.F;
	};
	// (The systems learn at the end of a step what was removed in it : until then it is in their list, its number perhaps already another's)
	const auto there = [this](const ska::EntityId entity) {
		return m_cem.hasComponent<WildCreatureComponent>(entity) && m_cem.hasComponent<FightComponent>(entity) && m_cem.hasComponent<ska::PositionComponent>(entity);
	};
	auto leaving = std::vector<ska::EntityId>{};
	for (const auto entityId : getEntities()) {
		if (!there(entityId)) {
			continue;
		}
		auto& wild = m_componentAccessor.get<WildCreatureComponent>(entityId);
		wild.calm = wild.calm > ellapsedTime ? wild.calm - ellapsedTime : 0;
		auto* grid = m_componentPossibleAccessor.get<GridMovementComponent>(entityId);
		if (grid != nullptr) {
			// (Running is loud : seen from farther in a zone well above the team, WorldState::heardFar)
			m_worldScene.react(*grid, wild.calm > 0 ? WildCreatureComponent::Attitude::Passive : wild.attitude, *trainer, m_worldScene.heardFar(wild.sight));
			grid->around = dungeon;
			// (Called by the heart of a storm : it sees the player through its fog)
			if (wild.pack > Storm::HeartPack && Storm::Mine(wild.pack)) {
				grid->sight = Storm::WaveSight;
				grid->around = true;
			}
			// (In a dungeon : the player, as far as the room goes ; from another room, not at all)
			if (dungeon && grid->reaction != GridMovementComponent::Reaction::None) {
				const auto& here = m_cem.getComponent<ska::PositionComponent>(entityId);
				const auto& there = m_cem.getComponent<ska::PositionComponent>(*trainer);
				const auto a = WorldState::RoomOf(static_cast<float>(here.x) + 24.F, static_cast<float>(here.y) + 36.F);
				const auto b = WorldState::RoomOf(static_cast<float>(there.x) + 24.F, static_cast<float>(there.y) + 36.F);
				grid->sight = a.x == b.x && a.y == b.y ? 24 : 0;
				if (grid->sight == 0) {
					grid->reaction = GridMovementComponent::Reaction::None;
				}
			}
		}
		// A bird flies away when its stay is over, a fearful one as soon as it sees the player (while the player plays)
		if (wild.stay.has_value()) {
			wild.stay = std::max(0, *wild.stay - static_cast<int>(ellapsedTime));
			const auto scared = wild.attitude == WildCreatureComponent::Attitude::Fearful && wild.calm == 0 && grid != nullptr && grid->seeing;
			if (ready && (*wild.stay == 0 || scared)) {
				leaving.push_back(entityId);
				continue;
			}
		}
		if (!ready || wild.calm > 0) {
			continue;
		}
		const auto touched = (trainerGrid != nullptr && trainerGrid->touched == std::optional<ska::EntityId>{ entityId }) ||
			(grid != nullptr && grid->touched == std::optional<ska::EntityId>{ *trainer }) ||
			// (In a dungeon, one that charges : beside the player, by a corner too)
			((dungeon || (wild.pack > Storm::HeartPack && Storm::Mine(wild.pack))) && grid != nullptr && grid->reaction == GridMovementComponent::Reaction::Approach && grid->seeing && !grid->stepping && beside(entityId));
		if (!touched) {
			continue;
		}
		// (A chromis of the water only is met on the water : from the shore, its touch starts nothing, it never comes out of it)
		if (m_worldScene.outdoors() && WorldState::waterOnly(m_componentAccessor.get<FightComponent>(entityId).opponentScriptId) && !m_worldScene.afloat()) {
			continue;
		}
		SLOG(ska::LogLevel::Info) << "Battle : the trainer and a " << AttitudeName(wild.attitude) << " wild chromis touch";
		// The rules of the encounters (Data/Battle/encounters.miniska) : sometimes the wild chromis is not alone, others of
		// its kind join the battle
		auto& rules = m_worldScene.getBattleRules();
		auto& fc = m_componentAccessor.get<FightComponent>(entityId);
		fc.companions.clear();
		fc.companionGrades.clear();
		// A pack : up to 3 others of its pack near it join the battle (they leave the map : they are in the battle)
		auto joining = std::vector<ska::EntityId>{};
		if (wild.pack != 0) {
			const auto& own = m_componentAccessor.get<ska::PositionComponent>(entityId);
			const auto reach = 8.F * static_cast<float>(m_worldScene.getWorld().getBlockSize());
			for (const auto other : getEntities()) {
				if (other == entityId || joining.size() >= 3 || !there(other)) {
					continue;
				}
				const auto& otherWild = m_componentAccessor.get<WildCreatureComponent>(other);
				const auto& position = m_componentAccessor.get<ska::PositionComponent>(other);
				if (otherWild.pack != wild.pack || std::hypot(static_cast<float>(position.x - own.x), static_cast<float>(position.y - own.y)) > reach) {
					continue;
				}
				const auto& otherFight = m_componentAccessor.get<FightComponent>(other);
				fc.companions.emplace_back(otherFight.opponentScriptId, otherFight.level);
				fc.companionGrades.push_back(otherWild.grade);
				joining.push_back(other);
			}
			SLOG(ska::LogLevel::Info) << "Battle : " << joining.size() << " others of its pack join it";
		} else if (wild.grade == Grade::Boss) {
			// A boss calls two of its kind to its side
			for (auto i = 0; i < 2; i++) {
				fc.companions.emplace_back(fc.opponentScriptId, static_cast<unsigned int>(std::max(1, static_cast<int>(fc.level) - 8)));
				fc.companionGrades.push_back(Grade::Ordinary);
			}
			SLOG(ska::LogLevel::Info) << "Battle : the boss calls two of its kind";
		} else if (rules.groupOdds() > 0 && ska::NumberUtils::random(1, rules.groupOdds()) == 1) {
			const auto spread = rules.levelSpread();
			for (auto i = 0, size = rules.groupSize(); i < size; i++) {
				const auto level = rules.companionLevel(static_cast<int>(fc.level), ska::NumberUtils::random(-spread, spread));
				fc.companions.emplace_back(fc.opponentScriptId, static_cast<unsigned int>(level));
			}
		}
		// A wild chromis : the easy AI
		rules.setDifficulty(BattleRules::Easy);
		// The members of its pack : set aside, not removed (not won, they are back where they stood : StateFight). Before the battle
		// starts : it takes its data then
		fc.joined.clear();
		for (const auto member : joining) {
			const auto& at = m_componentAccessor.get<ska::PositionComponent>(member);
			fc.joined.emplace_back(member, ska::Point<float>{ static_cast<float>(at.x), static_cast<float>(at.y) });
			CustomEntityManager::place(m_cem, m_worldScene.getSpace(), member, ska::Point<float>{ -100000.F - static_cast<float>(fc.joined.size()) * 200.F, -100000.F });
		}
		if (!StartBattle(m_cem, m_ged, m_worldScene, *trainer, entityId)) {
			// No chromis of the team can fight : it leaves the player alone for a while ; its pack back at once
			wild.calm = CalmAfterBattle;
			for (const auto& [member, at] : fc.joined) {
				CustomEntityManager::place(m_cem, m_worldScene.getSpace(), member, at);
			}
			fc.joined.clear();
		}
		break;
	}
	for (const auto entity : leaving) {
		m_worldScene.wildlife().takeOff(entity);
	}
}

FightStartSystem::~FightStartSystem() {
}
