#include <fstream>
#include <algorithm>
#include <cmath>
#include <sstream>
#include "Game/__internalConfig/LoggerConfig.h"
#include "ChunkEntities.h"
#include "../Data/SavePaths.h"
#include "Scripting/ScriptVM.h"
#include "Peddlers.h"
#include "Storm.h"
#include "ChunkOwnedComponent.h"
#include "WorldState.h"
#include "Chunks/DespawnRules.h"
#include "../CustomEntityManager.h"
#include "../Control/GridMovementComponent.h"
#include "../Mobs/ArrivalComponent.h"
#include "../Mobs/WildCreatureComponent.h"
#include "../Fight/FightComponent.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Script/ScriptSleepComponent.h"
#include "WildSpawner.h"
#include "Base/IO/Assets.h"
#include "Dungeon/Catalog.h"

namespace {
	// A puzzle's room (Levels/puzzles/play/<name>.miniska) that digs pits (Data/Dungeons/puzzles/<name>.ini : read once)
	bool PuzzleDigs(const std::string& script) {
		static const auto puzzles = dungeon::LoadPuzzles("./Data/Dungeons");
		const auto prefix = std::string{ "Levels/puzzles/play/" };
		const auto suffix = std::string{ ".miniska" };
		if (script.size() <= prefix.size() + suffix.size() || script.compare(0, prefix.size(), prefix) != 0) {
			return false;
		}
		const auto found = puzzles.find(script.substr(prefix.size(), script.size() - prefix.size() - suffix.size()));
		return found != puzzles.end() && found->second.pits;
	}
}

namespace {
	constexpr auto FileName = "/Chunks.txt";

	// The scripts whose events of the loading run at each load of their chunk, its characters kept or not (Data/World/again.txt, merged :
	// a pack adds its own ; the script skips what is there, or sets it right : the kiln of an Etude moved onto its crest)
	bool Again(const std::string& script) {
		static const auto scripts = [] {
			auto all = std::vector<std::string>{};
			auto in = ska::Assets::stream("./Data/World/again.txt");
			for (auto line = std::string{}; std::getline(in, line);) {
				line.erase(0, line.find_first_not_of(" \t\r"));
				line.erase(line.find_last_not_of(" \t\r") + 1);
				if (!line.empty() && line[0] != '#') {
					all.push_back(line);
				}
			}
			return all;
		}();
		return std::find(scripts.begin(), scripts.end(), script) != scripts.end();
	}
}

ChunkEntities::ChunkEntities(CustomEntityManager& entityManager, WorldState& worldState) :
	m_entityManager(entityManager),
	m_worldState(worldState) {
}

void ChunkEntities::load(const std::string& saveFolder) {
	auto file = ska::Assets::stream(saveFolder + FileName);
	m_store = chunks::EntityStore{};
	if (file) {
		m_store.read(file);
	}
}

void ChunkEntities::save(const std::string& saveFolder, const std::vector<std::pair<std::string, ska::Rectangle>>& loaded, const std::vector<std::string>& unmade) const {
	auto store = m_store;
	for (const auto& [name, blocks] : loaded) {
		store.chunks[name] = record(capture(blocks));
	}
	for (const auto& name : unmade) {
		store.chunks.erase(name);
	}
	auto file = std::ofstream{ saveFolder + FileName, std::ios::trunc };
	store.write(file);
}

std::vector<std::pair<ska::EntityId, chunks::EntityRecord>> ChunkEntities::capture(const ska::Rectangle& blocks) const {
	auto result = std::vector<std::pair<ska::EntityId, chunks::EntityRecord>>{};
	const auto blockSize = static_cast<float>(m_worldState.getWorld().getBlockSize());
	// The block of a position of an entity (the corner of its block), when it is in the chunk
	const auto place = [&](float x, float y, chunks::EntityRecord& e) {
		const auto bx = static_cast<int>(std::floor((x + blockSize / 2.F) / blockSize));
		const auto by = static_cast<int>(std::floor((y + blockSize / 2.F) / blockSize));
		e.x = bx - blocks.x;
		e.y = by - blocks.y;
		return e.x >= 0 && e.y >= 0 && e.x < blocks.w && e.y < blocks.h;
	};
	// By id : the same order every time
	auto entities = std::vector<ska::EntityId>{ m_entityManager.entities().begin(), m_entityManager.entities().end() };
	std::sort(entities.begin(), entities.end());
	for (const auto entity : entities) {
		auto e = chunks::EntityRecord{};
		if (m_entityManager.hasComponent<ArrivalComponent>(entity)) {
			// On its way : it is there once back (one flying away is gone)
			const auto& arrival = m_entityManager.getComponent<ArrivalComponent>(entity);
			if (!place(arrival.to.x, arrival.to.y, e)) {
				continue;
			}
			if (arrival.kind != ArrivalComponent::Kind::TakeOff) {
				e.monster = arrival.monster;
				e.level = arrival.level;
				e.attitude = arrival.attitude;
				e.pathType = arrival.pathType;
				e.stay = arrival.stay.value_or(-1);
			}
			result.emplace_back(entity, std::move(e));
			continue;
		}
		if (!m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			continue;
		}
		const auto wild = m_entityManager.hasComponent<WildCreatureComponent>(entity) && m_entityManager.hasComponent<FightComponent>(entity);
		const auto character = m_entityManager.hasComponent<ChunkOwnedComponent>(entity);
		if (!wild && !character) {
			continue;
		}
		const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);
		if (!place(static_cast<float>(position.x), static_cast<float>(position.y), e)) {
			continue;
		}
		if (m_entityManager.hasComponent<ska::AnimationComponent>(entity)) {
			e.facing = static_cast<int>(m_entityManager.getComponent<ska::AnimationComponent>(entity).state);
		}
		if (wild) {
			const auto& fight = m_entityManager.getComponent<FightComponent>(entity);
			const auto& component = m_entityManager.getComponent<WildCreatureComponent>(entity);
			e.monster = static_cast<int>(fight.opponentScriptId);
			e.level = static_cast<int>(fight.level);
			e.attitude = Bearing(AttitudeName(component.attitude), component.grade, component.pack, component.lair);
			e.pathType = m_entityManager.hasComponent<GridMovementComponent>(entity) ? 1 : 0;
			e.stay = component.stay.value_or(-1);
			e.calm = component.calm;
		} else {
			const auto& owned = m_entityManager.getComponent<ChunkOwnedComponent>(entity);
			e.kind = chunks::EntityRecord::Kind::Character;
			e.sprite = owned.sprite;
			e.name = owned.name;
			e.script = owned.script;
			e.arguments = owned.arguments;
			e.anchored = owned.anchored;
			e.animatedWhenStill = owned.animatedWhenStill;
			e.layer = static_cast<int>(position.layer);
			if (m_entityManager.hasComponent<GridMovementComponent>(entity)) {
				const auto& grid = m_entityManager.getComponent<GridMovementComponent>(entity);
				e.movement = grid.mode == GridMovementComponent::Mode::Wander ? "wander" : (grid.mode == GridMovementComponent::Mode::Path ? "path" : "");
				e.path = grid.path;
			}
		}
		result.emplace_back(entity, std::move(e));
	}
	return result;
}

chunks::ChunkRecord ChunkEntities::record(const std::vector<std::pair<ska::EntityId, chunks::EntityRecord>>& entities) const {
	auto result = chunks::ChunkRecord{};
	result.left = m_store.time;
	auto wilds = 0;
	for (const auto& [entity, e] : entities) {
		if (e.kind == chunks::EntityRecord::Kind::Wild) {
			// (A drawing flying away has no chromis)
			// (A guardian of a lair : always kept)
			const auto guardian = SplitBearing(e.attitude).grade >= Grade::Champion;
			// (Those of a storm : World/Storm)
			if (Storm::Mine(SplitBearing(e.attitude).pack)) {
				continue;
			}
			if (e.monster == 0 || (!guardian && ++wilds > chunks::ChunkCap)) {
				continue;
			}
		}
		// (A peddler is where the time says : Peddlers)
		if (e.name.rfind(Peddlers::Prefix, 0) == 0 || e.name.rfind(Peddlers::TravellerPrefix, 0) == 0) {
			continue;
		}
		result.entities.push_back(e);
	}
	return result;
}

void ChunkEntities::leave(const std::string& name, const ska::Rectangle& blocks) {
	const auto entities = capture(blocks);
	m_store.chunks[name] = record(entities);
	for (const auto& [entity, e] : entities) {
		m_worldState.removeCharacter(entity);
	}
	if (!entities.empty()) {
		SLOG_STATIC(ska::LogLevel::Info, ChunkEntities) << "Chunk " << name << " : " << m_store.chunks[name].entities.size() << " entities kept";
	}
}

void ChunkEntities::arrive(const std::string& name, const ska::Rectangle& blocks) {
	const auto found = m_store.chunks.find(name);
	if (found == m_store.chunks.end()) {
		// The first time : its loading events make its entities. Known from now on
		m_store.chunks[name].left = m_store.time;
		return;
	}
	const auto forgotten = chunks::Forgotten(m_store.time, found->second.left);
	// The entities are on the map now, the record stays (the chunk is known)
	auto entities = std::move(found->second.entities);
	found->second.entities.clear();
	auto restored = 0;
	for (const auto& e : entities) {
		// (a guardian of a lair waits in its lair)
		if (e.kind == chunks::EntityRecord::Kind::Wild && forgotten && SplitBearing(e.attitude).grade < Grade::Champion) {
			continue;
		}
		// (Its water dried or froze meanwhile)
		if (e.kind == chunks::EntityRecord::Kind::Wild && m_worldState.outdoors() && SplitBearing(e.attitude).grade < Grade::Champion && WorldState::waterOnly(e.monster)
			&& !m_worldState.waterBlock(blocks.x + e.x, blocks.y + e.y)) {
			continue;
		}
		restore(e, { blocks.x + e.x, blocks.y + e.y });
		restored++;
	}
	placeTraps(name);
	if (!entities.empty()) {
		SLOG_STATIC(ska::LogLevel::Info, ChunkEntities) << "Chunk " << name << " : " << restored << " of " << entities.size() << " entities back";
	}
}

// The traps of a floor (the pits of a puzzle, its slabs) are drawings, not kept with its entities : placed again each time
void ChunkEntities::placeTraps(const std::string& name) {
	auto events = ska::Assets::stream(MapDirectory(name) + "/" + name + "E.txt");
	for (auto line = std::string{}; std::getline(events, line);) {
		// "x y trigger script, arguments" : those of the loading (0)
		auto in = std::istringstream{ line };
		auto x = 0, y = 0, trigger = -1;
		auto call = std::string{};
		if (!(in >> x >> y >> trigger) || trigger != 0 || !std::getline(in >> std::ws, call)) {
			continue;
		}
		auto parts = std::vector<std::string>{};
		for (auto at = std::size_t{ 0 }; at <= call.size();) {
			const auto end = std::min(call.find(", ", at), call.size());
			parts.push_back(call.substr(at, end - at));
			at = end + 2;
		}
		const auto script = parts.front();
		// (A Croquis : its gaps, its bridges as they are, Levels/croquis_room.miniska)
		const auto traps = script == "Levels/trap.miniska" || script == "Levels/croquis_room.miniska";
		// (A puzzle that digs pits : the flash, the charge, Data/Dungeons/puzzles pits ; in a world written before, Levels/puzzle.miniska 7 and 9)
		const auto pits = (script == "Levels/puzzle.miniska" && parts.size() > 2 && parts[1] == "room" && (parts[2] == "7" || parts[2] == "9"))
			|| (parts.size() > 1 && parts[1] == "room" && PuzzleDigs(script));
		// (The bottom of the frozen lake : its master asleep there, back after it flew away, Levels/lake.miniska)
		const auto lake = script == "Levels/lake.miniska" && parts.size() > 1 && parts[1] == "goal";
		// (A lair : its guardian, there until it is beaten, Levels/lair.miniska)
		const auto lair = script == "Levels/lair.miniska";
		// (What lies on the ground : a material grows again, Levels/item.miniska)
		const auto item = script == "Levels/item.miniska";
		// (A blank hole : its heart, there until it is beaten, Levels/hole.miniska)
		const auto hole = script == "Levels/hole.miniska";
		// (A room of the haunted cave : its ghosts are kept with it, the game that plays them is not : started again, Levels/cave_room.miniska)
		const auto haunted = script == "Levels/cave_room.miniska";
		// (The locks of the abilities : the rare chromis whose home they are, back from time to time, Levels/bramble.miniska, Levels/boulder.miniska)
		const auto home = script == "Levels/bramble.miniska" || script == "Levels/boulder.miniska" || script == "Levels/peak.miniska" || script == "Levels/glide.miniska"
			|| script == "Levels/burrow.miniska" || script == "Levels/spirit.miniska";
		if (traps || pits || lake || lair || item || hole || haunted || home || Again(script)) {
			parts.erase(parts.begin());
			auto context = ska::scripting::ScriptContext{};
			context.name = "./" + script;
			m_worldState.getScripts().start(context.name, parts, context);
		}
	}
}

void ChunkEntities::restore(const chunks::EntityRecord& e, ska::Point<int> block) {
	if (e.kind == chunks::EntityRecord::Kind::Wild) {
		// (A species no pack played has : left out, WildSpawner::Known)
		if (!WildSpawner::Known(e.monster)) {
			return;
		}
		// (a swimmer back in its water : it stays there, as a chromis on land stays on land)
		if (!m_worldState.freeBlock(block.x, block.y, m_worldState.waterBlock(block.x, block.y)) && !m_worldState.waterBlock(block.x, block.y)) {
			const auto blockSize = static_cast<int>(m_worldState.getWorld().getBlockSize());
			const auto target = m_worldState.getWorld().getCollisionProfile().placeOnNearestPracticableBlock(1,
				ska::Rectangle{ block.x * blockSize, block.y * blockSize, blockSize, blockSize }, 2);
			block = { target.x / blockSize, target.y / blockSize };
		}
		const auto wild = m_worldState.wildlife().createWild(e.monster, e.level, e.pathType, e.attitude, block,
			e.stay < 0 ? std::nullopt : std::optional<int>{ e.stay });
		m_entityManager.getComponent<WildCreatureComponent>(wild).calm = e.calm;
		m_entityManager.getComponent<ska::AnimationComponent>(wild).state = e.facing;
		return;
	}
	const auto character = m_worldState.addCharacter(e.sprite, block, e.name, e.script, e.arguments);
	m_entityManager.getComponent<ska::AnimationComponent>(character).state = e.facing;
	m_entityManager.getComponent<ska::PositionComponent>(character).layer = static_cast<std::size_t>(std::max(0, e.layer));
	m_entityManager.getComponent<ChunkOwnedComponent>(character).animatedWhenStill = e.animatedWhenStill;
	m_entityManager.getComponent<ska::AnimationComponent>(character).animatedWhenStill = e.animatedWhenStill;
	if (e.anchored) {
		m_worldState.anchor(character);
	}
	if (!e.movement.empty()) {
		auto grid = GridMovementComponent{};
		grid.mode = e.movement == "path" ? GridMovementComponent::Mode::Path : GridMovementComponent::Mode::Wander;
		grid.path = e.path;
		grid.wait = 1000;
		grid.facing = e.facing;
		if (grid.mode != GridMovementComponent::Mode::Path || !grid.path.empty()) {
			m_entityManager.addComponent<GridMovementComponent>(character, std::move(grid));
		}
	}
}

void ChunkEntities::restoreFrom(const std::string& saveFolder, const std::vector<std::pair<std::string, ska::Rectangle>>& loaded) {
	for (const auto& [name, blocks] : loaded) {
		leave(name, blocks);
	}
	auto now = std::move(m_store);
	load(saveFolder);
	for (const auto& [name, blocks] : loaded) {
		if (m_store.chunks.count(name) == 0) {
			m_store.chunks[name] = now.chunks[name];
		}
		arrive(name, blocks);
	}
	SLOG_STATIC(ska::LogLevel::Info, ChunkEntities) << "Chunks : " << loaded.size() << " loaded, their entities as recorded";
}

void ChunkEntities::forget(const std::string& prefix) {
	for (auto it = m_store.chunks.begin(); it != m_store.chunks.end();) {
		it = it->first.rfind(prefix, 0) == 0 ? m_store.chunks.erase(it) : std::next(it);
	}
}
