#include "Game/__internalConfig/LoggerConfig.h"
#include "PaletteGauge.h"
#include "../../Audio/Sfx.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "Core/Draw/DrawableContainer.h"
#include "LargeText.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Utils/IDs.h"

PaletteGauge::PaletteGauge(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, WorldInterfacePriority) {
}

std::array<float, 3> PaletteGauge::Socket(const int n, const int i) {
	// (Evenly along the arc of an ellipse around the thumb hole, from its upper left down around its bottom to its right)
	constexpr auto From = 150.F, To = 365.F, Ax = 70.F, Ay = 42.F, Cy = 65.8F;
	constexpr auto Steps = 720;
	const auto point = [](const float d) {
		const auto a = d * 3.14159265F / 180.F;
		return std::array<float, 2>{ 100.F + std::cos(a) * Ax, Cy - std::sin(a) * Ay };
	};
	auto lengths = std::array<float, Steps + 1>{};
	for (auto k = 1; k <= Steps; k++) {
		const auto a = point(From + (To - From) * static_cast<float>(k - 1) / Steps), b = point(From + (To - From) * static_cast<float>(k) / Steps);
		lengths[static_cast<std::size_t>(k)] = lengths[static_cast<std::size_t>(k - 1)] + std::hypot(b[0] - a[0], b[1] - a[1]);
	}
	const auto want = lengths[Steps] * (n == 1 ? 0.5F : static_cast<float>(i) / static_cast<float>(n - 1));
	auto k = 0;
	while (k < Steps && lengths[static_cast<std::size_t>(k + 1)] < want) {
		k++;
	}
	const auto at = point(From + (To - From) * static_cast<float>(k) / Steps);
	return { at[0], at[1], n > 13 ? 8.F : n > 11 ? 9.F : n > 9 ? 10.F : n > 8 ? 11.F : n > 7 ? 12.F : n > 6 ? 13.F : n > 5 ? 14.F : n > 4 ? 16.F : 18.F };
}

void PaletteGauge::refresh(const unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	const auto want = m_worldState.enduranceShown() ? 1.F : 0.F;
	m_shown += (want - m_shown) * std::min(1.F, static_cast<float>(ellapsedTime) * 0.007F);
	if (std::abs(want - m_shown) < 0.01F) {
		m_shown = want;
	}
	// Its sounds : a dab used up, the palette dry (winded, a climb refused), full again
	const auto& endurance = m_worldState.endurance();
	const auto level = endurance.level();
	if (m_level >= 0.F) {
		if (std::floor(level) < std::floor(m_level) && level > 0.F) {
			Sfx::play("palette_dab", 0.6F);
		}
		if ((endurance.winded() && !m_winded) || (endurance.refused() > 0 && m_refused == 0)) {
			Sfx::play("palette_dry", 0.7F);
		}
		if (endurance.full() && level > m_level && m_level < static_cast<float>(endurance.dabs()) - 0.5F && !m_worldState.enduranceSafe()) {
			Sfx::play("palette_refill", 0.5F);
		}
	}
	m_level = level;
	m_winded = endurance.winded();
	m_refused = endurance.refused();
}

void PaletteGauge::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_shown > 0.F && m_worldState.battleStage() == nullptr && !m_worldState.menuOpen()) {
		drawables.add(m_layer);
	}
}

void PaletteGauge::render(Ui::Canvas& canvas) const {
	if (!m_loaded) {
		for (auto n = 3; n <= Endurance::MostDabs; n++) {
			m_boards[static_cast<std::size_t>(n - 3)].load("./Menu/palette/board_" + std::to_string(n) + ".png");
		}
		for (auto k = 0; k < Endurance::MostDabs; k++) {
			m_balls[static_cast<std::size_t>(k)].load("./Menu/palette/ball_" + std::to_string(k) + ".png");
		}
		m_loaded = true;
	}
	const auto& endurance = m_worldState.endurance();
	const auto n = std::clamp(endurance.dabs(), 3, 7);
	const auto screen = m_worldState.getCamera().getScreenSize();
	constexpr auto Margin = 10.F;
	const auto height = static_cast<float>(BoardHeight) * Scale;
	// In the corner of the left hand : the bottom, the top when the pad lies over it ; sliding in from its edge
	const auto top = Ui::PadOverPicture();
	const auto hidden = (1.F - m_shown) * (height + Margin * 2.F);
	const auto refused = static_cast<float>(endurance.refused()) / static_cast<float>(Endurance::RefusedTime);
	const auto shake = std::sin(static_cast<float>(m_time) * 0.06F) * 7.F * refused;
	const auto x = Margin + shake;
	const auto y = top ? Margin - hidden : static_cast<float>(screen.y) - height - Margin + hidden;
	const auto alpha = static_cast<unsigned char>(std::clamp(m_shown * 1.4F, 0.F, 1.F) * 255.F);
	// (An image is scaled around its middle : drawn from where its corner would be unscaled)
	const auto draw = [&](const ska::Texture& image, const float left, const float top, const float scale) {
		const auto w = static_cast<float>(image.getWidth()), h = static_cast<float>(image.getHeight());
		canvas.image(image, static_cast<int>(std::lround(left - w * (1.F - scale) / 2.F)), static_cast<int>(std::lround(top - h * (1.F - scale) / 2.F)), nullptr, scale, alpha);
	};
	draw(m_boards[static_cast<std::size_t>(n - 3)], x, y, Scale);
	// (The dab being used blinks while a climb is refused)
	const auto blinking = refused > 0.F && (m_time / 110) % 2 == 0;
	for (auto i = 0; i < n; i++) {
		const auto left = std::clamp(endurance.level() - static_cast<float>(i), 0.F, 1.F);
		if (left <= 0.02F || (blinking && i == static_cast<int>(endurance.level()))) {
			continue;
		}
		const auto socket = Socket(n, i);
		const auto k = (0.35F + 0.65F * left) * socket[2] / 18.F;
		const auto size = static_cast<float>(BallSize) * k * Scale;
		// (Design units to the picture of the board : (16, 20.3) ; a ball sinks a little as it shrinks)
		const auto bx = x + (socket[0] + 16.F) * Scale - size / 2.F;
		const auto by = y + (socket[1] + 20.3F - (1.F - k) * 2.F) * Scale - size / 2.F;
		draw(m_balls[static_cast<std::size_t>(i)], bx, by, k * Scale);
	}
}
