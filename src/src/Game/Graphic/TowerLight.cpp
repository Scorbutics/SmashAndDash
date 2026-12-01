#include "Game/__internalConfig/LoggerConfig.h"
#include "TowerLight.h"
#include <cmath>
#include <fstream>
#include "Core/Draw/Renderer.h"
#include "World/TileWorldLoaderAggregate.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/WorldState.h"
#include "../Gameplay/Data/SavePaths.h"

TowerLight::TowerLight(WorldState& worldState) :
	m_worldState(worldState) {
}

void TowerLight::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.dungeonKind() == "fleche" && !m_worldState.roof()) {
		read();
		setPriority(ska::TileWorldLoaderAggregate::GroundEffectsPriority);
		drawables.add(*this);
	}
}

void TowerLight::read() {
	const auto map = MapDirectory(m_worldState.getMapName());
	if (map == m_map) {
		return;
	}
	m_map = map;
	auto file = std::ifstream{ ska::TileWorldLoaderAggregate::groundPicturesFile(map) };
	m_pictures = ska::ReadGroundPictures(file);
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
	constexpr auto Block = 48;
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto t = static_cast<float>(m_worldState.roofView().time()) / 1000.F;
	// (A beat, two, a rest : the power comes from far above)
	const auto beat = std::pow(0.5F + 0.5F * std::sin(t * 2.1F), 2.F) * 0.55F + std::pow(0.5F + 0.5F * std::sin(t * 2.1F - 0.9F), 8.F) * 0.35F;
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(255.F * std::min(1.F, 0.22F + beat));
	renderer.setEffect(&effect);
	for (const auto& picture : m_pictures) {
		const auto& glow = m_glows.at(picture.image);
		const auto x = picture.block.x * Block - display.x, y = picture.block.y * Block - display.y;
		if (x < display.w && y < display.h && x + static_cast<int>(glow.getWidth()) > 0 && y + static_cast<int>(glow.getHeight()) > 0) {
			renderer.render(glow, x, y, nullptr, 0., nullptr);
		}
	}
	renderer.setEffect(nullptr);
}
