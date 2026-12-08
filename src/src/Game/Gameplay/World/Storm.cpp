#include "Game/__internalConfig/LoggerConfig.h"
#include "Storm.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include "Generation/Infinite.h"
#include "Generation/InfiniteFiles.h"

#include "../Fight/BattleRules.h"
#include "../Fight/BattleStage.h"
#include "../Fight/BattleComponent.h"
#include "../Fight/BattleHit.h"
#include "../Fight/FighterComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "../Fight/FightComponent.h"
#include "../Mobs/WildCreatureComponent.h"
#include "../Control/GridMovementComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Game/Gameplay/CustomEntityManager.h"
#include "Game/Gameplay/Data/Team.h"
#include "Game/Gameplay/World/WorldState.h"
#include "Game/Gameplay/World/WorldStreamer.h"
#include "Graphic/System/CameraSystem.h"
#include "Scripting/ScriptVM.h"
#include "Base/IO/Readers/IniReader.h"
#include "Game/Gameplay/Data/SavePaths.h"
#include "Sizes.h"
#include "WildSpawner.h"
#include "Base/IO/Assets.h"

using chunks::StormDrain;
using chunks::StormPath;

namespace {
	// Between two storms (minutes) : by season, the winter has none ; the first one once the player is strong enough
	constexpr int Between[] = { 70, 45, 70, 0 };
	constexpr auto First = 15;
	constexpr auto FromLevel = 15;
	constexpr auto Side = worldgen::RegionChunks * units::ChunkBlocks;
	// The cells of 2 x 2 blocks taken in a second, how far around the player, never nearer
	constexpr auto Rate = 20U;
	// A lit brazier holds a circle (blocks)
	constexpr auto Fire = 12.F;
	constexpr auto Village = 15;
	// Between two strikes (ms), the chance of a fulgurite (percents), by ring
	constexpr int Pace[] = { 0, 6000, 3000, 1500 };
	constexpr int Fulgurite[] = { 0, 8, 15, 30 };
	constexpr auto Touched = 0.9F;
	// (A fighter : its middle, not its feet)
	constexpr auto FighterTouched = 1.1F;
	constexpr auto Safe = 1500U;
	constexpr auto FulguriteSprite = 1020;
	// The waves (ms) : the first one, the next ones ; those alive at most
	constexpr auto FirstWave = 15000;
	constexpr auto BetweenWaves = 45000;
	constexpr auto MostWild = 8;

	std::string Key(const std::pair<int, int>& region) { return std::to_string(region.first) + "_" + std::to_string(region.second); }
}

Storm::Storm(CustomEntityManager& entityManager, WorldState& worldState) :
	m_entityManager(entityManager),
	m_worldState(worldState) {
}

void Storm::start(const std::vector<std::string>& args) {
	auto context = ska::scripting::ScriptContext{};
	context.name = File;
	m_worldState.getScripts().start(File, args, context);
}

void Storm::load() {
	auto& save = m_worldState.getSaveGame();
	m_drain.clear();
	m_whole.clear();
	m_strikes.clear();
	m_burst = false;
	m_fought = 0;
	m_path.reset();
	m_roads.clear();
	// (Read from a file : once)
	const auto town = m_worldState.townBlock();
	m_home = worldgen::RegionOf(town.x, town.y);
	if (save.getGameVariable("orage") == 0) {
		// (A game read again as it was before its storm : what the storm took, saved at once, is given back)
		auto file = ska::Assets::stream(SaveDirectory() + save.getPathName() + "/storm.txt");
		auto x = 0, y = 0;
		while (file >> x >> y) {
			m_worldState.paintedWorld().paintAll(x * chunks::Painted::Cell, y * chunks::Painted::Cell, 1, 1);
		}
		return;
	}
	auto path = StormPath{};
	path.start = static_cast<long long>(save.getGameVariable("orage_debut")) * 1000;
	path.x = static_cast<float>(save.getGameVariable("orage_x"));
	path.y = static_cast<float>(save.getGameVariable("orage_y"));
	const auto angle = static_cast<float>(save.getGameVariable("orage_angle")) / 1000.F;
	path.dx = std::cos(angle);
	path.dy = std::sin(angle);
	m_path = path;
	auto file = ska::Assets::stream(SaveDirectory() + save.getPathName() + "/storm.txt");
	auto x = 0, y = 0;
	while (file >> x >> y) {
		m_drain.add({ x, y });
	}
}

void Storm::save() const {
	auto file = std::ofstream{ SaveDirectory() + m_worldState.getSaveGame().getPathName() + "/storm.txt", std::ios::trunc };
	for (const auto& [x, y] : m_drain.held()) {
		file << x << " " << y << "\n";
	}
}

std::optional<std::pair<float, float>> Storm::center() const {
	return m_path ? std::optional{ m_path->center(m_time) } : std::nullopt;
}

float Storm::sight() const { return StormPath::Sight(m_distance); }

float Storm::light() const {
	auto result = 0.F;
	for (const auto& s : m_strikes) {
		if (s.fallen) {
			result = std::max(result, 1.F - static_cast<float>(s.age - Announced) / Light);
		}
	}
	return std::clamp(result, 0.F, 1.F);
}

bool Storm::sheltered(const float x, const float y) const {
	return std::any_of(m_fires.begin(), m_fires.end(), [&](const std::pair<float, float>& f) { return std::hypot(f.first - x, f.second - y) < Fire; });
}

bool Storm::seasonal(const int x, const int y, const bool asked) {
	const auto season = m_worldState.season();
	return season >= 0 && season < 3 && m_worldState.painted() != nullptr && worldgen::RegionOf(x, y) != m_home
		&& (asked || m_worldState.playerFree());
}

void Storm::begin(const float x, const float y, const long long warning) {
	const auto angle = random() * 6.2831853F;
	// (A little beside the player : it crosses its heart if it wants to)
	const auto aside = (random() - 0.5F) * 16.F;
	m_path = StormPath::Towards(std::round(x - std::sin(angle) * aside), std::round(y + std::cos(angle) * aside), std::cos(angle), std::sin(angle), m_time / 1000 * 1000, warning);
	auto& save = m_worldState.getSaveGame();
	save.setGameVariable("orage", 1);
	save.setGameVariable("orage_debut", static_cast<int>(m_path->start / 1000));
	save.setGameVariable("orage_x", static_cast<int>(m_path->x));
	save.setGameVariable("orage_y", static_cast<int>(m_path->y));
	save.setGameVariable("orage_angle", static_cast<int>(angle * 1000.F));
	m_drain.clear();
	m_whole.clear();
	m_burst = false;
	m_rodUsed = false;
	m_rodLeft = 0;
	m_heartBorn = false;
	m_heartWait = 0;
	m_wave = FirstWave;
	m_waves = 0;
	m_pulse = -1;
	this->save();
	// Where it comes from : 0 east, 1 south-east.. clockwise
	const auto from = std::fmod(angle + 3.14159265F, 6.2831853F);
	const auto heading = static_cast<int>(std::lround(from / 0.78539816F)) % 8;
	SLOG(ska::LogLevel::Info) << "Storm : one comes, from " << heading << ", its way " << m_path->dx << " " << m_path->dy;
	start({ "announce", std::to_string(heading) });
}

bool Storm::call(const int seconds) {
	const auto player = m_worldState.playerPosition();
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	if (m_path || !player || !seasonal(static_cast<int>(player->x / size), static_cast<int>(player->y / size), true)) {
		return false;
	}
	begin(player->x / size, player->y / size, static_cast<long long>(seconds) * 1000);
	return true;
}

void Storm::end() {
	SLOG(ska::LogLevel::Info) << "Storm : over, it took " << m_drain.held().size() << " cells";
	if (m_rodLeft > 0) {
		m_rodLeft = 0;
		start({ "unplant" });
	}
	// (Its colours still on their way back : at once)
	while (m_drain.releasing()) {
		m_drain.rush(m_worldState.paintedWorld(), 1000);
	}
	scatter(true);
	const auto took = !m_drain.held().empty();
	const auto burst = m_burst;
	m_burst = false;
	m_pulse = -1;
	m_path.reset();
	m_strikes.clear();
	m_drain.clear();
	m_whole.clear();
	auto& save = m_worldState.getSaveGame();
	save.setGameVariable("orage", 0);
	save.setGameVariable("orage_dernier", std::max(1, static_cast<int>(m_time / 1000)));
	this->save();
	if (!burst && m_worldState.playerFree() && m_distance < StormPath::Heard) {
		start({ "over", took ? "1" : "0" });
	}
}

void Storm::update(const long long time, const unsigned int ellapsedTime) {
	if (time < 0) {
		m_shown = false;
		m_ring = 0;
		return;
	}
	// (The time played since : it does not go during a message)
	const auto played = m_time > 0 && time > m_time && time - m_time < 1000 ? time - m_time : 0;
	m_time = time;
	m_shown = false;
	m_fog = 0.F;
	m_hurt += std::min(ellapsedTime, Safe);
	const auto player = m_worldState.playerPosition();
	const auto outdoors = player && m_worldState.painted() != nullptr;
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	const auto px = player ? player->x / size + 0.5F : 0.F, py = player ? player->y / size + 0.75F : 0.F;
	if (!m_path) {
		m_ring = 0;
		m_distance = 1e6F;
		m_check += ellapsedTime;
		if (m_check < 5000 || !outdoors || !seasonal(static_cast<int>(px), static_cast<int>(py), false) || m_worldState.battleStage() != nullptr) {
			return;
		}
		m_check = 0;
		auto& save = m_worldState.getSaveGame();
		const auto now = static_cast<int>(time / 1000);
		auto next = save.getGameVariable("orage_dernier");
		if (next == 0) {
			// (0 : not set)
			const auto set = [&save](const int value) { save.setGameVariable("orage_dernier", value == 0 ? -1 : value); };
			// Strong enough : the first one is not far
			const auto first = Team{ save.getPathName() }.member(0);
			if (!first) {
				return;
			}
			const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(first->id) + ".ini" };
			const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
			if (m_worldState.getBattleRules().level(first->experience, needed) < FromLevel) {
				return;
			}
			set(now - (Between[m_worldState.season()] - First) * 60);
			return;
		}
		if (now - next >= Between[m_worldState.season()] * 60) {
			begin(px, py, StormPath::Warning);
		}
		return;
	}
	fight();
	if (!m_path) {
		return;
	}
	if (time < m_path->start - 1000 || !m_path->alive(time)) {
		// (Told when the player can be)
		if (!player || m_worldState.battleStage() != nullptr) {
			m_ring = 0;
			return;
		}
		end();
		return;
	}
	// (Held by the rod : its time does not go)
	if (m_rodLeft > 0) {
		m_path->start += played;
		m_rodLeft -= static_cast<int>(played);
		if (m_rodLeft <= 0) {
			m_rodLeft = 0;
			m_worldState.getSaveGame().setGameVariable("orage_debut", static_cast<int>(m_path->start / 1000));
			start({ "unplant" });
		}
	}
	m_firesAge += ellapsedTime;
	if (m_firesAge >= 1000) {
		m_firesAge = 0;
		m_fires.clear();
		for (const auto& fire : m_worldState.getCarnet().claims("feu_")) {
			const auto at = fire.find('_');
			if (at != std::string::npos) {
				m_fires.emplace_back(static_cast<float>(std::atoi(fire.c_str())) + 0.5F, static_cast<float>(std::atoi(fire.c_str() + at + 1)) + 0.5F);
			}
		}
	}
	// (The region of the start is out of its reach)
	const auto reached = outdoors && worldgen::RegionOf(static_cast<int>(px), static_cast<int>(py)) != m_home;
	m_distance = outdoors ? m_path->distance(px, py, time) : 1e6F;
	m_ring = reached ? StormPath::Ring(m_distance) : 0;
	m_shown = outdoors;
	m_fog = reached ? StormPath::Fog(m_distance) * m_path->strength(time) : 0.F;
	// The roads under it, while it is announced
	if (auto* plan = m_worldState.plan(); plan != nullptr && reached) {
		const auto [cx, cy] = m_path->center(std::max(time, m_path->start + StormPath::Warning));
		for (auto k = 0; k < 4; k++) {
			const auto x = static_cast<int>(cx + (k % 2 == 0 ? -StormDrain::Reach : StormDrain::Reach)), y = static_cast<int>(cy + (k < 2 ? -StormDrain::Reach : StormDrain::Reach));
			if (!prepare(*plan, worldgen::FloorDiv(x, worldgen::VillageCell), worldgen::FloorDiv(y, worldgen::VillageCell))) {
				break;
			}
		}
	}
	heart(px, py, outdoors, ellapsedTime);
	if (m_burst && m_pulse >= 0) {
		m_pulse = m_pulse < 4000 ? m_pulse + static_cast<int>(ellapsedTime) : -1;
	}
	if (m_drain.releasing()) {
		m_drain.rush(m_worldState.paintedWorld(), ellapsedTime);
	}
	// (A message, a menu : the strikes wait, the storm goes on ; a fight : they fall on its arena)
	if (reached && !m_burst && m_worldState.battleStage() == nullptr && m_worldState.playerFree()) {
		drain(px, py, ellapsedTime);
		strike(px, py, ellapsedTime);
		waves(px, py, ellapsedTime);
	} else if (reached && !m_burst && m_worldState.battleStage() != nullptr) {
		battle();
	}
}

void Storm::battle() {
	auto& stage = *m_worldState.battleStage();
	// (Its fight only : not while the fighters come nor once one is down ; its time : the hit stops hold it)
	if (stage.phase() != BattlePhase::Fight) {
		return;
	}
	const auto dt = stage.delta();
	for (auto& s : m_strikes) {
		s.age += static_cast<int>(dt);
		if (!s.fallen && s.age >= Announced) {
			s.fallen = true;
			fallOnFighters(s);
		}
	}
	m_strikes.erase(std::remove_if(m_strikes.begin(), m_strikes.end(), [](const Strike& s) { return s.age > Announced + Gone; }), m_strikes.end());
	m_next -= static_cast<int>(dt);
	if (m_ring == 0 || m_next > 0) {
		return;
	}
	m_next = static_cast<int>(static_cast<float>(Pace[m_ring]) * (0.8F + 0.4F * random()));
	// On a fighter standing (either side), more than half of the times ; else anywhere in the arena
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	auto standing = std::vector<ska::Point<float>>{};
	for (const auto entity : stage.fighters) {
		if (!m_entityManager.hasComponent<FighterComponent>(entity) || !m_entityManager.hasComponent<ska::HitboxComponent>(entity)) {
			continue;
		}
		const auto& fighter = m_entityManager.getComponent<FighterComponent>(entity);
		if (!fighter.knockedOut && !fighter.inVessel && !fighter.captured) {
			standing.push_back(ska::PositionComponent::getCenterPosition(m_entityManager.getComponent<ska::PositionComponent>(entity), m_entityManager.getComponent<ska::HitboxComponent>(entity)));
		}
	}
	auto s = Strike{};
	const auto& arena = stage.arena;
	if (!standing.empty() && random() < 0.6F) {
		const auto& at = standing[static_cast<std::size_t>(m_random() % standing.size())];
		s.x = at.x / size;
		s.y = at.y / size;
	} else {
		s.x = (static_cast<float>(arena.x) + random() * static_cast<float>(arena.w)) / size;
		s.y = (static_cast<float>(arena.y) + random() * static_cast<float>(arena.h)) / size;
	}
	if (!sheltered(s.x, s.y)) {
		m_strikes.push_back(s);
	}
}

void Storm::fallOnFighters(const Strike& strike) {
	auto& stage = *m_worldState.battleStage();
	stage.shake(160, 3);
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	auto touched = 0;
	for (const auto entity : stage.fighters) {
		if (!m_entityManager.hasComponent<FighterComponent>(entity) || !m_entityManager.hasComponent<BattleComponent>(entity) || !m_entityManager.hasComponent<ska::HitboxComponent>(entity)) {
			continue;
		}
		const auto& fighter = m_entityManager.getComponent<FighterComponent>(entity);
		// (Dodging : out of it)
		if (fighter.knockedOut || fighter.inVessel || fighter.captured || fighter.invulnerable > 0) {
			continue;
		}
		const auto at = ska::PositionComponent::getCenterPosition(m_entityManager.getComponent<ska::PositionComponent>(entity), m_entityManager.getComponent<ska::HitboxComponent>(entity));
		if (std::hypot(at.x / size - strike.x, at.y / size - strike.y) > FighterTouched) {
			continue;
		}
		const auto& creature = m_entityManager.getComponent<BattleComponent>(entity);
		const auto typed = [&creature](const char* type) { return creature.type1 == type || creature.type2 == type ? 1 : 0; };
		const auto percent = ask("fighterCost", { typed("electric"), typed("ground") }, 0);
		// (It never knocks one out : the storm does not end a fight)
		const auto damage = std::min(ShareOfMaxHp(m_entityManager, entity, percent), creature.hp - 1);
		if (percent > 0 && damage > 0) {
			HurtItself(m_entityManager, stage, entity, damage);
			touched++;
		}
	}
	SLOG(ska::LogLevel::Info) << "Storm : the lightning falls on the arena at " << strike.x << " " << strike.y << ", " << touched << " fighters struck";
}

bool Storm::prepare(worldgen::Infinite& plan, const int i, const int j) {
	auto& roads = m_roads[{ i, j }];
	if (roads.done) {
		return true;
	}
	// The villages its roads depend on, two at a time, the nearest ones of each, then a road at a time (Infinite::roadsOfCell)
	constexpr auto Around = 3 * worldgen::RoadCells;
	constexpr auto Wide = 2 * Around + 1;
	constexpr auto Near = 2 * worldgen::RoadCells;
	constexpr auto Narrow = 2 * Near + 1;
	if (roads.step < Wide * Wide) {
		for (auto k = 0; k < 2 && roads.step < Wide * Wide; k++, roads.step++) {
			plan.village(i - Around + roads.step % Wide, j - Around + roads.step / Wide);
		}
		return false;
	}
	if (const auto step = roads.step - Wide * Wide; step < Narrow * Narrow) {
		plan.nearest(i - Near + step % Narrow, j - Near + step / Narrow);
		roads.step++;
		if (step + 1 == Narrow * Narrow) {
			roads.todo = plan.roads(i - worldgen::RoadCells, j - worldgen::RoadCells, i + worldgen::RoadCells, j + worldgen::RoadCells);
		}
		return false;
	}
	// (A road is the longest of it : one time in 6)
	if (++roads.step % 6 != 0) {
		return false;
	}
	const auto x0 = i * worldgen::VillageCell, y0 = j * worldgen::VillageCell;
	while (!roads.todo.empty()) {
		const auto [a, b] = roads.todo.back();
		roads.todo.pop_back();
		const auto box = plan.roadBox(plan.village(a.first, a.second)->v, plan.village(b.first, b.second)->v);
		if (box[2] < x0 || box[0] > x0 + worldgen::VillageCell || box[3] < y0 || box[1] > y0 + worldgen::VillageCell) {
			continue;
		}
		if (const auto* blocks = plan.road(a, b)) {
			for (const auto& [x, y] : *blocks) {
				roads.blocks.insert(worldgen::Key(x, y));
			}
		}
		return false;
	}
	roads.done = true;
	return true;
}

bool Storm::spared(const int x, const int y) {
	const auto region = worldgen::RegionOf(x, y);
	if (region == m_home) {
		return true;
	}
	const auto known = m_whole.find(region);
	if (known == m_whole.end()) {
		const auto percent = m_worldState.painted()->percent(region.first * Side, region.second * Side, Side, Side);
		m_whole[region] = percent >= 100;
		// (The tasks that ask for a share : the best one counts)
		const auto best = "peint_max_" + Key(region);
		auto& save = m_worldState.getSaveGame();
		save.setGameVariable(best, std::max(save.getGameVariable(best), percent));
	}
	if (m_whole[region] || sheltered(static_cast<float>(x), static_cast<float>(y))) {
		return true;
	}
	auto* plan = m_worldState.plan();
	if (plan == nullptr) {
		return true;
	}
	const auto* village = plan->villageOf(x, y);
	if (village != nullptr && std::abs(village->v.center.first - x) <= Village && std::abs(village->v.center.second - y) <= Village) {
		return true;
	}
	// (Not known yet : nothing taken)
	const auto found = m_roads.find({ worldgen::FloorDiv(x, worldgen::VillageCell), worldgen::FloorDiv(y, worldgen::VillageCell) });
	if (found == m_roads.end() || !found->second.done) {
		return true;
	}
	return found->second.blocks.count(worldgen::Key(x, y)) != 0;
}

void Storm::drain(const float px, const float py, const unsigned int ellapsedTime) {
	if (m_distance > StormPath::Edge + 10.F) {
		return;
	}
	m_drained += ellapsedTime * Rate;
	while (m_drained >= 1000) {
		m_drained -= 1000;
		m_drain.take(m_worldState.paintedWorld(), { px, py }, m_path->center(m_time), [this](const int x, const int y) { return spared(x, y); }, m_random);
	}
}

void Storm::strike(const float px, const float py, const unsigned int ellapsedTime) {
	for (auto& s : m_strikes) {
		s.age += static_cast<int>(ellapsedTime);
		if (!s.fallen && s.age >= Announced) {
			s.fallen = true;
			fall(s, px, py);
		}
	}
	m_strikes.erase(std::remove_if(m_strikes.begin(), m_strikes.end(), [](const Strike& s) { return s.age > Announced + Gone; }), m_strikes.end());
	if (m_ring == 0) {
		return;
	}
	m_next -= static_cast<int>(ellapsedTime);
	if (m_next > 0) {
		return;
	}
	m_next = static_cast<int>(static_cast<float>(Pace[m_ring]) * (0.8F + 0.4F * random()));
	// Where the player stands, more than half of the times : who walks on is not there any more
	auto s = Strike{};
	const auto aimed = random() < 0.6F;
	const auto angle = random() * 6.2831853F;
	const auto away = aimed ? 0.F : 2.F + 5.F * random();
	s.x = px + std::cos(angle) * away;
	s.y = py + std::sin(angle) * away;
	if (m_rodLeft > 0 && std::hypot(s.x - m_rodX, s.y - m_rodY) < RodReach) {
		s.x = m_rodX;
		s.y = m_rodY;
	}
	if (!sheltered(s.x, s.y)) {
		m_strikes.push_back(s);
	}
}

void Storm::fall(Strike& strike, const float px, const float py) {
	m_worldState.getCamera().shake(160, 3);
	if (static_cast<int>(m_random() % 100) < Fulgurite[std::clamp(m_ring, 0, 3)]) {
		// (Where it fell or beside, free ground all around : it closes no passage, nor the player in)
		auto best = std::optional<ska::Point<int>>{};
		auto least = 1e9F;
		constexpr auto Beside = 3;
		const auto sx = static_cast<int>(strike.x), sy = static_cast<int>(strike.y);
		for (auto y = sy - Beside; y <= sy + Beside; y++) {
			for (auto x = sx - Beside; x <= sx + Beside; x++) {
				const auto far = std::hypot(static_cast<float>(x - sx), static_cast<float>(y - sy));
				auto room = far < least && std::max(std::abs(x - static_cast<int>(px)), std::abs(y - static_cast<int>(py))) > 1;
				for (auto k = 0; k < 9 && room; k++) {
					const auto nx = x - 1 + k % 3, ny = y - 1 + k / 3;
					room = m_worldState.freeBlock(nx, ny);
				}
				if (room) {
					best = ska::Point<int>{ x, y };
					least = far;
				}
			}
		}
		if (best) {
			const auto name = "fulgurite_" + std::to_string(best->x) + "_" + std::to_string(best->y) + "_" + std::to_string(m_time / 1000);
			m_worldState.anchor(m_worldState.addCharacter(-FulguriteSprite, *best, name, "Levels/storm.miniska", { "take", name }));
			SLOG(ska::LogLevel::Info) << "Storm : a fulgurite at " << best->x << " " << best->y;
		}
	}
	if (std::hypot(strike.x - px, strike.y - py) < Touched && m_hurt >= Safe && m_worldState.trainerControlled()) {
		m_hurt = 0;
		m_worldState.getCamera().shake(250, 8);
		SLOG(ska::LogLevel::Info) << "Storm : the player is struck";
		start({ "hit" });
	}
}

std::vector<ska::EntityId> Storm::wild(const int from, const int to) const {
	auto result = std::vector<ska::EntityId>{};
	for (const auto entity : m_entityManager.entities()) {
		if (m_entityManager.hasComponent<WildCreatureComponent>(entity) && m_entityManager.hasComponent<ska::PositionComponent>(entity)) {
			const auto pack = m_entityManager.getComponent<WildCreatureComponent>(entity).pack;
			if (pack >= from && pack <= to) {
				result.push_back(entity);
			}
		}
	}
	std::sort(result.begin(), result.end());
	return result;
}

std::optional<ska::EntityId> Storm::heartEntity() const {
	for (const auto entity : wild(HeartPack, HeartPack)) {
		if (m_entityManager.getComponent<WildCreatureComponent>(entity).grade == Grade::Alpha) {
			return entity;
		}
	}
	return std::nullopt;
}

std::optional<std::pair<float, float>> Storm::heartAt() const {
	const auto entity = heartEntity();
	if (!entity) {
		return std::nullopt;
	}
	const auto& position = m_entityManager.getComponent<ska::PositionComponent>(*entity);
	return std::make_pair(static_cast<float>(position.x), static_cast<float>(position.y));
}

int Storm::wavesAlive() const { return static_cast<int>(wild(HeartPack + 1, HeartPack + 10000).size()); }

// Its species and levels are the script's
int Storm::ask(const char* what, const std::vector<ska::Integer>& args, const int otherwise) const {
	try {
		auto values = std::vector<ska::NodeValue>{};
		for (const auto v : args) {
			values.emplace_back(v);
		}
		return static_cast<int>(m_worldState.getScripts().call<ska::Integer>(File, what, std::move(values)));
	} catch (std::exception& e) {
		SLOG(ska::LogLevel::Error) << "Storm : " << what << " (" << e.what() << ")";
		return otherwise;
	}
}

// The blocks the player can walk to, around it
std::set<std::pair<int, int>> Storm::walkable(const float px, const float py, const int reach) const {
	const auto from = std::make_pair(static_cast<int>(px), static_cast<int>(py));
	auto seen = std::set<std::pair<int, int>>{ from };
	auto queue = std::vector<std::pair<int, int>>{ from };
	for (auto i = std::size_t{ 0 }; i < queue.size(); i++) {
		const auto at = queue[i];
		for (const auto& [dx, dy] : { std::make_pair(0, 1), std::make_pair(1, 0), std::make_pair(0, -1), std::make_pair(-1, 0) }) {
			const auto next = std::make_pair(at.first + dx, at.second + dy);
			if (std::abs(next.first - from.first) <= reach && std::abs(next.second - from.second) <= reach && seen.count(next) == 0 && m_worldState.freeBlock(next.first, next.second)) {
				seen.insert(next);
				queue.push_back(next);
			}
		}
	}
	return seen;
}

std::optional<ska::Point<int>> Storm::freeNear(const float x, const float y, const int reach, const std::set<std::pair<int, int>>* among) const {
	// (The nearest ones first)
	auto best = std::optional<ska::Point<int>>{};
	auto least = 1e9F;
	for (auto by = static_cast<int>(y) - reach; by <= static_cast<int>(y) + reach; by++) {
		for (auto bx = static_cast<int>(x) - reach; bx <= static_cast<int>(x) + reach; bx++) {
			const auto d = std::hypot(static_cast<float>(bx) - x, static_cast<float>(by) - y);
			if (d < least && (among != nullptr ? among->count({ bx, by }) != 0 : m_worldState.freeBlock(bx, by))) {
				least = d;
				best = ska::Point<int>{ bx, by };
			}
		}
	}
	return best;
}

void Storm::heart(const float px, const float py, const bool outdoors, const unsigned int ellapsedTime) {
	m_heartWait += ellapsedTime;
	if (!outdoors || m_burst || m_heartWait < 400 || (!m_heartThere && m_heartWait < 1500) || m_worldState.battleStage() != nullptr || !m_worldState.playerFree()) {
		return;
	}
	m_heartWait = 0;
	const auto [cx, cy] = m_path->center(m_time);
	const auto far = std::hypot(cx - px, cy - py);
	const auto entity = heartEntity();
	if (!entity) {
		// It is there once the player is near, never before their eyes
		if (far > 24.F || (m_heartBorn && far < 6.F) || worldgen::RegionOf(static_cast<int>(cx), static_cast<int>(cy)) == m_home) {
			return;
		}
		// (Where the player can walk to ; on the water, or shut in : anywhere)
		const auto ground = walkable(px, py, 34);
		const auto open = ground.size() > 60;
		m_heartWait = 0;
		const auto place = freeNear(cx, cy, 14, open ? &ground : nullptr);
		if (!place || std::hypot(static_cast<float>(place->x) - px, static_cast<float>(place->y) - py) < 4.F) {
			// (Not at each try : a search)
			return;
		}
		const auto level = std::max(2, m_worldState.zoneLevel());
		const auto roll = static_cast<ska::Integer>(m_random() % 100);
		const auto species = ask("heart", { level, roll }, 81);
		const auto born = m_worldState.wildlife().createWild(species, std::min(100, level + m_worldState.getBattleRules().gradeLevel("alpha")), 1, Bearing("passive", Grade::Alpha, HeartPack), *place, std::nullopt);
		if (m_entityManager.hasComponent<GridMovementComponent>(born)) {
			auto& grid = m_entityManager.getComponent<GridMovementComponent>(born);
			grid.mode = GridMovementComponent::Mode::Path;
			grid.stepTime = 420;
		}
		// Its guards (not again)
		if (!m_heartBorn) {
			for (auto k = 0; k < 2; k++) {
				if (const auto beside = freeNear(static_cast<float>(place->x + (k == 0 ? -2 : 2)), static_cast<float>(place->y), 2)) {
					const auto guard = ask("wave", { 2, level, static_cast<ska::Integer>(m_random() % 100) }, 81);
					m_worldState.wildlife().createWild(guard, std::min(100, level + 2), 1, Bearing("aggressive", Grade::Ordinary, HeartPack), *beside, std::nullopt);
				}
			}
		}
		m_heartBorn = true;
		SLOG(ska::LogLevel::Info) << "Storm : its heart, " << species << ", at " << place->x << " " << place->y;
		return;
	}
	// It goes with its storm, a step when it is behind
	auto& position = m_entityManager.getComponent<ska::PositionComponent>(*entity);
	const auto hx = static_cast<int>(std::lround(static_cast<float>(position.x) / units::BlockLength)), hy = static_cast<int>(std::lround(static_cast<float>(position.y) / units::BlockLength));
	const auto dx = cx - static_cast<float>(hx), dy = cy - static_cast<float>(hy);
	// (Left behind, something in its way : elsewhere, when nobody sees it)
	if (std::hypot(dx, dy) > 12.F && std::hypot(static_cast<float>(hx) - px, static_cast<float>(hy) - py) > sight() + 2.F) {
		if (const auto place = freeNear(cx, cy, 5); place && std::hypot(static_cast<float>(place->x) - px, static_cast<float>(place->y) - py) > sight() + 2.F) {
			CustomEntityManager::place(m_entityManager, m_worldState.getSpace(), *entity, { static_cast<float>(place->x) * units::BlockLength, static_cast<float>(place->y) * units::BlockLength });
		}
		return;
	}
	if (!m_entityManager.hasComponent<GridMovementComponent>(*entity)) {
		return;
	}
	auto& grid = m_entityManager.getComponent<GridMovementComponent>(*entity);
	if (grid.stepping || grid.forcedSteps > 0) {
		return;
	}
	grid.path.clear();
	grid.pathIndex = 0;
	if (std::max(std::abs(dx), std::abs(dy)) < 1.5F) {
		return;
	}
	// (0 : down, 1 : right, 2 : up, 3 : left ; the long way, or the other when it is not free)
	const auto alongX = dx > 0.F ? 1 : 3, alongY = dy > 0.F ? 0 : 2;
	const auto first = std::abs(dx) > std::abs(dy) ? alongX : alongY;
	const auto open = [&](const int direction) {
		const int stepX[] = { 0, 1, 0, -1 }, stepY[] = { 1, 0, -1, 0 };
		return m_worldState.freeBlock(hx + stepX[direction], hy + stepY[direction]);
	};
	const auto direction = open(first) ? first : (first == alongX ? alongY : alongX);
	if (open(direction)) {
		grid.path.push_back(direction);
		grid.wait = 0;
	}
}

// A fight with the heart (touched, or come with one of its guards) : won, it bursts
void Storm::fight() {
	if (m_burst || !m_heartBorn) {
		return;
	}
	if (m_worldState.battleStage() != nullptr) {
		const auto entity = heartEntity();
		if (m_fought == 0 && m_worldState.battleStage()->phase() != BattlePhase::Over) {
			// (Come with a guard : set aside during the battle, FightComponent::joined)
			m_fought = !entity ? (m_heartThere ? 2 : 3) : 3;
			if (entity) {
				for (const auto fighter : m_worldState.battleStage()->fighters) {
					m_fought = fighter == *entity ? 1 : m_fought;
				}
				for (const auto member : m_worldState.battleStage()->joined) {
					m_fought = member == *entity ? 1 : m_fought;
				}
			}
		}
		return;
	}
	if (m_fought != 0) {
		const auto fought = m_fought;
		m_fought = 0;
		if ((fought != 3 && m_worldState.lastBattleWon()) || (fought == 1 && !heartEntity())) {
			burst();
			return;
		}
	}
	m_heartThere = heartEntity().has_value();
}

bool Storm::plant(const float x, const float y) {
	if (!m_path || m_burst || m_ring == 0 || m_rodUsed) {
		return false;
	}
	m_rodX = x;
	m_rodY = y;
	m_rodLeft = RodTime;
	m_rodUsed = true;
	// (Those announced already)
	for (auto& s : m_strikes) {
		if (!s.fallen && std::hypot(s.x - x, s.y - y) < RodReach) {
			s.x = x;
			s.y = y;
		}
	}
	SLOG(ska::LogLevel::Info) << "Storm : the rod is planted at " << x << " " << y;
	return true;
}

void Storm::burst() {
	const auto middle = m_path->center(m_time);
	SLOG(ska::LogLevel::Info) << "Storm : its heart is beaten, " << m_drain.held().size() << " cells come back";
	m_burst = true;
	m_strikes.clear();
	m_pulse = 0;
	m_drain.release(middle);
	// It dies away, where it is
	m_path->start = m_time - StormPath::Warning - StormPath::Crossing + StormPath::Fading;
	const auto after = m_path->center(m_time);
	m_path->x += middle.first - after.first;
	m_path->y += middle.second - after.second;
	auto& save = m_worldState.getSaveGame();
	save.setGameVariable("orage_debut", static_cast<int>(m_path->start / 1000));
	save.setGameVariable("orage_x", static_cast<int>(m_path->x));
	save.setGameVariable("orage_y", static_cast<int>(m_path->y));
	scatter(false);
	start({ "burst" });
}

// Those it called run away ; "gone" : the heart and its guards leave with it
void Storm::scatter(const bool gone) {
	for (const auto entity : wild(HeartPack + 1, HeartPack + 10000)) {
		auto& one = m_entityManager.getComponent<WildCreatureComponent>(entity);
		one.attitude = WildCreatureComponent::Attitude::Fearful;
		one.pack = 0;
	}
	for (const auto entity : wild(HeartPack, HeartPack)) {
		if (gone && m_worldState.challenged() != std::optional<ska::EntityId>{ entity }) {
			m_worldState.removeCharacter(entity);
		} else {
			auto& one = m_entityManager.getComponent<WildCreatureComponent>(entity);
			one.attitude = WildCreatureComponent::Attitude::Fearful;
		}
	}
}

// The heart pulses : a ring of light over the land, then a pack out of the fog, from its side
void Storm::waves(const float px, const float py, const unsigned int ellapsedTime) {
	if (m_pulse >= 0) {
		const auto before = m_pulse;
		m_pulse += static_cast<int>(ellapsedTime);
		if (before < PulseTime && m_pulse >= PulseTime) {
			wave(px, py);
		}
		if (m_pulse > PulseTime + 600) {
			m_pulse = -1;
		}
	}
	if (m_ring == 0 || sheltered(px, py)) {
		return;
	}
	m_wave -= static_cast<int>(ellapsedTime);
	if (m_wave > 0) {
		return;
	}
	m_wave = BetweenWaves;
	if (wavesAlive() < MostWild) {
		m_pulse = 0;
	}
}

void Storm::wave(const float px, const float py) {
	const auto [cx, cy] = m_path->center(m_time);
	const auto angle = std::atan2(cy - py, cx - px);
	// 2 at its edge, 3 in its middle, 4 at its heart
	const auto count = std::min(m_ring + 1, MostWild - wavesAlive());
	m_waves++;
	const auto pack = HeartPack + m_waves % 10000 + (m_waves % 10000 == 0 ? 1 : 0);
	const auto level = std::max(2, m_worldState.zoneLevel()) + (m_ring == 1 ? 0 : m_ring == 2 ? 3 : 5);
	auto come = 0;
	const auto ground = walkable(px, py, 13);
	const auto open = ground.size() > 20;
	for (auto k = 0; k < count; k++) {
		// (Out of the fog, or just beyond the screen ; turned a little more when a wall is there)
		for (auto turn = 0; turn < 7; turn++) {
			const auto aside = (static_cast<float>(k) - static_cast<float>(count - 1) / 2.F) * 0.3F + static_cast<float>((turn % 2 == 0 ? 1 : -1) * ((turn + 1) / 2)) * 0.35F;
			const auto away = std::clamp(sight() + 1.5F, 5.F, 11.F);
			const auto place = freeNear(px + std::cos(angle + aside) * away, py + std::sin(angle + aside) * away, 3, open ? &ground : nullptr);
			if (!place || std::hypot(static_cast<float>(place->x) - px, static_cast<float>(place->y) - py) < 3.5F) {
				continue;
			}
			const auto leader = k == 0 && m_waves % 3 == 0;
			const auto species = ask("wave", { m_ring, level, static_cast<ska::Integer>(m_random() % 100) }, 25);
			m_worldState.wildlife().createWild(species, std::min(100, level + (leader ? m_worldState.getBattleRules().gradeLevel("leader") : 0)), 1,
				Bearing("aggressive", leader ? Grade::Leader : Grade::Ordinary, pack), *place, std::nullopt);
			come++;
			break;
		}
	}
	SLOG(ska::LogLevel::Info) << "Storm : a wave, " << come << " of " << count;
}

void Storm::place(const float distance) {
	const auto player = m_worldState.playerPosition();
	if (!player) {
		return;
	}
	begin(player->x / units::BlockLength, player->y / units::BlockLength, 0);
	// (Its middle on the right of the player, going away slowly)
	m_path->start = m_time - StormPath::Warning - 60000;
	m_path->dx = 1.F;
	m_path->dy = 0.F;
	m_path->x = player->x / units::BlockLength + 0.5F + distance + StormPath::Edge - 12.F;
	m_path->y = player->y / units::BlockLength + 0.5F;
	auto& save = m_worldState.getSaveGame();
	save.setGameVariable("orage_debut", static_cast<int>(m_path->start / 1000));
	save.setGameVariable("orage_x", static_cast<int>(m_path->x));
	save.setGameVariable("orage_y", static_cast<int>(m_path->y));
	save.setGameVariable("orage_angle", 0);
}

bool Storm::scene(const int seed) {
	if (m_worldState.battleStage() != nullptr || m_worldState.challenged() || !m_worldState.playerFree() || m_worldState.getFade().running()) {
		return false;
	}
	m_random.seed(static_cast<unsigned int>(std::max(1, seed)));
	ska::NumberUtils::reseed(static_cast<unsigned int>(seed));
	m_distance = 1e6F;
	if (m_path) {
		end();
	}
	m_roads.clear();
	m_wave = FirstWave;
	m_next = 2000;
	m_hurt = 0;
	// (Nothing else walks there)
	for (const auto entity : wild(-2000000000, 2000000000)) {
		m_worldState.removeCharacter(entity);
	}
	return true;
}

float Storm::random() { return std::uniform_real_distribution<float>{ 0.F, 1.F }(m_random); }
