#include "Game/__internalConfig/LoggerConfig.h"
#include "Walker.h"
#include "Game/Gameplay/Mobs/System/TrapSystem.h"
#include <algorithm>
#include <cmath>
#include <set>
#include "Core/Dev/DevConsole.h"
#include <chipmunk/chipmunk.h>
#include <map>
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "World/TileWorld.h"
#include "Core/ECS/Basics/Script/ScriptTriggerType.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Physic/Space.h"
#include "../Control/GridMovementComponent.h"
#include "../CustomEntityManager.h"
#include "../Data/Team.h"
#include "../Mobs/WildCreatureComponent.h"
#include "../World/ChunkOwnedComponent.h"
#include "../World/WorldState.h"
#include "../../Script/ScriptConstants.h"
#include "../World/Sizes.h"

namespace {
	constexpr auto Block = units::BlockPixels;
	// Down, right, up, left
	constexpr int DX[4] = { 0, 1, 0, -1 }, DY[4] = { 1, 0, -1, 0 };
	constexpr auto Near = 5;
	// No way : the wild chromis may open it (a room that closes, one in a doorway)
	constexpr auto Patience = 60000U;
	constexpr auto Limit = 400000U;

}

std::optional<ska::EntityId> Walker::trainer() const {
	const auto* entity = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	return entity == nullptr || !m_entityManager.hasComponent<ska::PositionComponent>(*entity) ? std::nullopt : std::optional<ska::EntityId>{ *entity };
}

ska::Point<int> Walker::here() const {
	const auto& position = m_entityManager.getComponent<ska::PositionComponent>(*trainer());
	return { static_cast<int>(std::lround(static_cast<float>(position.x) / Block)), static_cast<int>(std::lround(static_cast<float>(position.y) / Block)) };
}

void Walker::begin(const Order order, const ska::Point<int> block, const int side) {
	m_order = order;
	m_step = order == Order::Settle ? Step::Quiet : Step::Walk;
	m_block = block;
	m_side = side;
	m_map = m_worldState.getMapName();
	m_outdoors = m_worldState.outdoors();
	m_answer.clear();
	m_path.clear();
	m_quiet = m_stuck = m_noWay = m_time = m_stepTime = 0;
	m_replans = 0;
}

void Walker::to(const ska::Point<int> block) { begin(Order::To, block, -1); }
void Walker::use(const ska::Point<int> block, const int side) { begin(Order::Use, block, side); }
void Walker::settle() { begin(Order::Settle, {}, -1); }

std::string Walker::way(const ska::Point<int> block) {
	if (busy() || !trainer()) {
		return "no way : " + std::string(busy() ? "an order is going on" : "no trainer");
	}
	m_order = Order::To;
	m_block = block;
	m_side = -1;
	const auto found = plan();
	const auto blocks = m_path.size();
	m_order = Order::None;
	m_path.clear();
	m_next = 0;
	return found ? "way " + std::to_string(blocks) : "no way";
}

void Walker::end(std::string answer) {
	steer(0, 0);
	m_answer = std::move(answer);
	m_order = Order::None;
}

void Walker::steer(const int dx, const int dy) {
	if (const auto entity = trainer(); entity && m_entityManager.hasComponent<GridMovementComponent>(*entity)) {
		m_entityManager.getComponent<GridMovementComponent>(*entity).autopilot = { dx, dy };
	}
}

// The fights, the messages, the fades : true when the player plays
bool Walker::calm(const unsigned int elapsed) {
	m_key = m_key > elapsed ? m_key - elapsed : 0;
	const auto fighting = m_worldState.battleStage() != nullptr;
	const auto waits = m_worldState.dialogOpen() ? "a message" : m_worldState.prompt().active ? "a choice" : fighting ? "a fight" : m_worldState.getFade().running() ? "a fade" : "";
	if (waits != m_waits) {
		m_waits = waits;
		if (!m_waits.empty()) {
			SLOG(ska::LogLevel::Info) << "Walker : waits for " << m_waits;
		}
	}
	if (m_worldState.dialogOpen() || m_worldState.prompt().active) {
		if (m_key == 0) {
			ska::DevConsole::get().press("Return", 1);
			m_key = 420;
		}
		m_quiet = 0;
		return false;
	}
	if (fighting || m_worldState.getFade().running()) {
		m_quiet = 0;
		return false;
	}
	if (m_care) {
		const auto team = Team{ m_worldState.getSaveGame().getPathName() };
		if (m_quiet == 0) {
			for (auto i = 0; i < team.size(); i++) {
				HealTeamMember(m_worldState.getSaveGame().getPathName(), i, 9999, m_worldState.getBattleRules());
			}
		}
	}
	m_quiet += elapsed;
	return true;
}

std::string Walker::inTheWay(const ska::Point<int> block) const {
	for (const auto entity : m_entityManager.entities()) {
		if (!m_entityManager.hasComponent<ChunkOwnedComponent>(entity) || !m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			continue;
		}
		const auto& position = m_entityManager.getComponent<ska::PositionComponent>(entity);
		if (std::lround(static_cast<float>(position.x) / Block) == block.x && std::lround(static_cast<float>(position.y) / Block) == block.y) {
			return m_entityManager.getComponent<ChunkOwnedComponent>(entity).name;
		}
	}
	return "";
}

bool Walker::plan() {
	const auto me = *trainer();
	if (!m_entityManager.hasComponent<ska::cp::HitboxComponent>(me)) {
		return false;
	}
	auto& space = m_worldState.getSpace();
	const auto& position = m_entityManager.getComponent<ska::PositionComponent>(me);
	const auto shape = space.shapeBox(m_entityManager.getComponent<ska::cp::HitboxComponent>(me).shapeIndex);
	const auto left = shape.l - static_cast<double>(position.x), top = shape.b - static_cast<double>(position.y);
	const auto width = shape.r - shape.l, height = shape.t - shape.b;
	auto bodies = std::vector<cpBB>{};
	for (const auto entity : m_entityManager.entities()) {
		// (The wild chromis are met, not walked around)
		if (entity != me && m_entityManager.hasComponent<ska::cp::HitboxComponent>(entity) && !m_entityManager.hasComponent<WildCreatureComponent>(entity)) {
			bodies.push_back(space.shapeBox(m_entityManager.getComponent<ska::cp::HitboxComponent>(entity).shapeIndex));
		}
	}
	// (In a dungeon, what is anchored is its whole block)
	for (const auto entity : m_entityManager.entities()) {
		if (m_worldState.dungeon() && m_entityManager.hasComponent<ChunkOwnedComponent>(entity) && m_entityManager.getComponent<ChunkOwnedComponent>(entity).anchored && m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			const auto& p = m_entityManager.getComponent<ska::PositionComponent>(entity);
			const auto x = std::round(static_cast<double>(p.x) / Block) * Block, y = std::round(static_cast<double>(p.y) / Block) * Block;
			bodies.push_back(cpBBNew(x + 5., y + 3., x + 43., y + 47.));
		}
	}
	// (A pit nobody sees : it knows them)
	for (const auto entity : m_entityManager.entities()) {
		if (m_entityManager.hasComponent<TrapComponent>(entity) && m_entityManager.getComponent<TrapComponent>(entity).hidden) {
			const auto& at = m_entityManager.getComponent<TrapComponent>(entity).from;
			bodies.push_back(cpBBNew(at.x * Block + 18., at.y * Block + 22., at.x * Block + 30., at.y * Block + 40.));
		}
	}
	// (A line of traps is crossed, not walked along)
	auto lines = std::vector<TrapComponent>{};
	for (const auto entity : m_entityManager.entities()) {
		if (m_entityManager.hasComponent<TrapComponent>(entity) && !m_entityManager.getComponent<TrapComponent>(entity).hidden) {
			lines.push_back(m_entityManager.getComponent<TrapComponent>(entity));
		}
	}
	const auto trapped = [&lines](const ska::Point<int> b) { return std::any_of(lines.begin(), lines.end(), [&b](const TrapComponent& t) { return t.covers(b); }); };
	auto from = here();
	const auto free = [&](const ska::Point<int> b) {
		if (b == from) {
			return true;
		}
		const auto goal = m_order == Order::To && b == m_block;
		if (b.x < 0 || b.y < 0 || m_worldState.waterBlock(b.x, b.y)) {
			return false;
		}
		constexpr auto Inset = 2.;
		const auto box = cpBBNew(b.x * Block + left + Inset, b.y * Block + top + Inset, b.x * Block + left + width - Inset, b.y * Block + top + height - Inset);
		if (space.staticShapeIn(box) || std::any_of(bodies.begin(), bodies.end(), [&box](const cpBB& other) { return cpBBIntersects(box, other); })) {
			return false;
		}
		// (The stairs, the doors : only to go through them)
		if (!goal) {
			const auto at = ska::Point<int>{ b.x * Block, b.y * Block };
			for (const auto& script : m_worldState.getWorld().getScripts(at, at, ska::ScriptTriggerType::MOVE_IN, nullptr)) {
				if (script.name.find("teleport") != std::string::npos) {
					return false;
				}
			}
		}
		return true;
	};
	// From a block to the next : nothing thin between them (the rim of a cliff, on their edge)
	const auto open = [&](const ska::Point<int> a, const ska::Point<int> b) {
		constexpr auto Inset = 6.;
		const auto x = std::min(a.x, b.x) * Block, y = std::min(a.y, b.y) * Block;
		const auto w = std::abs(a.x - b.x) * Block, h = std::abs(a.y - b.y) * Block;
		return m_worldState.dungeon() || a == from || !space.staticShapeIn(cpBBNew(x + left + Inset, y + top + Inset, x + w + left + width - Inset, y + h + top + height - Inset));
	};
	// (Held low or high in a doorway, its nearest block can be the wall : the free one it stands on)
	{
		const auto start = from;
		auto best = 1e9;
		from = { -1, -1 };
		auto chosen = start;
		for (const auto& [ox, oy] : { std::pair{ 0, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 }, std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 1, 1 }, std::pair{ -1, 1 }, std::pair{ 1, -1 }, std::pair{ -1, -1 } }) {
			const auto b = ska::Point<int>{ start.x + ox, start.y + oy };
			const auto far = std::hypot(static_cast<double>(b.x * Block - position.x), static_cast<double>(b.y * Block - position.y));
			// (Straight to it, nothing between)
			constexpr auto Thin = 6.;
			const auto tx = b.x * Block + left, ty = b.y * Block + top;
			const auto sweep = cpBBNew(std::min(shape.l, tx) + Thin, std::min(shape.b, ty) + Thin, std::max(shape.r, tx + width) - Thin, std::max(shape.t, ty + height) - Thin);
			const auto crossed = space.staticShapeIn(sweep) || std::any_of(bodies.begin(), bodies.end(), [&sweep](const cpBB& other) { return cpBBIntersects(sweep, other); });
			if (far < best && far < Block * 1.2 && free(b) && !crossed) {
				best = far;
				chosen = b;
			}
		}
		from = chosen;
	}
	auto leaning = false;
	auto away = std::pair<double, double>{};
	for (const auto& body : bodies) {
		const auto cx = (body.l + body.r) / 2., cy = (body.b + body.t) / 2.;
		if (static_cast<int>(cx) / Block == from.x && static_cast<int>(cy) / Block == from.y) {
			leaning = true;
			away = { (shape.l + shape.r) / 2. - cx, (shape.b + shape.t) / 2. - cy };
			// (Along its greatest side only)
			(std::abs(away.first) > std::abs(away.second) ? away.second : away.first) = 0.;
		}
	}
	const auto arrived = [&](const ska::Point<int> b) {
		if (m_order == Order::To) {
			return b == m_block;
		}
		for (auto side = 0; side < 4; side++) {
			if ((m_side < 0 || m_side == side) && b.x == m_block.x + DX[side] && b.y == m_block.y + DY[side]) {
				return true;
			}
		}
		return false;
	};
	constexpr auto Reach = 90;
	auto before = std::map<std::pair<int, int>, ska::Point<int>>{ { { from.x, from.y }, from } };
	auto queue = std::vector<ska::Point<int>>{ from };
	for (auto i = std::size_t{ 0 }; i < queue.size(); i++) {
		const auto at = queue[i];
		if (arrived(at)) {
			m_path.clear();
			for (auto b = at; !(b == from); b = before.at({ b.x, b.y })) {
				m_path.insert(m_path.begin(), b);
			}
			m_path.insert(m_path.begin(), from);
			// (The block it stands on counts when it is the only one)
			m_next = m_path.size() > 1 ? 1 : 0;
			m_setOff.reset();
			m_stuck = 0;
			m_best = 1e9F;
			if (m_order == Order::Use) {
				for (auto side = 0; side < 4; side++) {
					if (at.x == m_block.x + DX[side] && at.y == m_block.y + DY[side]) {
						m_facing = (side + 2) % 4;
					}
				}
			}
			return true;
		}
		for (auto d = 0; d < 4; d++) {
			const auto n = ska::Point<int>{ at.x + DX[d], at.y + DY[d] };
			// (Against a body, its block can be the one it is on : only away from it)
			if (at == from && leaning && (DX[d] != 0 ? static_cast<double>(DX[d]) * away.first : static_cast<double>(DY[d]) * away.second) <= 0.) {
				continue;
			}
			if (std::abs(n.x - from.x) <= Reach && std::abs(n.y - from.y) <= Reach && before.count({ n.x, n.y }) == 0 && free(n) && open(at, n) && !(at == from ? false : trapped(at) && trapped(n))) {
				before[{ n.x, n.y }] = at;
				queue.push_back(n);
			}
		}
	}
	return false;
}

void Walker::walk(const unsigned int elapsed) {
	const auto& position = m_entityManager.getComponent<ska::PositionComponent>(*trainer());
	const auto target = m_path[m_next];
	const auto ex = static_cast<float>(target.x * Block) - static_cast<float>(position.x), ey = static_cast<float>(target.y * Block) - static_cast<float>(position.y);
	const auto last = m_next + 1 == m_path.size();
	if (std::abs(ex) <= Near && std::abs(ey) <= Near) {
		m_setOff.reset();
		m_next++;
		m_stuck = 0;
		m_best = 1e9F;
		m_replans = 0;
		if (last) {
			steer(0, 0);
			m_stepTime = 0;
			if (m_order == Order::To) {
				end("arrived");
			} else {
				m_step = Step::Face;
			}
		}
		return;
	}
	// A trap there, now or before it has crossed : it waits (on it already : it goes on)
	constexpr auto Crossing = 900U;
	const auto on = here();
	// (Once it has set off it goes on : stopped half way, it would stand in its reach)
	if (!(on == target) && !(m_setOff && *m_setOff == target) && TrapSystem::dangerous(m_entityManager, target, Crossing) && !TrapSystem::dangerous(m_entityManager, on, 300U)) {
		steer(0, 0);
		m_stuck = 0;
		return;
	}
	m_setOff = target;
	// Across first (in the middle of its way : it slides along nothing), then along it
	const auto previous = m_next > 0 ? m_path[m_next - 1] : target;
	const auto horizontal = previous.x != target.x;
	auto dx = std::abs(ex) > Near ? (ex > 0.F ? 1 : -1) : 0;
	auto dy = std::abs(ey) > Near ? (ey > 0.F ? 1 : -1) : 0;
	if (dx != 0 && dy != 0) {
		(horizontal ? dx : dy) = 0;
	}
	steer(dx, dy);
	const auto distance = std::abs(ex) + std::abs(ey);
	if (distance < m_best - 1.F) {
		m_best = distance;
		m_stuck = 0;
	} else {
		m_stuck += elapsed;
	}
	// (On the last block, held a little off its middle : near enough)
	if (m_stuck > 250 && last && std::abs(ex) < Block * 0.45F && std::abs(ey) < Block * 0.45F) {
		m_next++;
		steer(0, 0);
		m_stepTime = 0;
		if (m_order == Order::To) {
			end("arrived");
		} else {
			m_step = Step::Face;
		}
		return;
	}
	if (m_stuck > 700) {
		if (++m_replans > 4) {
			const auto who = inTheWay(target);
			end("no way : blocked at " + std::to_string(here().x) + " " + std::to_string(here().y) + " going to " + std::to_string(target.x) + " " + std::to_string(target.y) + (who.empty() ? "" : " by " + who));
			return;
		}
		m_path.clear();
	}
}

void Walker::update(const unsigned int elapsed) {
	if (m_order == Order::None || !trainer()) {
		return;
	}
	m_time += elapsed;
	if (m_time > Limit) {
		end("no way : too long");
		return;
	}
	const auto playing = calm(elapsed);
	if (!playing) {
		steer(0, 0);
		return;
	}
	// (Outdoors the chunks are one map)
	if (m_order != Order::Settle && m_worldState.getMapName() != m_map && !(m_outdoors && m_worldState.outdoors())) {
		if (m_quiet > 250) {
			end("map " + m_worldState.getMapName());
		}
		return;
	}
	switch (m_step) {
	case Step::Walk:
		if (m_path.empty() || m_next >= m_path.size()) {
			// (No way : it looks again from time to time, a flood of the place is slow)
			constexpr auto Again = 400U;
			const auto look = m_noWay % Again < elapsed || m_noWay == 0;
			if (!look || !plan()) {
				steer(0, 0);
				m_noWay += elapsed;
				if (m_noWay > Patience) {
					const auto who = inTheWay(m_block);
					end("no way : from " + std::to_string(here().x) + " " + std::to_string(here().y) + " to " + std::to_string(m_block.x) + " " + std::to_string(m_block.y) + (m_order == Order::To && !who.empty() ? " : " + who + " stands there" : ""));
				}
				return;
			}
			m_noWay = 0;
		}
		walk(elapsed);
		break;
	case Step::Face:
		// Against it
		steer(DX[m_facing], DY[m_facing]);
		m_stepTime += elapsed;
		if (m_stepTime >= 160) {
			steer(0, 0);
			if (m_stepTime >= 220) {
				ska::DevConsole::get().press("Return", 1);
				m_key = 420;
				m_step = Step::Press;
				m_stepTime = 0;
				m_quiet = 0;
			}
		}
		break;
	case Step::Press:
		m_stepTime += elapsed;
		if (m_quiet >= 350 && m_stepTime >= 350) {
			end("done");
		}
		break;
	case Step::Quiet:
		if (m_quiet >= 350) {
			end("quiet");
		}
		break;
	}
}
