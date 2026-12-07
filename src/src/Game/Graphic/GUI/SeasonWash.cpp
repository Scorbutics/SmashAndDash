#include "Game/__internalConfig/LoggerConfig.h"
#include "SeasonWash.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Graphic/System/CameraSystem.h"
#include "Theme.h"
#include "../../Utils/IDs.h"

namespace {
	// The colour of a season (the theme) ; -1 : the run (the first Croquis)
	ska::Color Colour(int season) {
		switch (season) {
		case 0: return Theme::color("season.spring");
		case 1: return Theme::color("season.summer");
		case 2: return Theme::color("season.autumn");
		case 3: return Theme::color("season.winter");
		default: return Theme::color("season.run");
		}
	}
}

SeasonWash::SeasonWash(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY - 1) {
}

void SeasonWash::refresh(unsigned int ellapsedTime) {
	for (const auto& wash : m_worldState.takeWashes()) {
		m_wash = wash;
		m_age = 0;
	}
	if (!m_wash.has_value()) {
		return;
	}
	m_age += ellapsedTime;
	if (m_age >= Spread + Stay + Dry) {
		m_wash.reset();
	}
}

void SeasonWash::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_wash.has_value()) {
		drawables.add(m_layer);
	}
}

void SeasonWash::render(Ui::Canvas& canvas) const {
	if (!m_wash.has_value()) {
		return;
	}
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto zoom = static_cast<float>(screen.x) / static_cast<float>(std::max(1, camera.w));
	const auto x = (m_wash->at.x - static_cast<float>(camera.x)) * zoom;
	const auto y = (m_wash->at.y - static_cast<float>(camera.y)) * zoom;
	// It spreads (eased out) until it covers the farthest corner of the screen
	const auto far = std::max({ std::hypot(x, y), std::hypot(static_cast<float>(screen.x) - x, y), std::hypot(x, static_cast<float>(screen.y) - y),
		std::hypot(static_cast<float>(screen.x) - x, static_cast<float>(screen.y) - y) });
	const auto spread = std::min(1.F, static_cast<float>(m_age) / Spread);
	const auto eased = 1.F - (1.F - spread) * (1.F - spread) * (1.F - spread);
	// (The blot fills 84 % of its picture : its radius is 0.42 of its size)
	const auto size = 48.F + (far / 0.42F - 48.F) * eased;
	const auto dry = m_age <= Spread + Stay ? 0.F : static_cast<float>(m_age - Spread - Stay) / Dry;
	const auto alpha = static_cast<unsigned char>(std::clamp(150.F * std::min(1.F, static_cast<float>(m_age) / 250.F) * (1.F - dry), 0.F, 255.F));
	const auto half = static_cast<int>(size / 2.F);
	canvas.stretch("bloom", ska::Rectangle{ static_cast<int>(x) - half, static_cast<int>(y) - half, 2 * half, 2 * half }, Colour(m_wash->season), alpha);
}
