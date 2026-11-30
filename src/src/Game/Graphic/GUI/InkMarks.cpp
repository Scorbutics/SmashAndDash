#include "Game/__internalConfig/LoggerConfig.h"
#include "InkMarks.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/CustomEntityManager.h"
#include "../../Gameplay/World/ChunkOwnedComponent.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/World/WorldStreamer.h"
#include "../../Utils/IDs.h"

InkMarks::InkMarks(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, WorldInterfacePriority) {
}

void InkMarks::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.painted() != nullptr && m_worldState.battleStage() == nullptr && !m_worldState.menuOpen()) {
		drawables.add(m_layer);
	}
}

void InkMarks::render(Ui::Canvas& canvas) const {
	const auto* painted = m_worldState.painted();
	if (painted == nullptr) {
		return;
	}
	if (!m_loaded) {
		m_image.load("./Menu/ink.png");
		m_loaded = true;
	}
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto zoom = static_cast<float>(screen.x) / static_cast<float>(std::max(1, camera.w));
	constexpr auto Size = static_cast<float>(WorldStreamer::BlockSize);
	for (const auto& [name, at] : m_worldState.charactersNamed("encre_")) {
		const auto colours = painted->at(at.x / Size + 0.5F, at.y / Size + 0.5F);
		const auto breath = 0.75F + 0.25F * std::sin(static_cast<float>(m_time) / 420.F + at.x);
		auto mx = (at.x + Size / 2.F - static_cast<float>(camera.x)) * zoom;
		auto my = (at.y + Size / 2.F - static_cast<float>(camera.y)) * zoom;
		const auto w = static_cast<float>(screen.x), h = static_cast<float>(screen.y);
		const auto steps = std::hypot(mx - w / 2.F, my - h / 2.F) / (zoom * Size);
		if (steps > Sight) {
			continue;
		}
		// Out of the screen : on its edge, its way, stronger nearer
		const auto out = mx < 0.F || my < 0.F || mx > w || my > h;
		auto alpha = (1.F - 0.6F * colours) * breath;
		auto scale = 1.F + 0.05F * std::sin(static_cast<float>(m_time) / 300.F);
		if (out) {
			constexpr auto Margin = 44.F;
			const auto dx = mx - w / 2.F, dy = my - h / 2.F;
			const auto k = std::min((w / 2.F - Margin) / std::max(1.F, std::abs(dx)), (h / 2.F - Margin) / std::max(1.F, std::abs(dy)));
			mx = w / 2.F + dx * k;
			my = h / 2.F + dy * k;
			alpha = (0.85F - 0.45F * steps / Sight) * breath;
			scale *= 0.6F;
		}
		auto effect = ska::RenderEffect{};
		effect.alpha = static_cast<unsigned char>(std::clamp(alpha, 0.F, 1.F) * 255.F);
		effect.scaleX = effect.scaleY = zoom * scale;
		effect.anchorBottom = false;
		const auto x = mx - static_cast<float>(m_image.getWidth()) / 2.F;
		const auto y = my - static_cast<float>(m_image.getHeight()) / 2.F;
		auto& renderer = canvas.renderer();
		renderer.setEffect(&effect);
		renderer.render(m_image, static_cast<int>(x), static_cast<int>(y), nullptr, 0., nullptr);
		renderer.setEffect(nullptr);
	}
}
