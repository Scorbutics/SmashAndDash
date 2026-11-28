#include "Game/__internalConfig/LoggerConfig.h"
#include "CarnetNotice.h"
#include <algorithm>
#include <fstream>
#include "Base/IO/Readers/IniReader.h"
#include "Core/Draw/DrawableContainer.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Utils/IDs.h"

CarnetNotice::CarnetNotice(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 2) {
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
	const auto [species, stage] = *m_shown;
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(species) + ".ini" };
	m_name = data.exists("Description name") ? data.get<std::string>("Description name") : "?";
	const auto path = "./Menu/carnet/" + std::to_string(species) + (stage == Carnet::Stage::Caught ? "" : "_sketch") + ".png";
	m_picture.reset();
	if (std::ifstream{ path }.good()) {
		m_picture.emplace(path);
	}
}

void CarnetNotice::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_shown.has_value() && m_worldState.battleStage() == nullptr && !m_worldState.menuOpen()) {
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
	const auto screen = m_worldState.getCamera().getScreenSize();
	// It slides in from the right
	const auto box = ska::Rectangle{ screen.x - 300 + static_cast<int>(40.F * (1.F - fadeIn)), 110, 280, 84 };
	canvas.fill(ska::Color{ 46, 40, 32, alpha }, ska::Rectangle{ box.x - 3, box.y - 3, box.w + 6, box.h + 6 });
	canvas.fill(ska::Color{ 246, 238, 214, alpha }, box);
	if (m_picture.has_value()) {
		const auto scale = 76.F / static_cast<float>(std::max(1U, m_picture->getWidth()));
		canvas.image(*m_picture, box.x + 42 - static_cast<int>(m_picture->getWidth()) / 2, box.y + 42 - static_cast<int>(m_picture->getHeight()) / 2, nullptr, scale, alpha);
	}
	const auto stage = m_shown->second;
	auto title = Ui::TextStyle{};
	title.size = 13;
	title.color = ska::Color{ 196, 74, 60, 255 };
	title.alpha = alpha;
	canvas.text(stage == Carnet::Stage::Seen ? "Carnet : nouvelle esquisse" : stage == Carnet::Stage::Fought ? "Carnet : nouvelles notes" : "Carnet : page peinte !", title, box.x + 88, box.y + 14, Ui::Align::Left);
	auto name = Ui::TextStyle{};
	name.size = 22;
	name.color = ska::Color{ 46, 40, 32, 255 };
	name.alpha = alpha;
	canvas.text(m_name, name, box.x + 88, box.y + 38, Ui::Align::Left);
}
