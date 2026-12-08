#include "Game/__internalConfig/LoggerConfig.h"
#include "ScriptScreen.h"
#include "LargeText.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "Core/Inputs/InputRange.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/CustomEntityManager.h"
#include "../../Gameplay/Control/PlayerControls.h"
#include "../../Gameplay/Data/ScreenModel.h"
#include "../../Audio/UiSounds.h"
#include "../../Audio/Sfx.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Script/ScriptConstants.h"
#include "../../Utils/IDs.h"

namespace {
	constexpr unsigned int NoticeTime = 2600;

}

ScriptScreen::ScriptScreen(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&ScriptScreen::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&ScriptScreen::onMouse, this, std::placeholders::_1), ged),
	ska::SubObserver<InterfaceEvent>(std::bind(&ScriptScreen::onInterface, this, std::placeholders::_1), ged),
	m_entities(em),
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY) {
}

bool ScriptScreen::onInterface(InterfaceEvent& event) {
	m_hidden = event.hidden;
	return true;
}

bool ScriptScreen::listens() const {
	return m_shown && !m_closing && m_worldState.screen().active() && !m_worldState.dialogOpen() && !m_worldState.prompt().active;
}

void ScriptScreen::refresh(unsigned int ellapsedTime) {
	auto& screen = m_worldState.screen();
	const auto* trainer = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER);
	m_time += ellapsedTime;
	// (One over a battle goes with the battle, not with the interface of the map it hides)
	const auto gone = screen.battle() ? m_worldState.battleStage() == nullptr : m_hidden || m_worldState.battleStage() != nullptr || trainer == nullptr;
	if (screen.active() && (m_closing || screen.orphan() || gone)) {
		if (screen.orphan()) {
			SLOG(ska::LogLevel::Info) << "Screen : its script is over, it closes";
		}
		screen.close();
	}
	m_closing = false;
	const auto holds = screen.active() && !screen.battle();
	if (holds && !m_heldTrainer.has_value()) {
		// The trainer waits
		HoldPlayerControls(m_entities, *trainer);
		m_heldTrainer = *trainer;
		m_worldState.setMenuOpen(true);
		Sfx::play("ui_book_open", 0.7F);
	} else if (!holds && m_heldTrainer.has_value()) {
		ReleasePlayerControls(m_entities, *m_heldTrainer);
		m_heldTrainer.reset();
		m_worldState.setMenuOpen(false);
		Sfx::play("ui_book_close", 0.7F);
	}
	m_shown = screen.active();
	const auto size = m_worldState.getCamera().getScreenSize();
	screen.update(ellapsedTime, size.x, size.y, Ui::LargeText());
	// What the player can do now : a choice to make, else a battle, else a screen or a message, else the map
	const auto pad = m_worldState.prompt().active ? Ui::Pad::Menu : m_worldState.battleStage() != nullptr ? Ui::Pad::Battle :
		(m_shown && !screen.battle()) || m_worldState.dialogOpen() ? Ui::Pad::Menu : Ui::Pad::Map;
	if (pad != m_toldPad) {
		m_toldPad = pad;
		Ui::TellPad(pad);
	}
	track(ellapsedTime);
}

void ScriptScreen::track(unsigned int ellapsedTime) {
	const auto& screen = m_worldState.screen();
	if (!screen.active()) {
		m_tracked.clear();
		return;
	}
	const auto step = static_cast<float>(ellapsedTime) / 1000.F;
	for (const auto& layer : screen.layers()) {
		for (const auto& node : layer.nodes) {
			if (node.track.empty()) {
				continue;
			}
			auto& shown = m_tracked[node.track];
			if (node.kind == Ui::NodeKind::Text) {
				if (shown.text != node.text) {
					shown.text = node.text;
					shown.age = 0;
				} else {
					shown.age += ellapsedTime;
				}
			} else if (!shown.seen) {
				shown.value = shown.trail = node.ratio;
			} else if (node.ratio < shown.value) {
				// What is lost : the bar goes there, the part lost stays a moment then follows
				shown.value = std::max(node.ratio, shown.value - 1.4F * step);
				shown.hold = 450;
			} else {
				shown.value = std::min(node.ratio, shown.value + 0.9F * step);
				if (shown.hold > ellapsedTime) {
					shown.hold -= ellapsedTime;
				} else {
					shown.trail = std::max(shown.value, shown.trail - 0.7F * step);
				}
				shown.trail = std::max(shown.trail, shown.value);
			}
			shown.seen = true;
		}
	}
}

void ScriptScreen::graphicUpdate(ska::DrawableContainer& drawables) {
	drawables.add(m_layer);
}

bool ScriptScreen::onKey(ska::InputKeyEvent& event) {
	const auto& toggles = event.icm.getToggles();
	const auto& actions = event.icm.getActions();
	const auto pressed = [&](ska::InputToggle toggle) { return toggles[toggle] && !m_lastToggles[toggle]; };
	const auto confirm = actions[ska::DoAction];
	const auto back = actions[ska::Cancel] || actions[ska::DeleteChar];
	const auto menu = actions[ska::Menu];
	if (listens()) {
		auto& screen = m_worldState.screen();
		const auto dx = (pressed(ska::MoveRight) ? 1 : 0) - (pressed(ska::MoveLeft) ? 1 : 0);
		const auto dy = (pressed(ska::MoveDown) ? 1 : 0) - (pressed(ska::MoveUp) ? 1 : 0);
		const ska::InputAction hotkeys[] = { ska::InputAction::ShotSkill1, ska::InputAction::ShotSkill2, ska::InputAction::ShotSkill3, ska::InputAction::ShotSkill4 };
		auto hotkey = 0;
		for (auto i = 0; i < 4; i++) {
			if (actions[hotkeys[i]] && !m_lastHotkeys[static_cast<std::size_t>(i)]) {
				hotkey = i + 1;
			}
		}
		if (hotkey > 0) {
			screen.press(hotkey);
		} else if (menu && !m_lastMenu && !screen.battle()) {
			// (At the next update : the menu does not see the same key open it)
			m_closing = true;
		} else if (back && !m_lastBack) {
			UiSounds::play(UiSound::Back, 0.8F);
			screen.back();
		} else if (confirm && !m_lastConfirm) {
			UiSounds::play(screen.focused().empty() ? UiSound::Page : UiSound::Select, 0.8F);
			screen.choose();
		} else if (dx != 0 || dy != 0) {
			const auto before = screen.focused();
			screen.move(dx, dx != 0 ? 0 : dy);
			// (The focus moved ; else at its edge : a tab, a page)
			UiSounds::play(screen.focused() != before ? UiSound::Cursor : UiSound::Tab, 0.7F);
		}
	}
	const ska::InputAction held[] = { ska::InputAction::ShotSkill1, ska::InputAction::ShotSkill2, ska::InputAction::ShotSkill3, ska::InputAction::ShotSkill4 };
	for (auto i = std::size_t{ 0 }; i < 4; i++) {
		m_lastHotkeys[i] = actions[held[i]];
	}
	m_lastToggles = toggles;
	m_lastConfirm = confirm;
	m_lastBack = back;
	m_lastMenu = menu;
	return true;
}

bool ScriptScreen::onMouse(ska::InputMouseEvent& event) {
	const auto& position = event.icm.getRanges()[ska::MousePos];
	const auto click = event.icm.getActions()[ska::LClic];
	const auto clicked = click && !m_lastClick;
	m_lastClick = click;
	const auto at = ska::Point<int>{ static_cast<int>(position.x), static_cast<int>(position.y) };
	const auto moved = at.x != m_mouse.x || at.y != m_mouse.y;
	m_mouse = at;
	// (0, 0) : no mouse yet (a touch screen, a headless run)
	if (listens() && (at.x != 0 || at.y != 0)) {
		m_worldState.screen().pointAt(at.x, at.y, moved, clicked);
	}
	return true;
}

void ScriptScreen::render(Ui::Canvas& canvas) const {
	const auto& screen = m_worldState.screen();
	if (!screen.active() || !m_shown) {
		return;
	}
	m_painter.render(canvas, screen, m_time, [this](const std::string& name) -> const Ui::ScreenPainter::Tracked* {
		const auto found = m_tracked.find(name);
		return found == m_tracked.end() ? nullptr : &found->second;
	});
	if (!screen.noticeText().empty() && screen.noticeAge() < NoticeTime) {
		const auto alpha = static_cast<unsigned char>(255.F * std::min(1.F, static_cast<float>(NoticeTime - screen.noticeAge()) / 400.F));
		const auto box = ska::Rectangle{ screen.width() / 2 - 330, screen.height() - 148, 660, 58 };
		canvas.stretch("stroke.banner", box, Theme::color("ink", 240), alpha);
		auto style = Ui::TextStyle{};
		style.size = 18;
		style.font = 1;
		style.color = Theme::color("paper.sheet");
		style.alpha = alpha;
		canvas.text(screen.noticeText(), style, box.x + box.w / 2, box.y + 15, Ui::Align::Center);
	}
}
