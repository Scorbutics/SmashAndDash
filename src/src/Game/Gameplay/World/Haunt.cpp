#include "Game/__internalConfig/LoggerConfig.h"
#include "Haunt.h"
#include <cmath>
#include "Game/Gameplay/World/WorldState.h"
#include "Game/Gameplay/Control/GridMovementComponent.h"
#include "Game/Gameplay/Mobs/System/TrapSystem.h"
#include "Game/Gameplay/CustomEntityManager.h"
#include "Game/Graphic/CharsetSheet.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Graphic/GraphicComponent.h"
#include "Scripting/ScriptVM.h"
#include "Sizes.h"

namespace {
	// The 4 directions of the characters (0 down, 1 right, 2 up, 3 left) as a step
	ghosts::Block Of(const int direction) {
		switch (direction % 4) {
		case 0: return { 0, 1 };
		case 1: return { 1, 0 };
		case 2: return { 0, -1 };
		default: return { -1, 0 };
		}
	}
	int DirectionOf(const ghosts::Block& d) {
		return d.y > 0 ? 0 : d.x > 0 ? 1 : d.y < 0 ? 2 : 3;
	}
}

std::string Haunt::name(const std::size_t k) const {
	return "fantome_" + std::to_string(k);
}

ghosts::Block Haunt::trainer() const {
	const auto player = m_worldState.playerPosition();
	if (!player) {
		return m_state.trainer;
	}
	// (Where its feet are, in the room)
	return { static_cast<int>(std::floor((player->x + 24.F) / units::BlockLength)) - m_x0, static_cast<int>(std::floor((player->y + 36.F) / units::BlockLength)) - m_y0 };
}

ghosts::Block Haunt::facing() const {
	const auto* id = m_worldState.getEntityLocator().getEntityId("trainer");
	auto& entities = m_worldState.entities();
	if (id == nullptr || !entities.hasComponent<GridMovementComponent>(*id)) {
		return m_state.facing;
	}
	const auto& grid = entities.getComponent<GridMovementComponent>(*id);
	// Walking : where it goes (8 directions) ; still : the way it faces
	const auto vx = grid.velocity.x, vy = grid.velocity.y;
	const auto speed = std::max(std::abs(vx), std::abs(vy));
	if (speed > 20.F) {
		const auto sx = std::abs(vx) > speed * 0.4F ? (vx > 0.F ? 1 : -1) : 0;
		const auto sy = std::abs(vy) > speed * 0.4F ? (vy > 0.F ? 1 : -1) : 0;
		return { sx, sy };
	}
	return Of(grid.facing);
}

void Haunt::tell(const std::vector<std::string>& arguments) {
	auto context = ska::scripting::ScriptContext{};
	context.name = Script;
	m_worldState.getScripts().start(Script, arguments, context);
}

void Haunt::show(const std::size_t k) {
	const auto* id = m_worldState.getEntityLocator().getEntityId(name(k));
	if (id == nullptr) {
		return;
	}
	auto& entities = m_worldState.entities();
	const auto painted = m_state.painted[k];
	if (entities.hasComponent<ska::GraphicComponent>(*id)) {
		auto& graphic = entities.getComponent<ska::GraphicComponent>(*id);
		if (!graphic.animatedSprites.empty()) {
			Charset::load(graphic.animatedSprites[0], -(painted ? Asleep : Awake));
			graphic.animatedSprites[0].setDelay(painted ? 100 : 220);
		}
	}
	if (entities.hasComponent<ska::AnimationComponent>(*id)) {
		entities.getComponent<ska::AnimationComponent>(*id).animatedWhenStill = !painted;
	}
}

void Haunt::start(const std::uint32_t seed, const int count, const int x0, const int y0, const bool outlines, const int painted, const bool top) {
	m_room = ghosts::Entered(ghosts::Make(seed, count), top);
	m_state = ghosts::Start(*m_room);
	m_map = m_worldState.getMapName();
	m_x0 = x0;
	m_y0 = y0;
	m_clock = 0;
	m_grace = Grace;
	auto& entities = m_worldState.entities();
	const auto size = m_worldState.getWorld().getBlockSize();
	for (auto k = 0u; k < m_room->ghosts.size(); k++) {
		// (Painted before : still, in an outline : the first one not filled yet)
		if ((painted >> k) & 1) {
			for (auto o = 0u; o < m_room->outlines.size(); o++) {
				if (!m_state.filled[o]) {
					m_state.painted[k] = true;
					m_state.filled[o] = true;
					m_state.ghosts[k] = m_room->outlines[o];
					break;
				}
			}
		}
		const auto at = m_state.ghosts[k];
		const auto* placed = m_worldState.getEntityLocator().getEntityId(name(k));
		const auto ghost = placed != nullptr ? *placed : m_worldState.addCharacter(-Awake, { at.x + x0, at.y + y0 }, name(k), Script, { "ghost", std::to_string(k) });
		// (Kept with the room : back where it starts, as the rule has it)
		if (placed != nullptr) {
			CustomEntityManager::place(entities, m_worldState.getSpace(), ghost, { static_cast<float>((at.x + x0) * size), static_cast<float>((at.y + y0) * size) });
		}
		if (!entities.hasComponent<GridMovementComponent>(ghost)) {
			auto grid = GridMovementComponent{};
			grid.mode = GridMovementComponent::Mode::Path;
			entities.addComponent<GridMovementComponent>(ghost, std::move(grid));
		}
		m_worldState.anchor(ghost);
		show(k);
	}
	for (auto k = 0u; k < m_room->outlines.size(); k++) {
		const auto& o = m_room->outlines[k];
		const auto trap = "contour_" + std::to_string(k);
		if (!outlines || m_state.filled[k] || m_worldState.getEntityLocator().getEntityId(trap) != nullptr) {
			continue;
		}
		// (A drawing of the floor : it never springs)
		auto drawing = TrapComponent{};
		drawing.from = drawing.to = { o.x + x0, o.y + y0 };
		drawing.period = 1000;
		drawing.out = 0;
		drawing.soon = 0;
		drawing.hurts = false;
		TrapSystem::place(entities, -Outline, trap, drawing, size);
	}
	SLOG(ska::LogLevel::Info) << "Haunt : room " << seed << " (" << count << " ghosts) at " << x0 << " " << y0 << "\n" << ghosts::Draw(*m_room, &m_state);
}

void Haunt::touched() {
	ghosts::Reset(*m_room, m_state);
	auto& entities = m_worldState.entities();
	const auto size = static_cast<float>(m_worldState.getWorld().getBlockSize());
	for (auto k = 0u; k < m_state.ghosts.size(); k++) {
		const auto* id = m_worldState.getEntityLocator().getEntityId(name(k));
		if (id == nullptr || m_state.painted[k]) {
			continue;
		}
		if (entities.hasComponent<GridMovementComponent>(*id)) {
			auto& grid = entities.getComponent<GridMovementComponent>(*id);
			grid.forcedSteps = 0;
			grid.stepping = false;
		}
		CustomEntityManager::place(entities, m_worldState.getSpace(), *id, { (m_state.ghosts[k].x + m_x0) * size, (m_state.ghosts[k].y + m_y0) * size });
	}
	m_grace = Grace;
	m_clock = 0;
	SLOG(ska::LogLevel::Info) << "Haunt : touched";
	tell({ "touched", std::to_string(m_room->door.x + m_x0), std::to_string(m_room->door.y + m_y0) });
}

void Haunt::follow(const ghosts::State& before, const ghosts::Event event) {
	auto& entities = m_worldState.entities();
	for (auto k = 0u; k < m_state.ghosts.size(); k++) {
		const auto from = before.ghosts[k], to = m_state.ghosts[k];
		if (from == to) {
			continue;
		}
		if (const auto* id = m_worldState.getEntityLocator().getEntityId(name(k)); id != nullptr && entities.hasComponent<GridMovementComponent>(*id)) {
			auto& grid = entities.getComponent<GridMovementComponent>(*id);
			grid.forcedSteps = 1;
			grid.forcedDirection = DirectionOf({ to.x - from.x, to.y - from.y });
			grid.forcedDuration = Step - 60;
		}
		if (m_state.painted[k] && !before.painted[k]) {
			show(k);
			tell({ "painted", std::to_string(k), std::to_string(to.x + m_x0), std::to_string(to.y + m_y0) });
		}
	}
	// (An outline filled : its drawing goes, the ghost painted in it)
	for (auto o = 0u; o < m_state.filled.size(); o++) {
		if (m_state.filled[o] && !before.filled[o]) {
			if (const auto* id = m_worldState.getEntityLocator().getEntityId("contour_" + std::to_string(o)); id != nullptr) {
				m_worldState.removeCharacter(*id);
			}
		}
	}
	if (event == ghosts::Event::Cleared) {
		SLOG(ska::LogLevel::Info) << "Haunt : cleared";
		tell({ "cleared" });
	}
}

bool Haunt::solve() {
	if (!m_room) {
		return false;
	}
	m_state = ghosts::Start(*m_room);
	const auto way = ghosts::Solve(*m_room);
	if (!way) {
		return false;
	}
	m_plan = *way;
	m_next = 0;
	m_clock = 0;
	m_grace = 0;
	SLOG(ska::LogLevel::Info) << "Haunt : played by its shortest way, " << m_plan.size() << " actions";
	return true;
}

void Haunt::autoplay(const unsigned int ellapsedTime) {
	// An action each half a Step : the trainer's block and the way it faces are the plan's (its steps forced, as a script walks it)
	m_clock += ellapsedTime;
	if (m_clock < Step / ghosts::Tick) {
		return;
	}
	m_clock -= Step / ghosts::Tick;
	const auto action = m_plan[m_next++];
	if (m_next >= m_plan.size()) {
		m_plan.clear();
	}
	const auto before = m_state;
	const auto event = ghosts::Act(*m_room, m_state, action);
	if (const auto* id = m_worldState.getEntityLocator().getEntityId("trainer"); id != nullptr && m_worldState.entities().hasComponent<GridMovementComponent>(*id)) {
		auto& grid = m_worldState.entities().getComponent<GridMovementComponent>(*id);
		const auto d = ghosts::Block{ m_state.trainer.x - before.trainer.x, m_state.trainer.y - before.trainer.y };
		if (d != ghosts::Block{}) {
			grid.forcedSteps = 1;
			grid.forcedDirection = DirectionOf(d);
			grid.forcedDuration = Step / ghosts::Tick - 30;
		} else if (m_worldState.entities().hasComponent<ska::AnimationComponent>(*id)) {
			const auto f = m_state.facing;
			const auto direction = std::abs(f.y) >= std::abs(f.x) ? (f.y > 0 ? 0 : 2) : (f.x > 0 ? 1 : 3);
			grid.facing = direction;
			m_worldState.entities().getComponent<ska::AnimationComponent>(*id).state = direction;
		}
	}
	if (event == ghosts::Event::Touched) {
		SLOG(ska::LogLevel::Error) << "Haunt : its shortest way was touched";
		m_plan.clear();
		return;
	}
	follow(before, event);
}

void Haunt::update(const unsigned int ellapsedTime) {
	if (!m_room) {
		return;
	}
	if (m_worldState.getMapName() != m_map) {
		m_room.reset();
		m_plan.clear();
		return;
	}
	if (m_worldState.battleStage() != nullptr || !m_worldState.trainerControlled() || ghosts::Cleared(m_state)) {
		return;
	}
	if (!m_plan.empty()) {
		autoplay(ellapsedTime);
		return;
	}
	if (m_grace > 0) {
		m_grace = ellapsedTime >= m_grace ? 0 : m_grace - ellapsedTime;
		return;
	}
	m_state.trainer = trainer();
	m_state.facing = facing();
	// (Walked into one : on its block, or pushing against it)
	const auto* trainerId = m_worldState.getEntityLocator().getEntityId("trainer");
	const auto pushed = trainerId != nullptr && m_worldState.entities().hasComponent<GridMovementComponent>(*trainerId)
		? m_worldState.entities().getComponent<GridMovementComponent>(*trainerId).touched : std::optional<ska::EntityId>{};
	for (auto k = 0u; k < m_state.ghosts.size(); k++) {
		const auto* id = m_worldState.getEntityLocator().getEntityId(name(k));
		if (!m_state.painted[k] && (m_state.ghosts[k] == m_state.trainer || (pushed && id != nullptr && *pushed == *id))) {
			touched();
			return;
		}
	}
	m_clock += ellapsedTime;
	if (m_clock < Step) {
		return;
	}
	m_clock -= Step;
	const auto before = m_state;
	const auto event = ghosts::Move(*m_room, m_state);
	if (event == ghosts::Event::Touched) {
		// (Move put the state back : the entities follow)
		m_state = before;
		touched();
		return;
	}
	follow(before, event);
}

std::string Haunt::draw() const {
	return m_room ? ghosts::Draw(*m_room, &m_state) : "";
}

std::vector<Haunt::Shown> Haunt::shown() const {
	auto out = std::vector<Shown>{};
	if (!m_room || m_worldState.getMapName() != m_map) {
		return out;
	}
	auto& entities = m_worldState.entities();
	for (auto k = 0u; k < m_state.ghosts.size(); k++) {
		const auto* id = m_worldState.getEntityLocator().getEntityId(name(k));
		if (id == nullptr || !entities.hasComponent<ska::PositionComponent>(*id)) {
			continue;
		}
		const auto& position = entities.getComponent<ska::PositionComponent>(*id);
		out.push_back({ static_cast<float>(position.x), static_cast<float>(position.y), static_cast<bool>(m_state.painted[k]) });
	}
	return out;
}
