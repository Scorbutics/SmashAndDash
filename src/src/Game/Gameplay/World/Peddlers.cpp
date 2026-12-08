#include "Game/__internalConfig/LoggerConfig.h"
#include "Peddlers.h"
#include <algorithm>
#include <cmath>
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Game/Gameplay/Control/GridMovementComponent.h"
#include "Game/Gameplay/Control/PlayerControls.h"
#include "Game/Gameplay/CustomEntityManager.h"
#include "Game/Gameplay/World/ChunkOwnedComponent.h"
#include "Generation/Noise.h"
#include "Game/Gameplay/World/WorldState.h"

namespace {
	// How far out of its village it goes (blocks), how many blocks before it stops a moment
	constexpr auto Far = 70;
	constexpr auto Stretch = 9;
	constexpr auto Pause = 2200LL;
	// How long it stays in its village, at the end of its road
	constexpr auto Home = 70000LL;
	constexpr auto Away = 12000LL;
	// How far around the player it exists (blocks), how near it would be seen coming from nowhere
	constexpr auto Reach = 60;
	constexpr auto SightX = 15;
	constexpr auto SightY = 10;
	// The ms of a step, by kind (Levels/peddler.miniska) : the painter, the herbalist (slow), the smith, the boy (he runs)
	constexpr unsigned int Steps[Peddlers::Kinds] = { 260, 360, 250, 170 };

	int KindOf(const std::int64_t seed, const std::pair<int, int> cell, const bool first) {
		// (The first village : a bit of everything)
		return first ? 3 : static_cast<int>(worldgen::H01(cell.first, cell.second, seed + 960) * Peddlers::Kinds) % Peddlers::Kinds;
	}

	int DirectionTo(const worldgen::Block from, const worldgen::Block to) {
		// (0 : down, 1 : right, 2 : up, 3 : left)
		return to.second > from.second ? 0 : (to.first > from.first ? 1 : (to.second < from.second ? 2 : 3));
	}
}

Peddlers::Peddlers(CustomEntityManager& entityManager, WorldState& worldState) :
	m_entityManager(entityManager),
	m_worldState(worldState) {
}

bool Peddlers::prepare(worldgen::Infinite& infinite, const std::int64_t seed, const int i, const int j) {
	if (m_routes.count({ i, j }) != 0) {
		return true;
	}
	// The villages around, then their neighbours, one at each call (about 1 ms) : the road after
	constexpr auto Around = 2 * worldgen::RoadCells;
	constexpr auto Side = 2 * Around + 1;
	auto& warmed = m_warming[{ i, j }];
	if (warmed < Side * Side) {
		infinite.village(i - Around + warmed % Side, j - Around + warmed / Side);
		warmed++;
		return false;
	}
	auto route = Route{};
	const auto* village = infinite.village(i, j);
	const auto& near = infinite.nearest(i, j);
	if (village != nullptr && !near.empty()) {
		const auto* path = infinite.roadPath({ i, j }, near.front());
		if (path != nullptr && !path->empty()) {
			route.blocks = *path;
			if (route.blocks.front() != village->v.center) {
				std::reverse(route.blocks.begin(), route.blocks.end());
			}
			// (Short of the middle of the other village)
			route.blocks.resize(std::min<std::size_t>(route.blocks.size(), Far));
			route.first = village->first;
			route.kind = KindOf(seed, { i, j }, route.first);
			route.next = near.front();
			const auto* next = infinite.village(near.front().first, near.front().second);
			route.nextKind = KindOf(seed, near.front(), next != nullptr && next->first);
		}
	}
	m_warming.erase({ i, j });
	m_routes[{ i, j }] = std::move(route);
	return true;
}

int Peddlers::placeAt(const Route& route, const long long time, const int i, const int j) {
	const auto last = static_cast<long long>(route.blocks.size()) - 1;
	const auto step = static_cast<long long>(Steps[route.kind]);
	const auto walk = last * step + last / Stretch * Pause;
	const auto cycle = Home + walk + Away + walk;
	// (Each village its own hour, and its peddler at home as the game begins)
	auto t = (time + static_cast<long long>(std::abs(i * 37 + j * 61) % 50) * 1000) % cycle;
	const auto along = [&](const long long at) {
		const auto stretch = Stretch * step + Pause;
		return static_cast<int>(std::min(last, at / stretch * Stretch + std::min<long long>(Stretch, at % stretch / step)));
	};
	if (t < Home) {
		return 0;
	}
	t -= Home;
	if (t < walk) {
		return along(t);
	}
	t -= walk;
	if (t < Away) {
		return static_cast<int>(last);
	}
	return static_cast<int>(last) - along(t - Away);
}

std::optional<ska::EntityId> Peddlers::find(const std::string& name) const {
	for (const auto entity : m_entityManager.entities()) {
		if (m_entityManager.hasComponent<ChunkOwnedComponent>(entity) && m_entityManager.getComponent<ChunkOwnedComponent>(entity).name == name) {
			return entity;
		}
	}
	return std::nullopt;
}

void Peddlers::walk(const ska::EntityId entity, Route& route, const int wanted, const unsigned int ellapsedTime) {
	if (!m_entityManager.hasComponent<GridMovementComponent>(entity)) {
		auto created = GridMovementComponent{};
		created.mode = GridMovementComponent::Mode::Path;
		created.stepTime = Steps[route.kind];
		m_entityManager.addComponent<GridMovementComponent>(entity, std::move(created));
	}
	auto& grid = m_entityManager.getComponent<GridMovementComponent>(entity);
	if (grid.stepping) {
		route.late = 0;
		return;
	}
	const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);
	const auto size = static_cast<float>(m_worldState.getWorld().getBlockSize());
	const auto here = worldgen::Block{ static_cast<int>(std::lround(position.x / size)), static_cast<int>(std::lround(position.y / size)) };
	const auto on = [&](const int k) { return k >= 0 && k < static_cast<int>(route.blocks.size()) && route.blocks[static_cast<std::size_t>(k)] == here; };
	for (const auto k : { route.at, route.at + 1, route.at - 1 }) {
		if (on(k)) {
			route.at = k;
			break;
		}
	}
	// Someone talks to it, a menu, a fight : it waits
	grid.path.clear();
	grid.pathIndex = 0;
	if (!m_worldState.playerFree() || route.at == wanted) {
		return;
	}
	const auto next = route.at + (wanted > route.at ? 1 : -1);
	grid.path.push_back(DirectionTo(here, route.blocks[static_cast<std::size_t>(next)]));
	// (A path of one step waits at its end)
	route.late += ellapsedTime;
	if (route.late < 300) {
		grid.wait = 0;
	}
	// Something stands in its way (a chromis asleep, an object) : it steps past it, where the road is free behind (never past the player)
	constexpr auto Patience = 2500u;
	const auto after = next + (wanted > route.at ? 1 : -1);
	const auto player = m_worldState.playerPosition();
	if (route.late < Patience || !player || after < 0 || after >= static_cast<int>(route.blocks.size())) {
		return;
	}
	const auto& step = route.blocks[static_cast<std::size_t>(next)];
	const auto& beyond = route.blocks[static_cast<std::size_t>(after)];
	const auto away = std::abs(player->x / size - static_cast<float>(step.first)) + std::abs(player->y / size - static_cast<float>(step.second));
	if (DirectionTo(here, step) == DirectionTo(step, beyond) && away > 2.5F && m_worldState.freeBlock(beyond.first, beyond.second)) {
		grid.path.clear();
		grid.forcedSteps = 2;
		grid.forcedDirection = DirectionTo(here, step);
		grid.forcedDuration = Steps[route.kind];
		route.late = 0;
		route.at = next;
	}
}

void Peddlers::keep(Route& route, const std::string& name, const int wanted, const int px, const int py, const unsigned int ellapsedTime, const std::function<ska::EntityId(worldgen::Block)>& create) {
	const auto& block = route.blocks[static_cast<std::size_t>(wanted)];
	const auto dx = std::abs(block.first - px), dy = std::abs(block.second - py);
	// (Far away : neither looked for nor there)
	const auto near = [&](const worldgen::Block& b) { return std::abs(b.first - px) <= Reach && std::abs(b.second - py) <= Reach; };
	if (!near(block) && !near(route.blocks[static_cast<std::size_t>(route.at)])) {
		return;
	}
	if (const auto entity = find(name)) {
		walk(*entity, route, wanted, ellapsedTime);
		return;
	}
	// Never seen coming from nowhere
	if (dx > Reach || dy > Reach || (m_settle == 0 && dx <= SightX && dy <= SightY)) {
		return;
	}
	// (The middle of a village can have a well on it : the first free block of the road from there)
	constexpr auto Search = 30;
	for (auto k = wanted; k < std::min(wanted + Search, static_cast<int>(route.blocks.size())); k++) {
		const auto& at = route.blocks[static_cast<std::size_t>(k)];
		if (!m_worldState.freeBlock(at.first, at.second)) {
			continue;
		}
		route.at = k;
		route.late = 0;
		SLOG(ska::LogLevel::Info) << "Road : " << name << " at block (" << at.first << ", " << at.second << "), " << k << " of " << route.blocks.size() << " of its road";
		walk(create(at), route, wanted, ellapsedTime);
		return;
	}
}

void Peddlers::update(worldgen::Infinite* infinite, const std::int64_t seed, const long long time, const unsigned int ellapsedTime) {
	const auto player = m_worldState.playerPosition();
	if (infinite == nullptr || !player) {
		m_settle = SettleTime;
		return;
	}
	if (seed != m_seed) {
		m_routes.clear();
		m_travellers.clear();
		m_warming.clear();
		m_seed = seed;
	}
	const auto size = static_cast<float>(m_worldState.getWorld().getBlockSize());
	const auto px = static_cast<int>(player->x / size), py = static_cast<int>(player->y / size);
	m_settle -= std::min(m_settle, ellapsedTime);
	const auto ci = worldgen::FloorDiv(px, worldgen::VillageCell), cj = worldgen::FloorDiv(py, worldgen::VillageCell);
	for (auto j = cj - 1; j <= cj + 1; j++) {
		for (auto i = ci - 1; i <= ci + 1; i++) {
			if (!prepare(*infinite, seed, i, j)) {
				// (One village at a time)
				return;
			}
			auto& route = m_routes[{ i, j }];
			if (route.blocks.empty()) {
				continue;
			}
			const auto wanted = placeAt(route, time, i, j);
			keep(route, Prefix + std::to_string(i) + "_" + std::to_string(j), wanted, px, py, ellapsedTime, [&](const worldgen::Block at) {
				return m_worldState.addCharacter(-(FirstSprite + route.kind), { at.first, at.second }, Prefix + std::to_string(i) + "_" + std::to_string(j), "Levels/peddler.miniska",
					{ "talk", std::to_string(i), std::to_string(j), std::to_string(route.kind), route.first ? "1" : "0", std::to_string(route.nextKind),
						std::to_string(route.next.first - i), std::to_string(route.next.second - j) });
			});
			// Its traveller (one village in two) : the same road, half a day apart, at the pace of a walker
			if (worldgen::H01(i, j, seed + 961) < 0.5) {
				auto& traveller = m_travellers[{ i, j }];
				if (traveller.blocks.empty()) {
					traveller = route;
					traveller.kind = 2;
					traveller.at = 0;
					traveller.late = 0;
				}
				const auto name = TravellerPrefix + std::to_string(i) + "_" + std::to_string(j);
				const auto roll = static_cast<int>(worldgen::H01(i, j, seed + 962) * 1000.);
				keep(traveller, name, placeAt(traveller, time + 40000, i, j), px, py, ellapsedTime, [&](const worldgen::Block at) {
					return m_worldState.addCharacter(-(1 + roll % 7), { at.first, at.second }, name, "Levels/people.miniska",
						{ "talk", "2", std::to_string(at.first), std::to_string(at.second), std::to_string(roll), "", "", name });
				});
			}
		}
	}
}
