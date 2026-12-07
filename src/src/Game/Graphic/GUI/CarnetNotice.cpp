#include "Game/__internalConfig/LoggerConfig.h"
#include "CarnetNotice.h"
#include <algorithm>
#include "Base/IO/Readers/IniReader.h"
#include "Core/Draw/DrawableContainer.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Utils/IDs.h"

CarnetNotice::CarnetNotice(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 2),
	m_piece(worldState, "./Data/Ui/hud/notice.miniska") {
}

void CarnetNotice::refresh(unsigned int ellapsedTime) {
	for (auto& news : m_worldState.takeCarnetNews()) {
		m_waiting.push_back(news);
	}
	// (Not during a battle, nor over the menu : it waits)
	if (m_worldState.battleStage() != nullptr || m_worldState.menuOpen()) {
		return;
	}
	m_age += ellapsedTime;
	if (m_shown.has_value() && m_age < Shown) {
		return;
	}
	m_shown.reset();
	if (m_waiting.empty()) {
		return;
	}
	m_shown = m_waiting.front();
	m_waiting.pop_front();
	m_age = 0;
	m_worldState.jingle("carnet");
	const auto species = m_shown->first;
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(species) + ".ini" };
	m_name = data.exists("Description name") ? data.get<std::string>("Description name") : "?";
	m_piece.clear();
}

void CarnetNotice::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_shown.has_value() && m_worldState.battleStage() == nullptr && !m_worldState.menuOpen()) {
		if (!m_piece.built() || m_piece.stale()) {
			const auto stage = m_shown->second == Carnet::Stage::Seen ? 1L : (m_shown->second == Carnet::Stage::Fought ? 2L : 3L);
			m_piece.begin();
			m_piece.call("build", { ska::NodeValue{ static_cast<ska::Integer>(m_shown->first) }, ska::NodeValue{ std::make_shared<std::string>(m_name) }, ska::NodeValue{ static_cast<ska::Integer>(stage) } });
		}
		drawables.add(m_layer);
	}
}

void CarnetNotice::render(Ui::Canvas& canvas) const {
	if (!m_shown.has_value()) {
		return;
	}
	const auto fadeIn = std::min(1.F, static_cast<float>(m_age) / Fade);
	const auto fadeOut = std::min(1.F, static_cast<float>(Shown - std::min(Shown, m_age)) / Fade);
	const auto alpha = static_cast<unsigned char>(255.F * std::min(fadeIn, fadeOut));
	// It slides in from the right
	m_piece.render(canvas, m_age, alpha, static_cast<int>(40.F * (1.F - fadeIn)), 0);
}
