#include "Game/__internalConfig/LoggerConfig.h"
#include "TowerLight.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <fstream>
#include "Core/Draw/Renderer.h"
#include "World/TileWorldLoaderAggregate.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/Charge.h"
#include "../Utils/IDs.h"
#include "../Gameplay/World/WorldState.h"
#include "../Gameplay/Data/SavePaths.h"
#include "../Gameplay/World/Sizes.h"
#include "Base/IO/Assets.h"

TowerLight::TowerLight(WorldState& worldState) :
	m_worldState(worldState) {
}

void TowerLight::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.dungeonKind() == "fleche" && !m_worldState.roof()) {
		read();
		setPriority(ska::TileWorldLoaderAggregate::GroundEffectsPriority);
		drawables.add(*this);
		m_walls.setPriority(ska::DepthPriority - 100);
		drawables.add(m_walls);
		m_puzzles.setPriority(WorldOverlayPriority - 10);
		drawables.add(m_puzzles);
	}
}

void TowerLight::read() {
	const auto map = MapDirectory(m_worldState.getMapName());
	if (map == m_map) {
		return;
	}
	m_map = map;
	auto file = ska::Assets::stream(ska::TileWorldLoaderAggregate::groundPicturesFile(map));
	m_pictures = ska::ReadGroundPictures(file);
	m_coils.clear();
	auto coils = ska::Assets::stream(map + "/coils.txt");
	for (auto coil = Coil{}; coils >> coil.x >> coil.y >> coil.kind;) {
		m_coils.push_back(coil);
	}
	if (m_channels.empty()) {
		m_spark.load("./Menu/tower_spark.png");
		auto paths = ska::Assets::stream("./Menu/tower_paths.txt");
		for (auto line = std::string{}; std::getline(paths, line);) {
			auto in = std::istringstream{ line };
			auto design = 0, large = 0;
			auto channel = Channel{};
			in >> design >> large;
			channel.large = large != 0;
			for (auto p = ska::Point<float>{}; in >> p.x >> p.y;) {
				if (!channel.points.empty()) {
					channel.length += std::hypot(p.x - channel.points.back().x, p.y - channel.points.back().y);
				}
				channel.points.push_back(p);
			}
			m_channels["./Menu/tower_glow_" + std::to_string(design) + ".png"].push_back(std::move(channel));
		}
	}
	const auto floor = std::string{ "tower_floor" };
	for (auto& picture : m_pictures) {
		if (const auto at = picture.image.find(floor); at != std::string::npos) {
			picture.image.replace(at, floor.size(), "tower_glow");
		}
		if (m_glows.count(picture.image) == 0) {
			m_glows[picture.image].load(picture.image);
		}
	}
}

void TowerLight::render(ska::Renderer& renderer) const {
	constexpr auto Block = units::BlockPixels;
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto t = static_cast<float>(m_worldState.roofView().time()) / 1000.F;
	// (A beat, two, a rest : the power comes from far above)
	const auto beat = std::pow(0.5F + 0.5F * std::sin(t * 2.1F), 2.F) * 0.55F + std::pow(0.5F + 0.5F * std::sin(t * 2.1F - 0.9F), 8.F) * 0.35F;
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(255.F * std::min(1.F, 0.38F + beat));
	renderer.setEffect(&effect);
	for (const auto& picture : m_pictures) {
		const auto& glow = m_glows.at(picture.image);
		const auto x = picture.block.x * Block - display.x, y = picture.block.y * Block - display.y;
		if (x < display.w && y < display.h && x + static_cast<int>(glow.getWidth()) > 0 && y + static_cast<int>(glow.getHeight()) > 0) {
			renderer.render(glow, x, y, nullptr, 0., nullptr);
		}
	}
	renderer.setEffect(nullptr);
	for (auto i = std::size_t{ 0 }; i < m_pictures.size(); i++) {
		const auto x = m_pictures[i].block.x * Block - display.x, y = m_pictures[i].block.y * Block - display.y;
		const auto found = m_channels.find(m_pictures[i].image);
		if (found != m_channels.end() && x < display.w && y < display.h && x + 17 * Block > 0 && y + 13 * Block > 0) {
			sparks(renderer, found->second, x, y, static_cast<int>(i));
		}
	}
}

void TowerLight::spark(ska::Renderer& renderer, const float x, const float y, const float scale, const float alpha) const {
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(std::clamp(alpha, 0.F, 1.F) * 255.F);
	effect.scaleX = effect.scaleY = scale;
	effect.anchorBottom = false;
	renderer.setEffect(&effect);
	renderer.render(m_spark, static_cast<int>(x) - static_cast<int>(m_spark.getWidth()) / 2, static_cast<int>(y) - static_cast<int>(m_spark.getHeight()) / 2, nullptr, 0., nullptr);
	renderer.setEffect(nullptr);
}

// A spark a channel, in turn : it runs to the middle, its tail behind it
void TowerLight::sparks(ska::Renderer& renderer, const std::vector<Channel>& channels, const int x, const int y, const int room) const {
	constexpr auto Speed = 360.F, Rest = 900.F;
	const auto t = static_cast<float>(m_worldState.roofView().time()) / 1000.F;
	for (auto i = std::size_t{ 0 }; i < channels.size(); i++) {
		const auto& channel = channels[i];
		const auto ran = std::fmod(t * Speed + static_cast<float>(i * 733 + static_cast<std::size_t>(room) * 311), channel.length + Rest);
		constexpr auto Tail = 14;
		for (auto k = Tail - 1; k >= 0; k--) {
			auto left = ran - static_cast<float>(k) * 5.F;
			if (left < 0.F || left > channel.length) {
				continue;
			}
			for (auto n = std::size_t{ 1 }; n < channel.points.size(); n++) {
				const auto& a = channel.points[n - 1];
				const auto& b = channel.points[n];
				const auto l = std::hypot(b.x - a.x, b.y - a.y);
				if (left <= l || n + 1 == channel.points.size()) {
					const auto u = l <= 0.F ? 0.F : std::min(1.F, left / l);
					const auto size = (channel.large ? 1.15F : 0.8F) * (1.F - 0.05F * static_cast<float>(k));
					spark(renderer, static_cast<float>(x) + a.x + (b.x - a.x) * u, static_cast<float>(y) + a.y + (b.y - a.y) * u, size, 1.F - static_cast<float>(k) / Tail);
					break;
				}
				left -= l;
			}
		}
	}
}

// An arc between two points, never the same ; its glow along it
void TowerLight::arc(ska::Renderer& renderer, const ska::Point<float> a, const ska::Point<float> b, unsigned int seed) const {
	const auto length = std::hypot(b.x - a.x, b.y - a.y);
	const auto steps = std::max(3, static_cast<int>(length / 9.F));
	auto roll = seed;
	auto px = a.x, py = a.y;
	for (auto k = 1; k <= steps; k++) {
		roll = roll * 1103515245U + 12345U;
		const auto u = static_cast<float>(k) / static_cast<float>(steps);
		const auto off = k == steps ? 0.F : static_cast<float>(static_cast<int>((roll >> 16U) % 15U) - 7);
		const auto nx = a.x + (b.x - a.x) * u - (b.y - a.y) / length * off, ny = a.y + (b.y - a.y) * u + (b.x - a.x) / length * off;
		const auto dots = std::max(1, static_cast<int>(std::max(std::abs(nx - px), std::abs(ny - py)) / 2.F));
		for (auto n = 0; n <= dots; n++) {
			const auto t = static_cast<float>(n) / static_cast<float>(dots);
			renderer.drawColorRect(ska::Color(255, 250, 214, 255), ska::Rectangle{ static_cast<int>(px + (nx - px) * t) - 1, static_cast<int>(py + (ny - py) * t) - 1, 3, 3 });
		}
		if (k % 2 == 0) {
			spark(renderer, nx, ny, 0.55F, 0.5F);
		}
		px = nx;
		py = ny;
	}
}

// The spark, from pillar to pillar (Levels/puzzles/spark) ; the charge around the player (World/Charge)
void TowerLight::puzzles(ska::Renderer& renderer) const {
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto time = m_worldState.roofView().time();
	const auto lit = m_worldState.litPillars();
	constexpr auto Jump = 3.F * units::BlockLength;
	for (auto i = std::size_t{ 0 }; i < lit.size(); i++) {
		for (auto j = i + 1; j < lit.size(); j++) {
			// (The squared distances of the puzzle : strictly less than 3 blocks)
			if (std::hypot(lit[i].x - lit[j].x, lit[i].y - lit[j].y) < Jump - 2.F) {
				const auto up = 30.F;
				arc(renderer, { lit[i].x - static_cast<float>(display.x), lit[i].y - up - static_cast<float>(display.y) }, { lit[j].x - static_cast<float>(display.x), lit[j].y - up - static_cast<float>(display.y) },
					(time / 70U) * 2654435761U + static_cast<unsigned int>(i * 97 + j * 31));
			}
		}
	}
	auto& charge = m_worldState.charge();
	const auto player = m_worldState.playerPosition();
	if (charge.left() > 0 && player) {
		const auto left = static_cast<float>(charge.left()) / static_cast<float>(charge.budget());
		const auto x = player->x + 24.F - static_cast<float>(display.x), y = player->y + 12.F - static_cast<float>(display.y);
		const auto beat = 1.F + 0.08F * std::sin(static_cast<float>(time) / (left < 0.3F ? 45.F : 110.F));
		spark(renderer, x, y, (0.8F + 3.0F * left) * beat, 0.55F);
		// (Its lights around : one a tenth of what it holds)
		const auto count = static_cast<int>(std::ceil(left * 10.F));
		for (auto k = 0; k < count; k++) {
			const auto a = static_cast<float>(k) * 6.2831853F / 10.F + static_cast<float>(time) / 380.F;
			spark(renderer, x + std::cos(a) * 38.F, y + std::sin(a) * 22.F, 0.7F, 1.F);
		}
	}
}

void TowerLight::walls(ska::Renderer& renderer) const {
	constexpr auto Block = units::BlockPixels;
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto time = m_worldState.roofView().time();
	for (const auto& coil : m_coils) {
		const auto x = coil.x * Block - display.x, y = coil.y * Block - display.y;
		if (x + Block < 0 || y + Block < 0 || x > display.w || y > display.h) {
			continue;
		}
		const auto own = static_cast<unsigned int>(coil.x * 397 + coil.y * 911);
		if (coil.kind == 3) {
			// (A lamp : it breathes)
			spark(renderer, static_cast<float>(x + 24), static_cast<float>(y + 11), 0.9F, 0.45F + 0.35F * std::sin(static_cast<float>(time + own) / 520.F));
			continue;
		}
		// Two coils : an arc between them, now and then, never the same
		if ((time + own * 7U) % 1900U > 420U) {
			continue;
		}
		auto roll = (time / 60U) * 2654435761U + own;
		spark(renderer, static_cast<float>(x + 20), static_cast<float>(y + 13), 0.8F, 0.7F);
		auto py = 13;
		for (auto k = 0; k <= 12; k += 2) {
			roll = roll * 1103515245U + 12345U;
			const auto ny = 13 + (k == 12 ? 0 : static_cast<int>((roll >> 16U) % 11U) - 5);
			renderer.drawColorRect(ska::Color(255, 252, 224, 255), ska::Rectangle{ x + 14 + k, y + std::min(py, ny), 2, std::abs(ny - py) + 2 });
			py = ny;
		}
	}
}
