#include "Game/__internalConfig/LoggerConfig.h"
#include "SeasonAir.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/World/Storm.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Utils/IDs.h"

SeasonAir::SeasonAir(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, WorldInterfacePriority + 1) {
}

void SeasonAir::refresh(const unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	const auto season = m_worldState.season();
	const auto shown = season == m_season && season >= 0 && season != 1 && m_worldState.storm().fog() < 0.3F;
	m_amount = std::clamp(m_amount + (shown ? 1.F : -1.F) * static_cast<float>(ellapsedTime) / 1500.F, 0.F, 1.F);
	if (m_amount <= 0.F) {
		m_season = season;
	}
}

void SeasonAir::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_amount > 0.F && m_worldState.battleStage() == nullptr) {
		drawables.add(m_layer);
	}
}

void SeasonAir::render(Ui::Canvas& canvas) const {
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto count = m_season == 3 ? 70 : 22;
	const auto t = static_cast<float>(m_time) / 1000.F;
	for (auto i = 0; i < count; i++) {
		// Each one falls at its pace and sways ; it stays with the world when the camera moves (nearer ones faster)
		const auto near = 0.6F + 0.4F * static_cast<float>((i * 37) % 10) / 10.F;
		const auto wrap = [](float v, float size) { const auto r = std::fmod(v, size); return r < 0.F ? r + size : r; };
		const auto w = static_cast<float>(screen.x) + 40.F;
		const auto h = static_cast<float>(screen.y) + 40.F;
		const auto fall = m_season == 3 ? 46.F : 34.F;
		const auto x = wrap(static_cast<float>(i * 179) + t * 14.F * near + std::sin(t * 1.3F + static_cast<float>(i)) * 22.F - static_cast<float>(camera.x % 100000) * near, w) - 20.F;
		const auto y = wrap(static_cast<float>(i * 97) + t * fall * near - static_cast<float>(camera.y % 100000) * near, h) - 20.F;
		const auto alpha = static_cast<unsigned char>(215.F * m_amount * near);
		const auto px = static_cast<int>(x);
		const auto py = static_cast<int>(y);
		// (Turning : its width changes)
		const auto turn = std::abs(std::sin(t * 2.1F + static_cast<float>(i) * 1.7F));
		if (m_season == 3) {
			const auto size = 2 + (i % 3);
			canvas.fill(ska::Color{ 250, 252, 255, alpha }, ska::Rectangle{ px, py, size, size });
		} else {
			const auto colour = m_season == 0 ? ska::Color{ 250, static_cast<unsigned char>(176 + (i * 13) % 50), 204, alpha }
				: ska::Color{ static_cast<unsigned char>(200 + (i * 17) % 50), static_cast<unsigned char>(96 + (i * 29) % 80), 34, alpha };
			const auto wide = 2 + static_cast<int>(6.F * turn * near);
			canvas.fill(colour, ska::Rectangle{ px - wide / 2, py, wide, 3 });
			canvas.fill(colour, ska::Rectangle{ px - wide / 2 + 1, py + 3, std::max(1, wide - 2), 2 });
		}
	}
}
