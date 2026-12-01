#include "Game/__internalConfig/LoggerConfig.h"
#include "TowerLight.h"
#include <cmath>
#include "Core/Draw/Renderer.h"
#include "Core/Priorized.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/WorldState.h"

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

void TowerLight::render(ska::Renderer& renderer) const {
	if (!m_loaded) {
		m_glow.load("./Menu/tower_glow.png");
		m_loaded = true;
	}
	constexpr auto Block = 48, Columns = 17, Rows = 13;
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto room = m_worldState.roomArea();
	const auto left = room.x / Block / Columns * Columns, top = room.y / Block / Rows * Rows;
	const auto& profile = m_worldState.getWorld().getCollisionProfile();
	const auto t = static_cast<float>(m_worldState.roofView().time()) / 1000.F;
	// (The light where the floor is : by runs of blocks ; a beat, two, a rest : the power comes from far above)
	const auto beat = std::pow(0.5F + 0.5F * std::sin(t * 2.1F), 2.F) * 0.55F + std::pow(0.5F + 0.5F * std::sin(t * 2.1F - 0.9F), 8.F) * 0.35F;
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(255.F * std::min(1.F, 0.22F + beat));
	renderer.setEffect(&effect);
	// (From a room to the next one, both are seen)
	for (auto ry = -1; ry <= 1; ry++) {
		for (auto rx = -1; rx <= 1; rx++) {
			const auto x0 = left + rx * Columns, y0 = top + ry * Rows;
			if (x0 < 0 || y0 < 0 || x0 * Block >= display.x + display.w || (x0 + Columns) * Block <= display.x || y0 * Block >= display.y + display.h || (y0 + Rows) * Block <= display.y) {
				continue;
			}
			for (auto y = 0; y < Rows; y++) {
				auto from = -1;
				for (auto x = 0; x <= Columns; x++) {
					const auto bx = static_cast<std::size_t>(x0 + x), by = static_cast<std::size_t>(y0 + y);
					const auto floor = x < Columns && bx < m_worldState.getWorld().getBlocksX() && by < m_worldState.getWorld().getBlocksY() && profile.getBlock(0, bx, by) != nullptr && !profile.collide(1, bx, by);
					if (floor && from < 0) {
						from = x;
					} else if (!floor && from >= 0) {
						const auto clip = ska::Rectangle{ from * Block, y * Block, (x - from) * Block, Block };
						renderer.render(m_glow, (x0 + from) * Block - display.x, (y0 + y) * Block - display.y, &clip, 0., nullptr);
						from = -1;
					}
				}
			}
		}
	}
	renderer.setEffect(nullptr);
}
