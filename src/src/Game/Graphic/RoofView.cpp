#include "Game/__internalConfig/LoggerConfig.h"
#include "RoofView.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/Renderer.h"
#include "Graphic/SDLSurface.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/WorldState.h"

RoofView::RoofView(WorldState& worldState) :
	m_worldState(worldState) {
	// (The first of the world, after the shader is set : PaperLook)
	setPriority(-999999);
}

void RoofView::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.roof()) {
		drawables.add(*this);
	}
}

void RoofView::render(ska::Renderer& renderer) const {
	const auto& display = m_worldState.getCamera().getDisplay();
	renderer.drawColorRect(ska::Color(188, 200, 214, 255), ska::Rectangle{ 0, 0, display.w, display.h });
	auto& roof = m_worldState.roofView();
	if (roof.version() == 0) {
		return;
	}
	if (m_shown != roof.version()) {
		auto surface = ska::SDLSurface{};
		surface.loadFromRgb(roof.picture().rgb.data(), roof.picture().width, roof.picture().height);
		m_land = ska::Texture{};
		m_land.load("roof:" + roof.tower() + ":" + std::to_string(roof.version()), std::move(surface));
		m_shown = roof.version();
	}
	if (!m_loaded) {
		m_cloud.load("./Menu/roof_cloud.png");
		m_loaded = true;
	}
	// The land slides a little under the feet
	const auto player = m_worldState.playerPosition();
	const auto px = player ? player->x - 8.F * 48.F : 0.F, py = player ? player->y - 6.F * 48.F : 0.F;
	const auto t = static_cast<float>(roof.time()) / 1000.F;
	const auto w = static_cast<int>(m_land.getWidth()), h = static_cast<int>(m_land.getHeight());
	const auto x = (display.w - w) / 2 - static_cast<int>(px * 0.16F + 14.F * std::sin(t * 0.21F)), y = (display.h - h) / 2 - static_cast<int>(py * 0.16F + 9.F * std::sin(t * 0.17F));
	renderer.render(m_land, x, y, nullptr, 0., nullptr);
	// The clouds that pass between (the alpha of the world stays at 255 : no veil drawn over it, the haze is in the picture)
	const auto cw = static_cast<int>(m_cloud.getWidth()), ch = static_cast<int>(m_cloud.getHeight());
	for (auto i = 0; i < 7; i++) {
		const auto near = 0.5F + 0.5F * static_cast<float>((i * 37) % 10) / 10.F;
		const auto span = static_cast<float>(display.w + cw);
		const auto cx = std::fmod(static_cast<float>(i * 433) + t * 16.F * near - px * 0.3F * near + span * 4.F, span) - static_cast<float>(cw);
		const auto cy = static_cast<float>((i * 191) % std::max(1, display.h + ch)) - static_cast<float>(ch) / 2.F - py * 0.3F * near;
		auto effect = ska::RenderEffect{};
		effect.alpha = static_cast<unsigned char>(150.F * near);
		effect.scaleX = effect.scaleY = 0.7F + 0.6F * near;
		effect.anchorBottom = false;
		renderer.setEffect(&effect);
		renderer.render(m_cloud, static_cast<int>(cx), static_cast<int>(cy), nullptr, 0., nullptr);
		renderer.setEffect(nullptr);
	}
}
