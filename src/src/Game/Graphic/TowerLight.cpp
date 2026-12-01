#include "Game/__internalConfig/LoggerConfig.h"
#include "TowerLight.h"
#include <cmath>
#include <fstream>
#include "Core/Draw/Renderer.h"
#include "Core/Priorized.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/WorldState.h"
#include "../Gameplay/Data/SavePaths.h"

TowerLight::TowerLight(WorldState& worldState) :
	m_worldState(worldState) {
}

void TowerLight::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.dungeonKind() == "fleche" && !m_worldState.roof()) {
		// (Just over the ground)
		setPriority(ska::DepthPriority - 200);
		drawables.add(*this);
	}
}

void TowerLight::read() const {
	const auto map = MapDirectory(m_worldState.getMapName());
	if (map == m_map) {
		return;
	}
	m_map = map;
	m_rows.clear();
	auto file = std::ifstream{ map + "/floors.txt" };
	for (auto row = std::string{}; std::getline(file, row);) {
		m_rows.push_back(row);
	}
}

void TowerLight::render(ska::Renderer& renderer) const {
	read();
	constexpr auto Block = 48, Columns = 17, Rows = 13;
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto t = static_cast<float>(m_worldState.roofView().time()) / 1000.F;
	// (A beat, two, a rest : the power comes from far above)
	const auto beat = std::pow(0.5F + 0.5F * std::sin(t * 2.1F), 2.F) * 0.55F + std::pow(0.5F + 0.5F * std::sin(t * 2.1F - 0.9F), 8.F) * 0.35F;
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(255.F * std::min(1.F, 0.22F + beat));
	const auto height = static_cast<int>(m_rows.size());
	for (const auto light : { false, true }) {
		renderer.setEffect(light ? &effect : nullptr);
		for (auto y = std::max(0, static_cast<int>(display.y) / Block); y < height && y * Block < display.y + display.h; y++) {
			const auto& row = m_rows[static_cast<std::size_t>(y)];
			const auto width = static_cast<int>(row.size());
			// (By runs of the blocks of a room)
			for (auto x = std::max(0, static_cast<int>(display.x) / Block); x < width && x * Block < display.x + display.w;) {
				const auto from = x;
				const auto k = row[static_cast<std::size_t>(x++)] - 'a';
				if (k < 0 || k >= static_cast<int>(m_designs.size())) {
					continue;
				}
				while (x < width && x / Columns == from / Columns && row[static_cast<std::size_t>(x)] - 'a' == k) {
					x++;
				}
				auto& design = m_designs[static_cast<std::size_t>(k)];
				if (design == nullptr) {
					design = std::make_unique<Design>();
					design->floor.load("./Menu/tower_floor_" + std::to_string(k) + ".png");
					design->glow.load("./Menu/tower_glow_" + std::to_string(k) + ".png");
				}
				const auto clip = ska::Rectangle{ from % Columns * Block, y % Rows * Block, (x - from) * Block, Block };
				renderer.render(light ? design->glow : design->floor, from * Block - display.x, y * Block - display.y, &clip, 0., nullptr);
			}
		}
	}
	renderer.setEffect(nullptr);
}
