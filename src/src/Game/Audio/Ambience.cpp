#include "Game/__internalConfig/LoggerConfig.h"
#include "Ambience.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "Base/IO/Assets.h"
#include "../Gameplay/World/WorldState.h"
#include "../Gameplay/World/WorldStreamer.h"
#include "../Gameplay/World/Storm.h"
#include "../Gameplay/World/Sizes.h"
#include "../Gameplay/World/Chunks/Journey.h"
#include "../Gameplay/World/Borders/Borders.h"
#include "../Gameplay/Data/Carnet.h"

namespace {
	const char* Files[] = { "wind", "birds", "night", "waves", "rain", "fire", "cave" };
	static_assert(sizeof(Files) / sizeof(Files[0]) == ambience::Count, "a file for each loop");
	// What is looked at again (ms), how far the water is looked for (blocks), how far a fire is heard
	constexpr auto Every = 500U;
	constexpr auto WaterAround = 7;
	// A music of the place held at least (ms)
	constexpr auto MusicHeld = 8000U;
}

Ambience::Ambience(WorldState& worldState) : m_worldState(worldState) {
}

Ambience::Around Ambience::look() {
	auto around = Around{};
	const auto player = m_worldState.playerPosition();
	around.battle = m_worldState.battleStage() != nullptr;
	around.dungeon = m_worldState.dungeonKind();
	if (!player || !m_worldState.outdoors()) {
		return around;
	}
	around.outdoors = true;
	around.season = m_worldState.season();
	const auto x = static_cast<int>((player->x + 24.F) / units::BlockLength);
	const auto y = static_cast<int>((player->y + 36.F) / units::BlockLength);
	const auto place = m_worldState.placeAt(x, y);
	auto& streamer = m_worldState.streamer();
	around.beyond = place == WorldState::Place::Beyond;
	around.wild = around.beyond || streamer.peakAt(x, y) >= 0;
	if (const auto* borders = streamer.borders()) {
		const auto k = borders->crossingAt(x, y);
		around.etude = k >= 0 && k < static_cast<int>(borders->plan().crossings.size()) && borders::EtudeOf(borders->plan().crossings[static_cast<std::size_t>(k)]) != borders::Etude::None;
	}
	auto water = 0;
	auto all = 0;
	for (auto dy = -WaterAround; dy <= WaterAround; dy += 2) {
		for (auto dx = -WaterAround; dx <= WaterAround; dx += 2) {
			water += m_worldState.waterAt(x + dx, y + dy) ? 1 : 0;
			all++;
		}
	}
	around.water = static_cast<float>(water) / static_cast<float>(std::max(1, all));
	auto& storm = m_worldState.storm();
	if (storm.shown() && storm.distance() < chunks::StormPath::Heard) {
		around.storm = std::clamp(1.F - storm.distance() / chunks::StormPath::Heard, 0.F, 1.F);
	}
	for (const auto& fire : m_fires) {
		around.fire = std::min(around.fire, std::hypot(fire.first - static_cast<float>(x), fire.second - static_cast<float>(y)));
	}
	return around;
}

void Ambience::refresh(const unsigned int ellapsedTime) {
	for (auto& loop : m_loops) {
		if (loop != nullptr) {
			loop->refresh(ellapsedTime);
		}
	}
	m_age += ellapsedTime;
	if (m_age < Every) {
		return;
	}
	m_age = 0;
	m_firesAge += Every;
	if (m_firesAge >= 2000) {
		m_firesAge = 0;
		m_fires.clear();
		// (The lit braziers : feu_<x>_<y> in the Carnet, Levels/brazier.miniska)
		for (const auto& fire : m_worldState.getCarnet().claims("feu_")) {
			const auto at = fire.find('_');
			if (at != std::string::npos) {
				m_fires.emplace_back(static_cast<float>(std::atoi(fire.c_str())) + 0.5F, static_cast<float>(std::atoi(fire.c_str() + at + 1)) + 0.5F);
			}
		}
	}
	const auto around = look();
	const auto gains = ambience::Gains(around);
	// The music of the place outdoors : a storm near, the Beyond, an Etude, else the world's ; held a while before it changes again
	m_musicAge = std::min(m_musicAge + Every, MusicHeld);
	if (around.outdoors && !around.battle) {
		const auto& musics = m_worldState.musics();
		const auto name = ambience::Music(around);
		auto file = name.empty() ? musics.place("w_0_0") : musics.named(name);
		if (!file.empty() && file != m_worldState.placeMusicFile() && m_musicAge >= MusicHeld) {
			m_musicAge = 0;
			m_worldState.placeMusic(file);
		}
	}
	for (auto index = 0; index < ambience::Count; index++) {
		auto& loop = m_loops[index];
		if (loop == nullptr && gains[index] > 0.F) {
			const auto file = std::string{ "./Sounds/Ambient/" } + Files[index] + ".ogg";
			if (!ska::Assets::exists(file)) {
				continue;
			}
			SLOG(ska::LogLevel::Info) << "Ambience : " << Files[index] << " heard";
			loop = std::make_unique<ska::SoundLoop>(file);
		}
		if (loop != nullptr) {
			loop->fade(gains[index]);
		}
	}
}
