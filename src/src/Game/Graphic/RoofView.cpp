#include "Game/__internalConfig/LoggerConfig.h"
#include "RoofView.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/Renderer.h"
#include "Graphic/SDLSurface.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/WorldState.h"
#include "../Utils/IDs.h"
#include "../Gameplay/World/Sizes.h"

namespace {
	// Where the middle of the floor is in the pictures of the crown (tools/render3d/scenes/tower_roof.js)
	constexpr auto CrownX = 408, CrownY = 365;
	// How much what is far slides under the feet of the player
	constexpr auto Slide = 0.10F;
}

RoofView::Layer::Layer(const RoofView& view, const bool front, const int priority) :
	m_view(view),
	m_front(front) {
	setPriority(priority);
}

void RoofView::Layer::render(ska::Renderer& renderer) const {
	m_front ? m_view.front(renderer) : m_view.back(renderer);
}

// (The first of the world, after the shader is set : PaperLook ; the last of it but the mask)
RoofView::RoofView(WorldState& worldState) :
	m_worldState(worldState),
	m_intro(worldState),
	m_sounds(worldState),
	m_back(*this, false, -999999),
	m_front(*this, true, WorldInterfacePriority - 3) {
}

void RoofView::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.roof()) {
		m_sounds.refresh();
		drawables.add(m_back);
		drawables.add(m_front);
		m_intro.graphicUpdate(drawables);
	}
}

void RoofView::cloud(ska::Renderer& renderer, const ska::Texture& texture, const float x, const float y, const float scale, const float alpha) const {
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(std::clamp(alpha, 0.F, 1.F) * 255.F);
	effect.scaleX = effect.scaleY = scale;
	effect.anchorBottom = false;
	renderer.setEffect(&effect);
	renderer.render(texture, static_cast<int>(x) - static_cast<int>(texture.getWidth()) / 2, static_cast<int>(y) - static_cast<int>(texture.getHeight()) / 2, nullptr, 0., nullptr);
	renderer.setEffect(nullptr);
}

// A bolt down to a point : a broken line, opaque
void RoofView::bolt(ska::Renderer& renderer, const float x, const float y, const int seed, const float left) const {
	const auto wide = std::max(1, static_cast<int>(6.F * left));
	auto roll = static_cast<unsigned int>(seed) * 2654435761U + 11U;
	auto bx = x, by = y;
	while (by > -60.F) {
		roll = roll * 1103515245U + 12345U;
		const auto nx = bx + static_cast<float>(static_cast<int>((roll >> 16U) % 91U) - 45), ny = by - 40.F - static_cast<float>((roll >> 8U) % 40U);
		const auto steps = std::max(1, static_cast<int>(std::max(std::abs(nx - bx), std::abs(ny - by)) / 3.F));
		for (auto n = 0; n <= steps; n++) {
			const auto u = static_cast<float>(n) / static_cast<float>(steps);
			renderer.drawColorRect(ska::Color(255, 252, 232, 255), ska::Rectangle{ static_cast<int>(bx + (nx - bx) * u) - wide / 2, static_cast<int>(by + (ny - by) * u) - 2, wide, 5 });
		}
		// (A branch, thinner, down again)
		if (wide > 2 && (roll >> 4U) % 3U == 0U) {
			auto cx = nx, cy = ny;
			const auto way = (roll >> 9U) % 2U == 0U ? 1.F : -1.F;
			for (auto k = 0; k < 4; k++) {
				const auto ex = cx + way * (14.F + static_cast<float>((roll >> (10U + static_cast<unsigned int>(k))) % 16U)), ey = cy + 16.F + static_cast<float>((roll >> (6U + static_cast<unsigned int>(k))) % 14U);
				for (auto n = 0; n <= 12; n++) {
					const auto u = static_cast<float>(n) / 12.F;
					renderer.drawColorRect(ska::Color(244, 240, 226, 255), ska::Rectangle{ static_cast<int>(cx + (ex - cx) * u), static_cast<int>(cy + (ey - cy) * u), k < 2 ? 3 : 2, 3 });
				}
				cx = ex;
				cy = ey;
			}
		}
		bx = nx;
		by = ny;
	}
}

// Where the bolts come : their rings close ; the one of a great bolt, wide, its sparks
void RoofView::rings(ska::Renderer& renderer) const {
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto& bolts = m_worldState.roofView().bolts();
	const auto t = static_cast<float>(m_worldState.roofView().time()) / 1000.F;
	if (bolts.act() == chunks::RoofBolts::Act::Grounding && m_worldState.battleStage() == nullptr) {
		m_intro.hovering(renderer, Roof::MiddleX - static_cast<float>(display.x), Roof::MiddleY - static_cast<float>(display.y), true);
	}
	for (const auto& b : bolts.bolts()) {
		if (b.fallen) {
			continue;
		}
		const auto x = b.x * units::BlockLength - static_cast<float>(display.x), y = b.y * units::BlockLength - static_cast<float>(display.y);
		const auto p = std::clamp(static_cast<float>(b.age) / static_cast<float>(b.announced), 0.F, 1.F);
		const auto great = b.socket >= 0;
		const auto wide = 2.F * units::BlockLength * (great ? chunks::RoofBolts::GreatTouched : chunks::RoofBolts::Touched) / static_cast<float>(std::max(1U, m_ring.getWidth()));
		cloud(renderer, m_ring, x, y, wide * (1.45F - 0.45F * p), 0.45F + 0.55F * p);
		if (!great) {
			continue;
		}
		cloud(renderer, m_ring, x, y, wide, 0.9F);
		cloud(renderer, m_spark, x, y, 5.F * p, bolts.planted() ? 0.75F : 0.45F * p);
		const auto count = 18;
		for (auto k = 0; k < count; k++) {
			const auto a = static_cast<float>(k) * 6.2831853F / count + t * (bolts.planted() ? 4.F : 1.6F);
			const auto r = units::BlockLength * chunks::RoofBolts::GreatTouched * (bolts.planted() ? 1.F - std::fmod(t * 1.4F + static_cast<float>(k) * 0.37F, 1.F) : 1.F);
			cloud(renderer, m_spark, x + std::cos(a) * r, y + std::sin(a) * r * 0.92F, 0.75F, 0.95F);
		}
	}
}

void RoofView::strikes(ska::Renderer& renderer) const {
	const auto& display = m_worldState.getCamera().getDisplay();
	for (const auto& b : m_worldState.roofView().bolts().bolts()) {
		const auto left = 1.F - static_cast<float>(b.age - b.announced) / chunks::RoofBolts::Light;
		if (!b.fallen || left <= 0.F) {
			continue;
		}
		const auto x = b.x * units::BlockLength - static_cast<float>(display.x), y = b.y * units::BlockLength - static_cast<float>(display.y);
		const auto great = b.socket >= 0;
		const auto seed = static_cast<int>(b.x * 3100.F + b.y * 1700.F);
		for (auto k = 0; k < (great ? 4 : 1); k++) {
			bolt(renderer, x + static_cast<float>(k * 7 - (great ? 10 : 0)), y - static_cast<float>((k % 2) * 8), seed + k * 17 + b.age / 90, left);
		}
		cloud(renderer, m_spark, x, y, (great ? 7.F : 2.6F) * (0.6F + 0.4F * left), left);
	}
}

void RoofView::back(ska::Renderer& renderer) const {
	if (!m_loaded) {
		m_ring.load("./Menu/storm_ring.png");
		m_spark.load("./Menu/tower_spark.png");
		m_cloud.load("./Menu/roof_cloud.png");
		m_storm.load("./Menu/roof_storm.png");
		m_crown.load("./Menu/roof_back.png");
		m_parapet.load("./Menu/roof_front.png");
		m_loaded = true;
	}
	const auto& display = m_worldState.getCamera().getDisplay();
	auto& roof = m_worldState.roofView();
	renderer.drawColorRect(ska::Color(168, 182, 204, 255), ska::Rectangle{ 0, 0, display.w, display.h });
	const auto player = m_worldState.playerPosition();
	const auto px = player ? player->x + 24.F - Roof::MiddleX : 0.F, py = player ? player->y + 24.F - Roof::MiddleY : 0.F;
	const auto t = static_cast<float>(roof.time()) / 1000.F;
	const auto mx = Roof::MiddleX - static_cast<float>(display.x), my = Roof::MiddleY - static_cast<float>(display.y);
	if (roof.version() != 0) {
		if (m_shown != roof.version() * 2 + 1) {
			auto surface = ska::SDLSurface{};
			surface.loadFromRgb(roof.picture().rgb.data(), roof.picture().width, roof.picture().height);
			m_land = ska::Texture{};
			m_land.load("roof:" + roof.tower() + ":" + std::to_string(roof.time()), std::move(surface));
			m_shown = roof.version() * 2 + 1;
		}
		// (The foot of the tower is under its shaft : the land is seen from its top)
		const auto w = static_cast<int>(m_land.getWidth()), h = static_cast<int>(m_land.getHeight());
		const auto x = (display.w - w) / 2 - static_cast<int>(px * Slide + 10.F * std::sin(t * 0.21F)), y = (display.h - h) / 2 - static_cast<int>(py * Slide + 6.F * std::sin(t * 0.17F));
		const auto burst = roof.bursting();
		if (burst < 0.F) {
			renderer.render(m_land, x, y, nullptr, 0., nullptr);
		} else {
			// The colours rush back : a circle from the tower, over the land as it was
			if (m_shownBefore != roof.version()) {
				auto surface = ska::SDLSurface{};
				surface.loadFromRgb(roof.before().rgb.data(), roof.before().width, roof.before().height);
				m_landBefore = ska::Texture{};
				m_landBefore.load("roofBefore:" + roof.tower() + ":" + std::to_string(roof.time()), std::move(surface));
				m_shownBefore = roof.version();
			}
			renderer.render(m_landBefore, x, y, nullptr, 0., nullptr);
			const auto u = std::clamp((burst - 700.F) / 3600.F, 0.F, 1.F);
			const auto reach = u * u * (3.F - 2.F * u) * std::hypot(static_cast<float>(w), static_cast<float>(h)) / 2.F * 1.15F;
			constexpr auto Row = 4;
			for (auto row = 0; row < h; row += Row) {
				const auto dy = static_cast<float>(row + Row / 2 - h / 2);
				// (Its edge is wet paint)
				const auto soak = 16.F * std::sin(static_cast<float>(row) * 0.061F) + 11.F * std::sin(static_cast<float>(row) * 0.173F + 1.F) + 5.F * std::sin(static_cast<float>(row) * 0.41F);
				const auto own = reach + soak * std::min(1.F, reach / 120.F);
				if (own <= std::abs(dy)) {
					continue;
				}
				const auto half = std::min(w / 2, static_cast<int>(std::sqrt(own * own - dy * dy)));
				const auto clip = ska::Rectangle{ w / 2 - half, row, 2 * half, std::min(Row, h - row) };
				renderer.render(m_land, x + clip.x, y + clip.y, &clip, 0., nullptr);
			}
		}
	} else {
		m_shown = 0;
	}
	// The lightning far around, behind the tower ; its light on the clouds
	const auto round = static_cast<int>(roof.time() / Roof::Strike);
	const auto lit = roof.lit();
	const auto showing = roof.intro() >= 0.F;
	const auto wind = roof.blown() / 1000.F;

	// The clouds under the roof, around the shaft
	for (auto i = 0; i < 12; i++) {
		const auto near = 0.4F + 0.6F * static_cast<float>((i * 37) % 10) / 10.F;
		const auto span = static_cast<float>(display.w) + 420.F;
		const auto x = std::fmod(static_cast<float>(i * 433) + wind * 26.F * near - px * 0.25F * near + span * 8.F, span) - 210.F;
		const auto y = std::fmod(static_cast<float>(i * 271), static_cast<float>(display.h) * 1.1F) - py * 0.25F * near;
		cloud(renderer, m_cloud, x, y, 0.7F + 0.9F * near, 0.30F + 0.30F * near + 0.3F * lit);
	}
	if (lit > 0.F && !showing) {
		const auto side = round % 2 == 0 ? -1.F : 1.F;
		bolt(renderer, static_cast<float>(display.w) * (0.5F + side * (0.28F + 0.18F * static_cast<float>((round * 37) % 10) / 10.F)), static_cast<float>(display.h) * (0.3F + 0.4F * static_cast<float>((round * 53) % 10) / 10.F), round, lit);
	}
	if (showing) {
		m_intro.below(renderer, mx, my);
	}
	renderer.render(m_crown, static_cast<int>(mx) - CrownX, static_cast<int>(my) - CrownY, nullptr, 0., nullptr);
	if (showing) {
		m_intro.floor(renderer, mx, my);
	}
	if (roof.bolts().act() != chunks::RoofBolts::Act::None && m_worldState.battleStage() == nullptr) {
		rings(renderer);
	}
	// The mist that climbs along the shaft
	for (auto i = 0; i < 7; i++) {
		const auto u = std::fmod(wind * 0.05F + static_cast<float>(i) / 7.F, 1.F);
		cloud(renderer, m_cloud, mx + 190.F * std::sin(static_cast<float>(i) * 2.3F + t * 0.3F), my + 760.F - 330.F * u, 1.3F, 0.75F * std::sin(u * 3.14159F));
	}
}

void RoofView::front(ska::Renderer& renderer) const {
	if (!m_loaded) {
		return;
	}
	const auto& display = m_worldState.getCamera().getDisplay();
	auto& roof = m_worldState.roofView();
	const auto mx = Roof::MiddleX - static_cast<float>(display.x), my = Roof::MiddleY - static_cast<float>(display.y);
	renderer.render(m_parapet, static_cast<int>(mx) - CrownX, static_cast<int>(my) - CrownY, nullptr, 0., nullptr);
	// The eye of the storm : its clouds turn around the tower, two rings, the far one slower
	const auto t = roof.blown() / 1000.F;
	const auto cx = static_cast<float>(display.w) / 2.F, cy = static_cast<float>(display.h) / 2.F;
	// (The burst throws them away)
	const auto away = roof.storm() ? 0.F : roof.bursting() < 0.F ? 1.F : std::min(1.F, roof.bursting() / 2600.F);
	constexpr auto Clouds = 34;
	for (auto i = 0; i < Clouds && (roof.storm() || away < 1.F); i++) {
		const auto outer = i % 2 == 0;
		const auto a = static_cast<float>(i) * 6.2831853F / Clouds * 2.F + t * (outer ? 0.16F : 0.27F);
		const auto r = outer ? 1.06F : 0.86F + 0.05F * std::sin(t * 0.7F + static_cast<float>(i));
		const auto out = r * (1.F + 1.6F * away * away);
		cloud(renderer, m_storm, cx + std::cos(a) * cx * out, cy + std::sin(a) * cy * out, outer ? 2.3F : 1.25F, (outer ? 0.95F : 0.55F) * (1.F - away) * (m_worldState.battleStage() == nullptr ? 1.F : outer ? 0.4F : 0.F));
	}
	if (roof.bolts().act() != chunks::RoofBolts::Act::None && m_worldState.battleStage() == nullptr) {
		strikes(renderer);
	}
	if (roof.bolts().act() == chunks::RoofBolts::Act::Grounding && m_worldState.battleStage() == nullptr) {
		m_intro.hovering(renderer, mx, my, false);
	}
	if (roof.intro() >= 0.F) {
		m_intro.over(renderer, mx, my);
	}
}
