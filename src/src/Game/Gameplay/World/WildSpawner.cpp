#include "Dungeon/Layout.h"
#include <array>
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
#include "Base/IO/Assets.h"
#include "AI/IARandomMovementComponent.h"
#include "AI/IADefinedMovementComponent.h"
#include "WorldState.h"
#include "WildSpawner.h"
#include "WorldStreamer.h"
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
#include "Base/Values/Numbers/NumberUtils.h"

WildSpawner::WildSpawner(WorldState& state) :
	m_state(state) {
}

std::vector<ska::IniReader>& WildSpawner::getMobSettings() {
	return m_state.mobSettings();
}

bool WildSpawner::guarded(const std::string& lair) {
	for (const auto entity : m_state.entities().entities()) {
		if (m_state.entities().hasComponent<WildCreatureComponent>(entity) && m_state.entities().getComponent<WildCreatureComponent>(entity).lair == lair) {
			return true;
		}
	}
	// (Asked to be placed, the next frame)
	return std::any_of(m_guardsToPlace.begin(), m_guardsToPlace.end(), [&lair](const Guard& g) { return g.lair == lair; });
}

int WildSpawner::commonness(const int monster) {
	const auto found = m_commonness.find(monster);
	if (found != m_commonness.end()) {
		return found->second;
	}
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(monster) + ".ini" };
	const auto rate = data.exists("Description capture_rate") ? data.get<int>("Description capture_rate") : 255;
	return m_commonness[monster] = m_state.getBattleRules().commonness(rate);
}

ska::EntityId WildSpawner::arrivalDrawing(const int monster, ArrivalComponent arrival) {
	// The character without its physics body (it flies over the walls) : its drawing, its shadow, its feet (the hitbox, as a
	// character with a body : CustomEntityManager)
	const auto blockSize = m_state.getWorld().getBlockSize();
	auto entity = m_state.entities().createCharacter(ska::Point<int>{ 0, 0 }, monster, blockSize);
	m_state.entities().removeComponent<ska::AnimationComponent>(entity);
	auto& hitbox = m_state.entities().getComponent<ska::HitboxComponent>(entity);
	hitbox.yOffset -= static_cast<int>(hitbox.height);
	auto& position = m_state.entities().getComponent<ska::PositionComponent>(entity);
	position.x = static_cast<long>(arrival.from.x);
	position.y = static_cast<long>(arrival.from.y);
	position.z = static_cast<long>(arrival.fromHeight);
	m_state.entities().addComponent<ArrivalComponent>(entity, std::move(arrival));
	return entity;
}

bool WildSpawner::Known(const int monster) {
	if (ska::Assets::exists("./Data/Monsters/" + std::to_string(monster) + ".ini")) {
		return true;
	}
	SLOG_STATIC(ska::LogLevel::Error, WildSpawner) << "Wild chromis " << monster << " : no data for it (Data/Monsters), not placed";
	return false;
}

ska::EntityId WildSpawner::createWild(const int monster, const int level, const int pathType, const std::string& bearing, const ska::Point<int> block, const std::optional<int> stay) {
	const auto blockSize = m_state.getWorld().getBlockSize();
	auto mob = CustomEntityManager::createMovingCharacterNG(m_state.entities(), m_state.getSpace(), block, monster, blockSize);
	auto wild = WildCreatureComponent{};
	const auto [attitude, grade, pack, lair] = SplitBearing(bearing);
	wild.attitude = WildCreatureComponent::FromName(attitude);
	wild.grade = grade;
	wild.pack = pack;
	wild.lair = lair;
	// Bigger with its grade (on the map and in its battles : the same entity)
	if (grade != Grade::Ordinary && m_state.entities().hasComponent<ska::GraphicComponent>(mob)) {
		auto& graphic = m_state.entities().getComponent<ska::GraphicComponent>(mob);
		// (Asked before its arrival started : that script creates it, no rule can be asked while it runs)
		const auto asked = m_gradeScales.find(GradeName(grade));
		const auto scale = static_cast<float>(asked != m_gradeScales.end() ? asked->second : m_state.getBattleRules().gradeScale(GradeName(grade))) / 100.F;
		graphic.effect.scaleX = scale;
		graphic.effect.scaleY = scale;
	}
	wild.stay = stay;
	// (Above the team, an aggressive one sees farther)
	// (Asked before : the arrivals and the lairs create it from a script, no rule can be asked while it runs)
	// (Asked before, by its level and its place ; the place of where it came from else)
	auto sight = m_sights.find({ level, static_cast<int>(m_state.placeAt(block.x, block.y)) });
	if (sight == m_sights.end()) {
		sight = std::find_if(m_sights.begin(), m_sights.end(), [level](const auto& s) { return s.first.first == level; });
	}
	wild.sight = sight != m_sights.end() ? sight->second : WildCreatureComponent{}.sight;
	// Random : it wanders block by block, as the characters (GridMovementSystem). Predefined paths are not written in the
	// data : it stays, unless it charges the player or runs away from it
	if (pathType == 1 || wild.attitude != WildCreatureComponent::Attitude::Passive) {
		auto grid = GridMovementComponent{};
		grid.mode = GridMovementComponent::Mode::Wander;
		grid.wait = static_cast<unsigned int>(500 + ska::NumberUtils::random(0, 1499));
		const auto* trainer = m_state.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
		m_state.react(grid, wild.attitude, trainer == nullptr ? 0 : *trainer, wild.sight);
		m_state.entities().addComponent<GridMovementComponent>(mob, std::move(grid));
	}
	m_state.entities().addComponent<WildCreatureComponent>(mob, std::move(wild));
	linkPack(mob);

	FightComponent fc;
	fc.level = level;
	fc.opponentScriptId = monster;
	fc.grade = grade;
	m_state.entities().addComponent<FightComponent>(mob, std::move(fc));
	// Exactly on the block (the position of a character is the corner of its block)
	CustomEntityManager::place(m_state.entities(), m_state.getSpace(), mob, ska::Point<float>(static_cast<float>(block.x * static_cast<int>(blockSize)), static_cast<float>(block.y * static_cast<int>(blockSize))));
	SLOG(ska::LogLevel::Info) << "Wild chromis " << monster << " level " << level << " at block (" << block.x << ", " << block.y << "), " << attitude
		<< (grade != Grade::Ordinary ? std::string{ ", " } + GradeName(grade) : std::string{});
	return mob;
}

void WildSpawner::takeOff(const ska::EntityId wild) {
	if (!m_state.entities().hasComponent<FightComponent>(wild) || !m_state.entities().hasComponent<ska::PositionComponent>(wild)) {
		return;
	}
	// Copies : the drawing made below moves the components
	const auto monster = static_cast<int>(m_state.entities().getComponent<FightComponent>(wild).opponentScriptId);
	const auto position = m_state.entities().getComponent<ska::PositionComponent>(wild);
	const auto blockSize = static_cast<float>(m_state.getWorld().getBlockSize());
	// Away from the player, out of the screen
	auto away = ska::Point<float>{ 0.F, -1.F };
	const auto* trainer = m_state.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer != nullptr && m_state.entities().hasComponent<ska::PositionComponent>(*trainer)) {
		const auto& player = m_state.entities().getComponent<ska::PositionComponent>(*trainer);
		const auto dx = static_cast<float>(position.x - player.x);
		const auto dy = static_cast<float>(position.y - player.y);
		const auto length = std::hypot(dx, dy);
		if (length > 1.F) {
			away = { dx / length, dy / length };
		}
	}
	auto arrival = ArrivalComponent{};
	arrival.kind = ArrivalComponent::Kind::TakeOff;
	arrival.from = { static_cast<float>(position.x), static_cast<float>(position.y) };
	arrival.to = { arrival.from.x + away.x * FlightDistance * blockSize, arrival.from.y + away.y * FlightDistance * blockSize };
	arrival.fromHeight = 0.F;
	arrival.toHeight = static_cast<float>(FlightHeight);
	arrival.duration = 2200;
	SLOG(ska::LogLevel::Info) << "Wild chromis " << monster << " flies away from block (" << position.x / static_cast<long>(blockSize) << ", " << position.y / static_cast<long>(blockSize) << ")";
	arrivalDrawing(monster, std::move(arrival));
	// The wild chromis leaves
	m_state.removeCharacter(wild);
}

void WildSpawner::wildArrived(const ArrivalComponent& arrival) {
	const auto blockSize = static_cast<int>(m_state.getWorld().getBlockSize());
	auto block = ska::Point<int>{ static_cast<int>(std::lround(arrival.to.x)) / blockSize, static_cast<int>(std::lround(arrival.to.y)) / blockSize };
	// (Never in a village : the arrivals choose elsewhere, Data/Battle/arrivals.miniska)
	if (m_state.inVillage(block.x, block.y)) {
		SLOG(ska::LogLevel::Debug) << "Wild chromis " << arrival.monster << " : a village, it does not come";
		return;
	}
	// A swimmer (it surfaced in the water) : someone came there meanwhile, the nearest free water (2 blocks at most), else it
	// does not come
	if (m_state.waterBlock(block.x, block.y)) {
		if (!m_state.freeBlock(block.x, block.y, true)) {
			auto found = std::optional<ska::Point<int>>{};
			for (auto r = 1; r <= 2 && !found; r++) {
				for (auto dy = -r; dy <= r && !found; dy++) {
					for (auto dx = -r; dx <= r && !found; dx++) {
						if (std::max(std::abs(dx), std::abs(dy)) == r && m_state.freeBlock(block.x + dx, block.y + dy, true)) {
							found = ska::Point<int>{ block.x + dx, block.y + dy };
						}
					}
				}
			}
			if (!found) {
				return;
			}
			block = *found;
		}
		createWild(arrival.monster, arrival.level, arrival.pathType, arrival.attitude, block, arrival.stay);
		return;
	}
	if (m_state.outdoors() && WorldState::waterOnly(arrival.monster)) {
		SLOG(ska::LogLevel::Debug) << "Wild chromis " << arrival.monster << " : no water there, it does not come";
		return;
	}
	// Someone came there meanwhile : the nearest free block
	if (!m_state.freeBlock(block.x, block.y)) {
		const auto& hc = ska::Rectangle{ block.x * blockSize, block.y * blockSize, blockSize, blockSize };
		const auto target = m_state.getWorld().getCollisionProfile().placeOnNearestPracticableBlock(1, hc, 2);
		block = { target.x / blockSize, target.y / blockSize };
	}
	createWild(arrival.monster, arrival.level, arrival.pathType, arrival.attitude, block, arrival.stay);
}

bool WildSpawner::drop(const int monster, const int level, const std::string& attitude, const ska::Point<int> leaves, const ska::Point<int> block, const int rustle) {
	if (!m_state.playerPosition().has_value() || block.y <= leaves.y) {
		return false;
	}
	const auto blockSize = static_cast<float>(m_state.getWorld().getBlockSize());
	auto drop = ArrivalComponent{};
	drop.kind = ArrivalComponent::Kind::Drop;
	drop.to = { static_cast<float>(block.x) * blockSize, static_cast<float>(block.y) * blockSize };
	// It faces down (its path : from the block above)
	drop.from = { drop.to.x, drop.to.y - blockSize };
	// From the height of the leaves over its block
	drop.fromHeight = static_cast<float>(block.y - leaves.y) * blockSize - 8.F;
	drop.wait = static_cast<unsigned int>(std::max(0, rustle));
	drop.duration = 1300;
	drop.monster = monster;
	drop.level = level;
	drop.pathType = 1;
	drop.attitude = attitude;
	drop.hideout = leaves;
	drop.effect = ArrivalComponent::Effect::Leaves;
	arrivalDrawing(monster, std::move(drop));
	SLOG(ska::LogLevel::Info) << "Wild chromis " << monster << " comes down from the leaves at block (" << leaves.x << ", " << leaves.y << ")";
	return true;
}

bool WildSpawner::emerge(const int monster, const int level, const std::string& attitude, const ska::Point<int> hideout, const ska::Point<int> block, const int rustle, const std::string& effect) {
	if (!m_state.playerPosition().has_value()) {
		return false;
	}
	const auto blockSize = static_cast<float>(m_state.getWorld().getBlockSize());
	auto emerge = ArrivalComponent{};
	emerge.kind = ArrivalComponent::Kind::Emerge;
	emerge.from = { static_cast<float>(hideout.x) * blockSize, static_cast<float>(hideout.y) * blockSize };
	emerge.to = { static_cast<float>(block.x) * blockSize, static_cast<float>(block.y) * blockSize };
	emerge.arc = 30.F;
	emerge.wait = static_cast<unsigned int>(std::max(0, rustle));
	emerge.duration = 420;
	emerge.monster = monster;
	emerge.level = level;
	emerge.pathType = 1;
	emerge.attitude = attitude;
	emerge.hideout = hideout;
	emerge.effect = effect == "splash" ? ArrivalComponent::Effect::Splash : (effect == "dust" ? ArrivalComponent::Effect::Dust : ArrivalComponent::Effect::Leaves);
	arrivalDrawing(monster, std::move(emerge));
	SLOG(ska::LogLevel::Info) << "Wild chromis " << monster << " comes out of the hideout at block (" << hideout.x << ", " << hideout.y << ") : " << effect;
	return true;
}

bool WildSpawner::land(const int monster, const int level, const std::string& attitude, const ska::Point<int> block, const int stay) {
	if (!Known(monster)) {
		return false;
	}
	const auto player = m_state.playerPosition();
	if (!player.has_value()) {
		return false;
	}
	const auto blockSize = static_cast<float>(m_state.getWorld().getBlockSize());
	auto flight = ArrivalComponent{};
	flight.kind = ArrivalComponent::Kind::Land;
	flight.to = { static_cast<float>(block.x) * blockSize, static_cast<float>(block.y) * blockSize };
	// From out of the screen, high in the sky : beyond its block, seen from the player
	auto away = ska::Point<float>{ flight.to.x - player->x, flight.to.y - player->y };
	const auto length = std::hypot(away.x, away.y);
	away = length > 1.F ? ska::Point<float>{ away.x / length, away.y / length } : ska::Point<float>{ 0.F, -1.F };
	flight.from = { flight.to.x + away.x * FlightDistance * blockSize, flight.to.y + away.y * FlightDistance * blockSize };
	flight.fromHeight = static_cast<float>(FlightHeight);
	flight.duration = 3400;
	flight.monster = monster;
	flight.level = level;
	flight.pathType = 1;
	flight.attitude = attitude;
	flight.stay = stay > 0 ? std::optional<int>{ stay } : std::nullopt;
	arrivalDrawing(monster, std::move(flight));
	SLOG(ska::LogLevel::Info) << "Wild chromis " << monster << " flies in to block (" << block.x << ", " << block.y << ")";
	return true;
}

bool WildSpawner::spawnOne(const int idMob, const int zoneLevel, const int pathType, const ska::Point<int> near, const float angle, const unsigned int rmin, const unsigned int rmax, const std::vector<unsigned int>& idBlocks, const std::string& forcedGrade) {
	if (!Known(idMob)) {
		return false;
	}
	const auto blockSize = static_cast<int>(m_state.getWorld().getBlockSize());
	// Its grade (an alpha, rarely : Mobs/Grade.h), the levels it adds ; how it arrives (Data/Battle/encounters.miniska) ;
	// its attitude towards the player, its grade after it ("aggressive:alpha" : the arrival keeps it)
	const auto place = static_cast<int>(m_state.placeAt(near.x / blockSize, near.y / blockSize));
	const auto grade = forcedGrade.empty() ? m_state.getBattleRules().grade(idMob, zoneLevel, ska::NumberUtils::random(0, 999), place) : forcedGrade;
	// A pack (an ordinary one only : its leader is its grade) : they walk in together (Data/Battle/encounters.miniska pack)
	if (forcedGrade.empty() && grade == "ordinary") {
		const auto size = m_state.getBattleRules().pack(idMob, zoneLevel, m_state.teamLevel(), ska::NumberUtils::random(0, 99), ska::NumberUtils::random(0, 99));
		if (size >= 2) {
			return spawnPack(idMob, zoneLevel, size, near, angle, rmin, rmax, idBlocks);
		}
	}
	if (forcedGrade == "pack") {
		return spawnPack(idMob, zoneLevel, 4, near, angle, rmin, rmax, idBlocks);
	}
	const auto level = std::min(100, zoneLevel + m_state.getBattleRules().gradeLevel(grade));
	m_gradeScales[grade] = m_state.getBattleRules().gradeScale(grade);
	m_sights[{ level, place }] = m_state.getBattleRules().sight(level - m_state.teamLevel(), place);
	auto arrival = m_state.getBattleRules().arrival(idMob);
	if (arrival == "walk") {
		const auto found = std::find_if(species().begin(), species().end(), [idMob](const Species& s) { return s.id == idMob; });
		if (found != species().end()) {
			const auto here = ska::Point<int>{ near.x / blockSize, near.y / blockSize };
			arrival = m_state.getBattleRules().arrivalOfType(found->type1, found->type2, m_state.streamer().biomeAt(here) == 4);
		}
	}
	// (It stays in the water)
	if (arrival != "swim" && m_state.outdoors() && WorldState::waterOnly(idMob)) {
		arrival = "swim";
	}

	const auto attitude = Bearing(m_state.getBattleRules().attitude(idMob, level, m_state.teamLevel(), ska::NumberUtils::random(0, 99), place), GradeFromName(grade));
	// (Where it comes, as the rules were told : 0 the valley, 1 a land, 2 the Beyond, 3 a Blank island, 4 a blank hole)
	SLOG(ska::LogLevel::Info) << "Wild chromis " << idMob << " level " << level << " : place " << place << ", " << attitude;
	if (arrival != "walk") {
		// It flies in, it comes out of a hideout : the script places it (Data/Battle/arrivals.miniska), the dice rolled here
		const auto playerBlock = ska::Point<int>{ (near.x + blockSize / 2) / blockSize, (near.y + blockSize / 2) / blockSize };
		auto context = ska::scripting::ScriptContext{};
		context.name = ArrivalsFile;
		const auto started = m_state.getScripts().start(ArrivalsFile, { arrival, std::to_string(idMob), std::to_string(level), attitude,
			std::to_string(playerBlock.x), std::to_string(playerBlock.y), std::to_string(ska::NumberUtils::random(0, 9999)), std::to_string(ska::NumberUtils::random(0, 9999)) }, context);
		if (started) {
			return true;
		}
	}
	return walkInAt(idMob, level, pathType, attitude, near, angle, rmin, rmax, idBlocks);
}

bool WildSpawner::spawnPack(const int idMob, const int zoneLevel, const int size, const ska::Point<int> near, const float angle, const unsigned int rmin, const unsigned int rmax, const std::vector<unsigned int>& idBlocks) {
	if (!Known(idMob)) {
		return false;
	}
	// The leader walks in (out of the screen), its members around it ; all of them wander (on a leash : the members) and
	// share its attitude
	const auto leaderLevel = std::min(100, zoneLevel + m_state.getBattleRules().gradeLevel(GradeName(Grade::Leader)));
	const auto team = m_state.teamLevel();
	const auto place = static_cast<int>(m_state.placeAt(near.x / static_cast<int>(m_state.getWorld().getBlockSize()), near.y / static_cast<int>(m_state.getWorld().getBlockSize())));
	const auto attitude = m_state.getBattleRules().attitude(idMob, leaderLevel, team, ska::NumberUtils::random(0, 99), place);
	SLOG(ska::LogLevel::Info) << "Wild chromis " << idMob << " level " << leaderLevel << " : place " << place << ", " << attitude << " (a pack of " << size << ")";
	m_sights[{ leaderLevel, place }] = m_state.getBattleRules().sight(leaderLevel - team, place);
	auto leader = ska::EntityId{};
	const auto pack = ska::NumberUtils::random(1, 999999999);
	if (!walkInAt(idMob, leaderLevel, 1, Bearing(attitude, Grade::Leader, pack), near, angle, rmin, rmax, idBlocks, &leader)) {
		return false;
	}
	const auto blockSize = static_cast<int>(m_state.getWorld().getBlockSize());
	const auto& position = m_state.entities().getComponent<ska::PositionComponent>(leader);
	const auto lx = static_cast<int>(position.x) / blockSize;
	const auto ly = static_cast<int>(position.y) / blockSize;
	auto members = 0;
	for (auto r = 1; r <= 3 && members < size - 1; r++) {
		for (auto dy = -r; dy <= r && members < size - 1; dy++) {
			for (auto dx = -r; dx <= r && members < size - 1; dx++) {
				if (std::max(std::abs(dx), std::abs(dy)) != r || !m_state.freeBlock(lx + dx, ly + dy) || m_state.inVillage(lx + dx, ly + dy)) {
					continue;
				}
				const auto level = m_state.getBattleRules().companionLevel(zoneLevel, ska::NumberUtils::random(-1, 1));
				m_sights[{ level, place }] = m_state.getBattleRules().sight(level - team, place);
				createWild(idMob, level, 1, Bearing(attitude, Grade::Ordinary, pack), { lx + dx, ly + dy }, std::nullopt);
				members++;
			}
		}
	}
	SLOG(ska::LogLevel::Info) << "Wild chromis " << idMob << " : a pack of " << (members + 1) << " (level " << leaderLevel << " its leader)";
	return true;
}

bool WildSpawner::walkIn(const int monster, const int level, const std::string& attitude) {
	const auto player = m_state.playerPosition();
	if (!player.has_value()) {
		return false;
	}
	const auto blockSize = m_state.getWorld().getBlockSize();
	// A few tries around the player (a block may be a wall)
	for (auto i = 0; i < 12; i++) {
		const auto angle = static_cast<float>((2 * M_PI * ska::NumberUtils::random(0, 359)) / 360);
		if (walkInAt(monster, level, 1, attitude, { static_cast<int>(player->x), static_cast<int>(player->y) }, angle, 8 * blockSize, 13 * blockSize, {})) {
			return true;
		}
	}
	SLOG(ska::LogLevel::Info) << "Wild chromis " << monster << " : no room for it near the player";
	return false;
}

bool WildSpawner::walkInAt(const int idMob, const int level, const int pathType, const std::string& attitude, const ska::Point<int> near, const float angle, const unsigned int rmin, const unsigned int rmax, const std::vector<unsigned int>& idBlocks, ska::EntityId* created) {
	const auto blockSize = m_state.getWorld().getBlockSize();
	// (Who lives in the water only does not walk)
	if (m_state.outdoors() && WorldState::waterOnly(idMob)) {
		return false;
	}
	// It walks in : out of the screen
	const auto radius = static_cast<unsigned int>(ska::NumberUtils::random(static_cast<int>(rmin), static_cast<int>(rmax)));
	auto dest = ska::Point<int>{ static_cast<int>(radius * ska::NumberUtils::cosinus(angle) + near.x), static_cast<int>(radius * ska::NumberUtils::sinus(angle) + near.y) };
	dest.x = (dest.x / static_cast<int>(blockSize)) * static_cast<int>(blockSize);
	dest.y = (dest.y / static_cast<int>(blockSize)) * static_cast<int>(blockSize);
	const auto boxWorld = ska::Rectangle{ 0, 0, static_cast<int>(m_state.getWorld().getPixelWidth()), static_cast<int>(m_state.getWorld().getPixelHeight()) };
	if (!ska::RectangleUtils::isPositionInBox(dest, boxWorld)) {
		return false;
	}
	// Not in a wall, nor on the blocks excluded by the data (on_blockid_<i>)
	const auto bX = dest.x / static_cast<int>(blockSize);
	const auto bY = dest.y / static_cast<int>(blockSize);
	auto spawnAllowed = static_cast<std::size_t>(bX) < m_state.getWorld().getBlocksX() && static_cast<std::size_t>(bY) < m_state.getWorld().getBlocksY() && !m_state.getWorld().getCollisionProfile().collide(1, bX, bY)
		&& !m_state.inVillage(bX, bY);
	if (spawnAllowed) {
		const auto* block = m_state.getWorld().getCollisionProfile().getBlock(0, bX, bY);
		for (const auto idBlock : idBlocks) {
			if (block != nullptr && static_cast<unsigned int>(block->id.x + block->id.y * static_cast<int>(blockSize)) == idBlock) {
				spawnAllowed = false;
			}
		}
	}
	if (!spawnAllowed) {
		SLOG(ska::LogLevel::Debug) << "Wild chromis " << idMob << " : no spawn at block (" << bX << ", " << bY << ")";
		return false;
	}
	const auto hitbox = ska::Rectangle{ dest.x, dest.y, static_cast<int>(blockSize), static_cast<int>(blockSize) };
	const auto targetBlock = m_state.getWorld().getCollisionProfile().placeOnNearestPracticableBlock(1, hitbox, 1);
	const auto wild = createWild(idMob, level, pathType, attitude, { targetBlock.x / static_cast<int>(blockSize), targetBlock.y / static_cast<int>(blockSize) }, std::nullopt);
	if (created != nullptr) {
		*created = wild;
	}
	return true;
}

void WildSpawner::ambush(const int monster, const int level, const std::string& grade, const std::string& attitude, const ska::Point<int> block) {
	if (!Known(monster)) {
		return;
	}
	m_guardsToPlace.push_back({ monster, level, grade, block, attitude });
}

void WildSpawner::linkPack(const ska::EntityId wild) {
	// The members of a pack on a leash to their leader (a pack created, or back with its chunk : in any order)
	const auto own = m_state.entities().getComponent<WildCreatureComponent>(wild);
	if (own.pack == 0) {
		return;
	}
	const auto leash = [this](ska::EntityId member, ska::EntityId leader) {
		if (m_state.entities().hasComponent<GridMovementComponent>(member)) {
			auto& grid = m_state.entities().getComponent<GridMovementComponent>(member);
			grid.leader = leader;
			grid.leash = 3;
		}
	};
	for (const auto other : m_state.entities().entities()) {
		if (other == wild || !m_state.entities().hasComponent<WildCreatureComponent>(other)) {
			continue;
		}
		const auto& otherWild = m_state.entities().getComponent<WildCreatureComponent>(other);
		if (otherWild.pack != own.pack) {
			continue;
		}
		if (own.grade == Grade::Leader && otherWild.grade != Grade::Leader) {
			leash(other, wild);
		} else if (own.grade != Grade::Leader && otherWild.grade == Grade::Leader) {
			leash(wild, other);
		}
	}
}

bool WildSpawner::shore(const ska::Point<int> block) {
	for (auto y = block.y - 3; y <= block.y + 3; y++) {
		for (auto x = block.x - 6; x <= block.x + 6; x++) {
			if (x < 0 || y < 0) {
				continue;
			}
			const auto* tile = m_state.getWorld().getCollisionProfile().getBlock(0, static_cast<std::size_t>(x), static_cast<std::size_t>(y));
			if (tile != nullptr && (tile->properties.bitMask & (ska::TILE_PROPERTY_WATER | chunks::BurrowProperty)) != 0) {
				return true;
			}
		}
	}
	return false;
}

bool WildSpawner::spawnWild(const int monster, const int level, const std::string& grade) {
	if (!Known(monster)) {
		return false;
	}
	const auto* trainer = m_state.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	if (trainer == nullptr || !m_state.entities().hasComponent<ska::PositionComponent>(*trainer)) {
		return false;
	}
	// Asked by a script : the rules (scripts too) cannot be called while it runs, the next frame spawns it
	m_wildToSpawn.emplace_back(monster, level, grade);
	return true;
}

bool WildSpawner::spawnWildNow(const int monster, const int level, const std::string& grade) {
	if (!Known(monster)) {
		return false;
	}
	const auto player = m_state.playerPosition();
	if (!player.has_value()) {
		return false;
	}
	const auto blockSize = m_state.getWorld().getBlockSize();
	// A few tries around the player (walking in, a block may be a wall)
	for (auto i = 0; i < 12; i++) {
		const auto angle = static_cast<float>((2 * M_PI * ska::NumberUtils::random(0, 359)) / 360);
		if (spawnOne(monster, level, 1, { static_cast<int>(player->x), static_cast<int>(player->y) }, angle, 8 * blockSize, 13 * blockSize, {}, grade)) {
			return true;
		}
	}
	SLOG(ska::LogLevel::Info) << "Wild chromis " << monster << " : no room for it near the player";
	return false;
}

const std::vector<WildSpawner::Species>& WildSpawner::species() {
	if (!m_species.empty()) {
		return m_species;
	}
	const auto spawns = ska::IniReader{ "./Data/Battle/spawns.ini" };
	for (const auto& file : ska::Assets::list("./Data/Monsters")) {
		const auto name = std::filesystem::path{ file }.stem().string();
		if (std::filesystem::path{ file }.extension() != ".ini" || name.empty() || name.find_first_not_of("0123456789") != std::string::npos) {
			continue;
		}
		const auto data = ska::IniReader{ "./Data/Monsters/" + file };
		const auto text = [&data](const std::string& key) { return data.exists(key) ? data.get<std::string>(key) : std::string{}; };
		auto s = Species{};
		s.id = std::stoi(name);
		s.type1 = text("Description type1");
		s.type2 = text("Description type2");
		const auto spawn = [&spawns, &name](const std::string& key) { return spawns.exists(name + " " + key) ? spawns.get<int>(name + " " + key) : 0; };
		s.rate = spawn("rate");
		s.from = spawn("from");
		// (Met in the water only : it lives there, whatever its type)
		if (spawn("water") != 0) {
			s.type1 = "water";
		}
		m_species.push_back(std::move(s));
	}
	std::sort(m_species.begin(), m_species.end(), [](const Species& a, const Species& b) { return a.id < b.id; });
	return m_species;
}

const std::vector<std::pair<int, int>>& WildSpawner::habitat(const int biome, const int level, const bool near) {
	const auto key = std::make_tuple(biome, level, near);
	auto found = m_habitats.find(key);
	if (found == m_habitats.end()) {
		auto list = std::vector<std::pair<int, int>>{};
		for (const auto& s : species()) {
			// (A rare species of a home : 10 times rarer here, away from it)
			const auto weight = s.rate > 0 ? m_state.getBattleRules().away(s.id, m_state.getBattleRules().habitat(biome, s.type1, s.type2, s.rate, s.from, level, near)) : 0;
			if (weight > 0) {
				list.emplace_back(s.id, weight);
			}
		}
		found = m_habitats.emplace(key, std::move(list)).first;
	}
	return found->second;
}

int WildSpawner::wildIn(const ska::Rectangle& blocks) {
	const auto size = static_cast<float>(m_state.getWorld().getBlockSize());
	auto count = 0;
	for (const auto entity : m_state.entities().entities()) {
		if (!m_state.entities().hasComponent<WildCreatureComponent>(entity) || !m_state.entities().hasComponent<ska::PositionComponent>(entity)) {
			continue;
		}
		const auto& position = m_state.entities().getComponent<ska::PositionComponent>(entity);
		const auto x = static_cast<int>(std::lround(static_cast<float>(position.x) / size)) - blocks.x, y = static_cast<int>(std::lround(static_cast<float>(position.y) / size)) - blocks.y;
		count += x >= 0 && y >= 0 && x < blocks.w && y < blocks.h ? 1 : 0;
	}
	return count;
}

std::vector<std::pair<int, int>> WildSpawner::cast(const ska::Point<int> block, const int biome, const int level, const bool near, const std::optional<chunks::Season> as) {
	// Drawn with their weights, a number of its own for each species : a species that joins them (a higher level) changes no other one
	const auto region = worldgen::RegionOf(block.x, block.y);
	const auto season = as ? as : m_state.streamer().seasonAt(block);
	const auto place = static_cast<std::int64_t>(worldgen::FloorDiv(region.first, 2)) * 8191 + worldgen::FloorDiv(region.second, 2) * 131 + biome * 17 + (season ? static_cast<int>(*season) : 0);
	const auto water = [this](const int id) {
		const auto found = std::find_if(species().begin(), species().end(), [id](const Species& s) { return s.id == id; });
		return found != species().end() && found->type1 == "water";
	};
	auto keyed = std::vector<std::pair<double, std::pair<int, int>>>{};
	for (const auto& entry : habitat(biome, level, near)) {
		// (Met in the storms only)
		if (m_state.getBattleRules().stormOnly(entry.first)) {
			continue;
		}
		keyed.emplace_back(-std::log(std::max(1e-9, worldgen::H01(entry.first, place, 951))) / entry.second, entry);
	}
	std::sort(keyed.begin(), keyed.end());
	int left[2] = { m_state.getBattleRules().castSize(level, false), m_state.getBattleRules().castSize(level, true) };
	auto result = std::vector<std::pair<int, int>>{};
	for (const auto& [key, entry] : keyed) {
		if (left[water(entry.first) ? 1 : 0]-- > 0) {
			result.push_back(entry);
		}
	}
	return result;
}

void WildSpawner::guard(const int monster, const int level, const std::string& grade, const ska::Point<int> block, const std::string& lair) {
	if (!Known(monster)) {
		return;
	}
	// Asked by a script : the rules cannot be called while it runs, the next frame places it
	m_guardsToPlace.push_back({ monster, level, grade, block, "passive", lair });
}

int WildSpawner::spawnMob(ska::Rectangle pos, unsigned int rmin, unsigned int rmax, unsigned int nbrSpawns, ska::IniReader* dataSpawn, const std::optional<float> heading) {
	// (No chromis in the team : the blank page of the start, nothing lives there yet)
	if (nbrSpawns == 0 || Team{ m_state.getSaveGame().getPathName() }.size() == 0) {
		return 0;
	}
	std::vector<unsigned int> idBlocks;
	for (unsigned int i = 0; dataSpawn->exists("Spawn on_blockid_" + ska::StringUtils::intToStr(i)); i++) {
		idBlocks.push_back(dataSpawn->get<int>("Spawn on_blockid_" + ska::StringUtils::intToStr(i)));
	}
	const auto idMob = dataSpawn->get<int>("Data id");
	/* 0 = Predifined, 1 = Random, 2 = Fixe */
	const auto pathType = dataSpawn->get<int>("Data path_type");
	auto successfulSpawns = 0;
	auto angle = static_cast<float>((2 * M_PI* ska::NumberUtils::random(0, 359)) / 360);
	// (The player on its way : ahead of it, 50 degrees on either side ; it meets them instead of leaving them behind)
	if (heading) {
		angle = *heading + static_cast<float>(M_PI * ska::NumberUtils::random(-50, 50) / 180.);
	}
	SLOG(ska::LogLevel::Info) << "Spawn : around block (" << pos.x / static_cast<int>(m_state.getWorld().getBlockSize()) << ", " << pos.y / static_cast<int>(m_state.getWorld().getBlockSize()) << "), "
		<< (heading ? "ahead, heading " + std::to_string(static_cast<int>(std::lround(*heading * 180. / M_PI))) : std::string{ "anywhere" }) << ", " << rmin / m_state.getWorld().getBlockSize() << " to " << rmax / m_state.getWorld().getBlockSize() << " blocks";
	// The farther from the village where the game starts, the stronger (Data/Battle/encounters.miniska)
	const auto blockSize = static_cast<int>(m_state.getWorld().getBlockSize());
	// (The chunks are played as one map : its pixels are those of the world)
	const auto town = m_state.townBlock();
	const auto dx = pos.x / blockSize - town.x;
	const auto dy = pos.y / blockSize - town.y;
	const auto distance = static_cast<int>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
	const auto harder = m_state.outdoors() ? m_state.harderAt(pos.x / blockSize, pos.y / blockSize) : m_state.harder();
	for (unsigned int i = 0; i < nbrSpawns; i++) {
		// Between the minimum and the maximum level of the area
		const auto levelMin = dataSpawn->get<int>("Data level_min");
		const auto levelMax = std::max(levelMin, dataSpawn->get<int>("Data level_max"));
		// (Its land harder as the masterpieces are done elsewhere : WorldState::harderAt)
		const auto level = std::min(100, m_state.getBattleRules().wildLevel(ska::NumberUtils::random(levelMin, levelMax), distance, ska::NumberUtils::random(0, 99)) + harder);
		successfulSpawns += spawnOne(drawSpecies(idMob, level, { pos.x / blockSize, pos.y / blockSize }), level, pathType, { pos.x, pos.y }, angle, rmin, rmax, idBlocks) ? 1 : 0;
		angle += static_cast<float>((2.0 * M_PI) / nbrSpawns);
	}
	return successfulSpawns;
}

int WildSpawner::drawSpecies(const int drawn, const int level, const ska::Point<int> block) {
	const auto near = shore(block);
	// Under a storm (Levels/storm.miniska) : those it brings, often
	if (m_state.storm().ring() > 0 && m_state.getBattleRules().stormBrings(ska::NumberUtils::random(0, 99)) && !m_state.waterBlock(block.x, block.y)) {
		return m_state.getBattleRules().stormSpecies(level, level >= 30 ? ska::NumberUtils::random(0, 2) : 1);
	}
	// A bait (Levels/field.miniska ; what it does : encounters.miniska baited, baitWeight)
	const auto left = m_state.getSaveGame().getGameVariable("appat_reste");
	const auto baited = left > 0 && m_state.getBattleRules().baited(ska::NumberUtils::random(0, 99));
	const auto bait = baited ? std::optional{ static_cast<chunks::Season>(std::clamp(m_state.getSaveGame().getGameVariable("appat") - 1, 0, 3)) } : std::nullopt;
	if (left > 0) {
		m_state.getSaveGame().setGameVariable("appat_reste", left - 1);
	}
	const auto seasonal = m_state.getBattleRules().seasonal(drawn, bait ? static_cast<int>(*bait) : m_state.season(), ska::NumberUtils::random(0, 9999));
	if (seasonal != drawn) {
		// (A crab with nowhere to come out of gives its turn to the species of the place)
		return m_state.getBattleRules().arrival(seasonal) == "water" && !near ? drawn : seasonal;
	}
	const auto biome = m_state.streamer().biomeAt(block);
	if (biome < 0) {
		return drawn;
	}
	const auto species = cast(block, biome, level, near, bait);
	// (None there : the species of its chunk)
	auto weights = std::vector<int>{};
	for (const auto& entry : species) {
		weights.push_back(entry.second);
	}
	if (bait) {
		for (auto i = std::size_t{ 0 }; i < weights.size(); i++) {
			const auto found = std::find_if(this->species().begin(), this->species().end(), [&](const Species& s) { return s.id == species[i].first; });
			if (found != this->species().end()) {
				weights[i] = m_state.getBattleRules().baitWeight(found->rate, weights[i]);
			}
		}
	}
	const auto index = GetRandom(weights);
	return index < 0 ? drawn : species[static_cast<std::size_t>(index)].first;
}

int WildSpawner::rarest() {
	const auto player = m_state.playerPosition();
	if (!player || !m_state.outdoors()) {
		return 0;
	}
	const auto size = static_cast<float>(m_state.getWorld().getBlockSize());
	const auto block = ska::Point<int>{ static_cast<int>(player->x / size), static_cast<int>(player->y / size) };
	const auto biome = m_state.streamer().biomeAt(block);
	auto best = std::make_pair(0, 0);
	if (biome >= 0) {
		for (const auto& [id, weight] : cast(block, biome, std::max(1, m_state.zoneLevel()), shore(block))) {
			if (best.first == 0 || weight < best.second) {
				best = { id, weight };
			}
		}
	}
	return best.first;
}

void WildSpawner::update() {
	// The wild chromis asked by the scripts (Battle.spawnWild), out of their run
	auto wild = std::move(m_wildToSpawn);
	m_wildToSpawn.clear();
	for (const auto& [monster, level, grade] : wild) {
		spawnWildNow(monster, level, grade);
	}
	// The guardians of the lairs (Battle.guard), out of the run of their script
	auto guards = std::move(m_guardsToPlace);
	m_guardsToPlace.clear();
	for (const auto& guard : guards) {
		const auto grade = GradeFromName(guard.grade);
		// (A lair, an ambush : its land harder as the masterpieces are done elsewhere, WorldState::harderAt)
		const auto harder = m_state.outdoors() ? m_state.harderAt(guard.block.x, guard.block.y) : m_state.harder();
		const auto level = std::min(100, guard.level + harder + m_state.getBattleRules().gradeLevel(guard.grade));
		createWild(guard.monster, level, guard.attitude == "passive" ? 2 : 1, Bearing(guard.attitude, grade, 0, guard.lair), guard.block, std::nullopt);
	}
}
