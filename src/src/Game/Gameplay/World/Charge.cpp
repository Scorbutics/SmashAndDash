#include "Game/__internalConfig/LoggerConfig.h"
#include "Charge.h"
#include <algorithm>
#include <cmath>
#include "Game/Gameplay/World/WorldState.h"
#include "Scripting/ScriptVM.h"
#include "Sizes.h"

std::pair<int, int> Charge::block() const {
	const auto player = m_worldState.playerPosition();
	// (Where its feet are)
	return player ? std::make_pair(static_cast<int>(std::floor((player->x + 24.F) / units::BlockLength)), static_cast<int>(std::floor((player->y + 36.F) / units::BlockLength))) : m_at;
}

void Charge::take(const int budget, std::set<std::pair<int, int>> slabs, std::set<std::pair<int, int>> closed) {
	m_budget = std::max(1, budget);
	m_left = m_budget;
	m_slabs = std::move(slabs);
	m_closed = std::move(closed);
	m_map = m_worldState.getMapName();
	m_at = block();
	SLOG(ska::LogLevel::Info) << "Charge : taken, " << m_left;
}

void Charge::lost() {
	m_left = 0;
	SLOG(ska::LogLevel::Info) << "Charge : lost at " << m_at.first << " " << m_at.second;
	auto context = ska::scripting::ScriptContext{};
	context.name = "./Levels/puzzles/play/charge.miniska";
	m_worldState.getScripts().start(context.name, { "use", "lost" }, context);
}

void Charge::update() {
	if (m_left <= 0) {
		return;
	}
	// (Elsewhere : gone, nothing to say)
	if (m_worldState.getMapName() != m_map) {
		m_left = 0;
		return;
	}
	if (m_worldState.battleStage() != nullptr) {
		lost();
		return;
	}
	const auto now = block();
	if (now == m_at || m_closed.count(now) != 0) {
		return;
	}
	m_at = now;
	m_left = std::max(0, m_left - (m_slabs.count(now) != 0 ? Slab : Bare));
	if (m_left == 0) {
		lost();
	}
}
