#include "Game/__internalConfig/LoggerConfig.h"
#include "ScreenOverlay.h"
#include "LargeText.h"
#include "Graphic/System/CameraSystem.h"
#include "Scripting/ScriptVM.h"
#include "../../Gameplay/World/WorldState.h"

namespace {
	// The verbs of game.screen act on this piece meanwhile
	struct Target {
		Target(WorldState& worldState, Ui::ScreenModel& model) : worldState(worldState) { worldState.setScreenTarget(&model); }
		Target(const Target&) = delete;
		Target& operator=(const Target&) = delete;
		~Target() { worldState.setScreenTarget(nullptr); }
		WorldState& worldState;
	};
}

ScreenOverlay::ScreenOverlay(WorldState& worldState, std::string file) :
	m_worldState(worldState),
	m_file(std::move(file)) {
}

void ScreenOverlay::begin() {
	const auto size = m_worldState.getCamera().getScreenSize();
	const auto focus = m_model.focused();
	m_model.close();
	m_model.open({}, size.x, size.y);
	m_model.setLarge(Ui::LargeText());
	m_model.focus(focus);
	// (It is there at once : the game fades it and moves it)
	m_model.update(1000, size.x, size.y, m_model.large());
}

bool ScreenOverlay::stale() const {
	const auto size = m_worldState.getCamera().getScreenSize();
	return m_model.width() != size.x || m_model.height() != size.y || m_model.large() != Ui::LargeText();
}

bool ScreenOverlay::call(const std::string& function, std::vector<ska::NodeValue> arguments) {
	const auto target = Target{ m_worldState, m_model };
	try {
		return m_worldState.getScripts().call<bool>(m_file, function, std::move(arguments));
	} catch (std::exception& e) {
		if (!m_failed) {
			SLOG(ska::LogLevel::Error) << "Interface \"" << function << "\" (" << m_file << ") : " << e.what();
			m_failed = true;
		}
		return false;
	}
}

int ScreenOverlay::ask(const std::string& function, std::vector<ska::NodeValue> arguments, int fallback) {
	const auto target = Target{ m_worldState, m_model };
	try {
		return static_cast<int>(m_worldState.getScripts().call<ska::Integer>(m_file, function, std::move(arguments)));
	} catch (std::exception& e) {
		if (!m_failed) {
			SLOG(ska::LogLevel::Error) << "Interface \"" << function << "\" (" << m_file << ") : " << e.what();
			m_failed = true;
		}
		return fallback;
	}
}

ska::Rectangle ScreenOverlay::item(const std::string& key) const {
	const auto* box = m_model.itemBox(key);
	return box == nullptr ? ska::Rectangle{} : ska::Rectangle{ box->x, box->y, box->w, box->h };
}

void ScreenOverlay::render(Ui::Canvas& canvas, unsigned int time, unsigned char alpha, int dx, int dy) const {
	m_painter.render(canvas, m_model, time, {}, alpha, dx, dy);
}
