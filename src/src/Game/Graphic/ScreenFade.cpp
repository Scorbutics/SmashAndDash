#include <algorithm>
#include <climits>
#include <string>
#include <SDL3/SDL.h>
#include "ScreenFade.h"
#include "Core/Draw/Renderer.h"
#include "GUI/Canvas.h"
#include "GUI/Theme.h"

ScreenFade::ScreenFade() {
	// Over the interface too (the mouse cursor excepted)
	setPriority(INT_MAX - 1);
}

namespace {
	// A wait shorter than this says nothing
	constexpr auto QuietWait = 400U;
}

bool ScreenFade::start(std::function<void()> atBlack, std::function<bool()> ready) {
	if (m_phase != Phase::None) {
		return false;
	}
	m_phase = Phase::Out;
	m_time = 0;
	m_atBlack = std::move(atBlack);
	m_ready = std::move(ready);
	m_waited = 0;
	return true;
}

void ScreenFade::update(unsigned int ellapsedTime) {
	if (m_phase == Phase::None) {
		m_darkness = 0.F;
		return;
	}
	// A long frame (ex : the loading of a map) does not skip the transition
	m_time += std::min(ellapsedTime, 40u);
	switch (m_phase) {
	case Phase::Out:
		m_darkness = std::min(1.F, static_cast<float>(m_time) / static_cast<float>(OutDuration));
		if (m_time >= OutDuration) {
			m_darkness = 1.F;
			if (m_ready && !m_ready()) {
				m_waited += ellapsedTime;
				break;
			}
			m_ready = nullptr;
			m_waited = 0;
			m_phase = Phase::Black;
			m_time = 0;
			auto action = std::move(m_atBlack);
			m_atBlack = nullptr;
			if (action) {
				action();
			}
		}
		break;
	case Phase::Black:
		m_darkness = 1.F;
		if (m_time >= BlackDuration) {
			m_phase = Phase::In;
			m_time = 0;
		}
		break;
	case Phase::In:
		m_darkness = 1.F - std::min(1.F, static_cast<float>(m_time) / static_cast<float>(InDuration));
		if (m_time >= InDuration) {
			m_darkness = 0.F;
			m_phase = Phase::None;
		}
		break;
	default:
		break;
	}
}

void ScreenFade::render(ska::Renderer& renderer) const {
	if (m_darkness <= 0.F) {
		return;
	}
	renderer.setRenderDrawBlendMode(SDL_BLENDMODE_BLEND);
	const auto alpha = static_cast<uint8_t>(std::clamp(m_darkness, 0.F, 1.F) * 255.F);
	renderer.drawColorRect(Theme::color("black", alpha), ska::Rectangle{ 0, 0, m_screenSize.x, m_screenSize.y });
	renderer.setRenderDrawBlendMode(SDL_BLENDMODE_NONE);
	if (m_waited > QuietWait) {
		auto style = Ui::TextStyle{};
		style.size = 25;
		style.font = 1;
		style.color = Theme::color("paper.sheet");
		Ui::Canvas{ renderer }.text("Le monde se dessine" + std::string(1 + m_waited / 400 % 3, '.'), style, m_screenSize.x / 2, m_screenSize.y / 2 - 16, Ui::Align::Center);
	}
}
