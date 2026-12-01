#include "Game/__internalConfig/LoggerConfig.h"
#include "StormAir.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/World/Storm.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/World/WorldStreamer.h"
#include "../../Utils/IDs.h"

namespace {
	constexpr auto Size = static_cast<float>(WorldStreamer::BlockSize);

	float Wrap(const float v, const float size) {
		const auto r = std::fmod(v, size);
		return r < 0.F ? r + size : r;
	}
}

StormAir::StormAir(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, WorldInterfacePriority + 1) {
}

void StormAir::refresh(const unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	auto& storm = m_worldState.storm();
	if (!storm.shown() || storm.distance() > chunks::StormPath::Heard || m_worldState.battleStage() != nullptr) {
		m_fallen = false;
		return;
	}
	const auto play = [this](const float gain) {
		if (m_thunder == nullptr) {
			m_thunder = std::make_unique<ska::SDLSound>("./Sounds/storm_thunder.wav");
		}
		m_thunder->play(gain);
	};
	auto fallen = false;
	for (const auto& s : storm.strikes()) {
		fallen = fallen || (s.fallen && s.age < Storm::Announced + 200);
	}
	if (fallen && !m_fallen) {
		play(0.7F);
	}
	m_fallen = fallen;
	// Far away : it rumbles
	m_rumble += ellapsedTime;
	if (storm.ring() == 0 && m_rumble > 14000) {
		m_rumble = 0;
		play(0.35F * (1.F - storm.distance() / chunks::StormPath::Heard));
	}
}

void StormAir::graphicUpdate(ska::DrawableContainer& drawables) {
	auto& storm = m_worldState.storm();
	if (storm.shown() && storm.distance() < chunks::StormPath::Heard && m_worldState.battleStage() == nullptr && !m_worldState.menuOpen()) {
		drawables.add(m_layer);
	}
}

void StormAir::cloud(Ui::Canvas& canvas, const float zoom) const {
	const auto center = m_worldState.storm().center();
	if (!center) {
		return;
	}
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto w = static_cast<float>(screen.x), h = static_cast<float>(screen.y);
	const auto dx = (center->first * Size - static_cast<float>(camera.x)) * zoom - w / 2.F;
	const auto dy = (center->second * Size - static_cast<float>(camera.y)) * zoom - h / 2.F;
	constexpr auto Margin = 52.F;
	const auto k = std::min({ 1.F, (w / 2.F - Margin) / std::max(1.F, std::abs(dx)), (h / 2.F - Margin) / std::max(1.F, std::abs(dy)) });
	// (It flickers : the lightning in it)
	const auto flicker = std::sin(static_cast<float>(m_time) / 130.F) * std::sin(static_cast<float>(m_time) / 710.F);
	const auto near = 1.F - m_worldState.storm().distance() / chunks::StormPath::Heard;
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(255.F * std::clamp(0.35F + 0.5F * near + 0.2F * flicker, 0.F, 1.F));
	effect.scaleX = effect.scaleY = 0.7F + 0.3F * near;
	effect.anchorBottom = false;
	auto& renderer = canvas.renderer();
	renderer.setEffect(&effect);
	renderer.render(m_cloud, static_cast<int>(w / 2.F + dx * k) - static_cast<int>(m_cloud.getWidth()) / 2, static_cast<int>(h / 2.F + dy * k) - static_cast<int>(m_cloud.getHeight()) / 2, nullptr, 0., nullptr);
	renderer.setEffect(nullptr);
}

void StormAir::render(Ui::Canvas& canvas) const {
	if (!m_loaded) {
		m_ring.load("./Menu/storm_ring.png");
		m_cloud.load("./Menu/storm_cloud.png");
		m_loaded = true;
	}
	auto& storm = m_worldState.storm();
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto zoom = static_cast<float>(screen.x) / static_cast<float>(std::max(1, camera.w));
	const auto t = static_cast<float>(m_time) / 1000.F;
	// The rain, strokes of ink, slanted
	const auto w = static_cast<float>(screen.x) + 60.F, h = static_cast<float>(screen.y) + 60.F;
	const auto drops = static_cast<int>(60.F * storm.fog());
	for (auto i = 0; i < drops; i++) {
		const auto near = 0.6F + 0.4F * static_cast<float>((i * 37) % 10) / 10.F;
		const auto x = Wrap(static_cast<float>(i * 179) - t * 150.F * near - static_cast<float>(camera.x % 100000) * near, w) - 30.F;
		const auto y = Wrap(static_cast<float>(i * 97) + t * 780.F * near - static_cast<float>(camera.y % 100000) * near, h) - 30.F;
		const auto color = ska::Color{ 150, 160, 190, static_cast<unsigned char>(120.F * near) };
		for (auto k = 0; k < 3; k++) {
			canvas.fill(color, ska::Rectangle{ static_cast<int>(x) - k * 2, static_cast<int>(y) + k * 7, 2, 8 });
		}
	}
	if (storm.ring() == 0) {
		cloud(canvas, zoom);
	}
	// The heart : the colours it holds turn around it
	if (const auto at = storm.heartAt()) {
		const auto hx = (at->first + Size / 2.F - static_cast<float>(camera.x)) * zoom, hy = (at->second + Size / 4.F - static_cast<float>(camera.y)) * zoom;
		const ska::Color tones[] = { { 94, 166, 78, 230 }, { 206, 76, 60, 230 }, { 84, 132, 206, 230 }, { 222, 168, 66, 230 }, { 236, 226, 190, 230 } };
		const auto count = std::clamp(static_cast<int>(storm.held().size()) / 60, 5, 20);
		for (auto i = 0; i < count; i++) {
			const auto a = t * (1.1F + 0.05F * static_cast<float>(i % 4)) + static_cast<float>(i) * 6.2831853F / static_cast<float>(count);
			const auto r = (34.F + 9.F * std::sin(t * 2.F + static_cast<float>(i) * 1.9F)) * zoom;
			// (A drop : a glow, rounded by its rows)
			const auto dx = static_cast<int>(hx + std::cos(a) * r), dy = static_cast<int>(hy + std::sin(a) * r * 0.6F);
			auto glow = tones[i % 5];
			glow.a = 45;
			for (auto row = -7; row <= 7; row += 2) {
				const auto half = static_cast<int>(std::sqrt(static_cast<float>(64 - row * row)));
				canvas.fill(glow, ska::Rectangle{ dx - half, dy + row, 2 * half, 2 });
			}
			for (auto row = -4; row < 4; row += 2) {
				const auto half = row == -4 || row == 2 ? 2 : 4;
				canvas.fill(tones[i % 5], ska::Rectangle{ dx - half, dy + row, 2 * half, 2 });
			}
		}
	}
	// Its pulse : a ring of light over the land, from it (its burst : of all the colours)
	if (const auto center = storm.center(); center && storm.pulse() >= 0) {
		const auto r = static_cast<float>(storm.pulse()) / 1000.F * 26.F * Size * zoom;
		const auto hx = (center->first * Size - static_cast<float>(camera.x)) * zoom, hy = (center->second * Size - static_cast<float>(camera.y)) * zoom;
		constexpr auto Points = 240;
		for (auto i = 0; i < Points; i++) {
			const auto a = static_cast<float>(i) * 6.2831853F / Points;
			const auto x = static_cast<int>(hx + std::cos(a) * r), y = static_cast<int>(hy + std::sin(a) * r * 0.7F);
			if (x > -20 && y > -20 && x < screen.x + 20 && y < screen.y + 20) {
				canvas.fill(ska::Color{ 255, 244, 190, 170 }, ska::Rectangle{ x - 4, y - 3, 9, 6 });
			}
		}
	}
	auto& renderer = canvas.renderer();
	for (const auto& s : storm.strikes()) {
		const auto x = (s.x * Size - static_cast<float>(camera.x)) * zoom, y = (s.y * Size - static_cast<float>(camera.y)) * zoom;
		const auto p = std::clamp(static_cast<float>(s.age) / Storm::Announced, 0.F, 1.F);
		// The ring closes on where it falls
		if (!s.fallen) {
			auto effect = ska::RenderEffect{};
			effect.alpha = static_cast<unsigned char>(110.F + 145.F * p);
			effect.scaleX = effect.scaleY = zoom * (1.7F - 0.7F * p);
			effect.anchorBottom = false;
			renderer.setEffect(&effect);
			renderer.render(m_ring, static_cast<int>(x) - static_cast<int>(m_ring.getWidth()) / 2, static_cast<int>(y) - static_cast<int>(m_ring.getHeight()) / 2, nullptr, 0., nullptr);
			renderer.setEffect(nullptr);
			continue;
		}
		const auto left = 1.F - static_cast<float>(s.age - Storm::Announced) / Storm::Light;
		if (left <= 0.F) {
			continue;
		}
		// The bolt : a broken line down to the ground, its breaks its own, a branch
		const auto alpha = static_cast<unsigned char>(255.F * left);
		const auto line = [&](float x0, float y0, float x1, float y1, int wide) {
			const auto steps = std::max(1, static_cast<int>(std::max(std::abs(x1 - x0), std::abs(y1 - y0)) / 3.F));
			for (auto n = 0; n <= steps; n++) {
				const auto u = static_cast<float>(n) / static_cast<float>(steps);
				const auto lx = static_cast<int>(x0 + (x1 - x0) * u), ly = static_cast<int>(y0 + (y1 - y0) * u);
				canvas.fill(ska::Color{ 190, 205, 255, static_cast<unsigned char>(alpha / 5) }, ska::Rectangle{ lx - wide - 2, ly - 2, 2 * wide + 4, 5 });
				canvas.fill(ska::Color{ 255, 253, 240, alpha }, ska::Rectangle{ lx - wide / 2, ly - 2, wide, 5 });
			}
		};
		auto bx = x, by = y;
		auto seed = static_cast<unsigned int>(std::abs(s.x * 3100.F + s.y * 1700.F));
		for (auto k = 0; by > -40.F; k++) {
			seed = seed * 1103515245U + 12345U;
			const auto nx = bx + static_cast<float>(static_cast<int>((seed >> 16) % 71) - 35), ny = by - 34.F - static_cast<float>((seed >> 8) % 30);
			line(bx, by, nx, ny, 3 + std::min(k, 3));
			if (k % 3 == 1) {
				line(nx, ny, nx + static_cast<float>(static_cast<int>((seed >> 20) % 81) - 40), ny + 46.F, 2);
			}
			bx = nx;
			by = ny;
		}
	}
}
