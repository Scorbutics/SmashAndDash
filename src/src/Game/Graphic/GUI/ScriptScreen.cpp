#include "Game/__internalConfig/LoggerConfig.h"
#include "ScriptScreen.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "Core/Inputs/InputRange.h"
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/CustomEntityManager.h"
#include "../../Gameplay/Control/PlayerControls.h"
#include "../../Gameplay/Data/ScreenModel.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Script/ScriptConstants.h"
#include "../../Utils/IDs.h"

namespace {
	constexpr unsigned int SlideTime = 160;
	constexpr unsigned int NoticeTime = 2600;

	ska::Color Colour(const Ui::Color4& color) {
		return ska::Color{ color.r, color.g, color.b, color.a };
	}
}

ScriptScreen::ScriptScreen(CustomEntityManager& em, PokemonGameEventDispatcher& ged, WorldState& worldState) :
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
	} else if (!holds && m_heldTrainer.has_value()) {
		ReleasePlayerControls(m_entities, *m_heldTrainer);
		m_heldTrainer.reset();
		m_worldState.setMenuOpen(false);
	}
	m_shown = screen.active();
	const auto size = m_worldState.getCamera().getScreenSize();
	screen.update(ellapsedTime, size.x, size.y);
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
			screen.back();
		} else if (confirm && !m_lastConfirm) {
			screen.choose();
		} else if (dx != 0 || dy != 0) {
			screen.move(dx, dx != 0 ? 0 : dy);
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

const ska::Texture* ScriptScreen::charset(int monster) const {
	auto found = m_charsets.find(monster);
	if (found == m_charsets.end()) {
		const auto path = ska::SpritePath::getInstance().getPath(SPRITEBANK_CHARSET, monster);
		found = m_charsets.emplace(monster, std::ifstream{ path }.good() ? std::optional<ska::Texture>{ ska::Texture{ path } } : std::nullopt).first;
	}
	return found->second.has_value() ? &*found->second : nullptr;
}

const ska::Texture* ScriptScreen::picture(const std::string& file) const {
	auto found = m_pictures.find(file);
	if (found == m_pictures.end()) {
		found = m_pictures.emplace(file, std::ifstream{ file }.good() ? std::optional<ska::Texture>{ ska::Texture{ file } } : std::nullopt).first;
	}
	return found->second.has_value() ? &*found->second : nullptr;
}

void ScriptScreen::sprite(Ui::Canvas& canvas, int monster, int x, int y, float scale) const {
	const auto* texture = charset(monster);
	if (texture == nullptr) {
		return;
	}
	const auto frame = static_cast<int>(texture->getHeight()) / 8;
	if (frame <= 0) {
		return;
	}
	// From the front, its walk
	const auto column = static_cast<int>(m_time / 260) % 3;
	const auto clip = ska::Rectangle{ column * frame, 2 * frame, frame, frame };
	canvas.image(*texture, x - frame / 2, y - frame, &clip, scale, 255, true);
}

void ScriptScreen::sheet(Ui::Canvas& canvas, int monster, int x, int y, float scale, unsigned char alpha) const {
	const auto* texture = charset(monster);
	if (texture == nullptr) {
		return;
	}
	const auto frame = static_cast<int>(texture->getHeight()) / 8;
	const auto clip = ska::Rectangle{ frame, 6 * frame, frame, frame };
	canvas.image(*texture, x, y, &clip, scale, alpha);
}

void ScriptScreen::render(Ui::Canvas& canvas) const {
	const auto& screen = m_worldState.screen();
	if (!screen.active() || !m_shown) {
		return;
	}
	for (const auto& layer : screen.layers()) {
		const auto in = std::min(1.F, static_cast<float>(layer.age) / static_cast<float>(SlideTime));
		for (const auto& node : layer.nodes) {
			auto box = ska::Rectangle{ node.box.x + static_cast<int>(static_cast<float>(node.slideX) * (1.F - in)),
				node.box.y + static_cast<int>(static_cast<float>(node.slideY) * (1.F - in)), node.box.w, node.box.h };
			const auto focused = screen.hasFocus(layer, node);
			if (node.onlyFocused && !focused) {
				continue;
			}
			if (node.bob && focused) {
				box.x += static_cast<int>(3.F * std::sin(static_cast<float>(m_time) / 120.F));
			}
			switch (node.kind) {
			case Ui::NodeKind::Fill: {
				auto color = Colour(node.color);
				color.a = static_cast<unsigned char>(static_cast<float>(color.a) * in);
				canvas.fill(color, box);
				break;
			}
			case Ui::NodeKind::Panel:
			case Ui::NodeKind::Item: {
				const auto& image = focused && node.kind == Ui::NodeKind::Item ? node.focusedImage : node.image;
				if (!image.empty()) {
					canvas.panel(image, box, node.corner, static_cast<unsigned char>(node.alpha));
				}
				break;
			}
			case Ui::NodeKind::Text: {
				auto style = Ui::TextStyle{};
				style.size = static_cast<unsigned int>(node.size);
				style.color = Colour(focused ? node.focusedColor : node.color);
				style.outline = node.outline;
				auto text = node.text;
				if (const auto found = m_tracked.find(node.track); !node.track.empty() && found != m_tracked.end()) {
					// Letter by letter (UTF-8 : not in the middle of a letter)
					auto letters = std::min(text.size(), static_cast<std::size_t>(found->second.age / 20));
					while (letters < text.size() && (static_cast<unsigned char>(text[letters]) & 0xC0) == 0x80) {
						letters++;
					}
					text.resize(letters);
				}
				canvas.text(text, style, box.x, box.y, node.align == "center" ? Ui::Align::Center : (node.align == "right" ? Ui::Align::Right : Ui::Align::Left));
				break;
			}
			case Ui::NodeKind::Sprite:
				sprite(canvas, node.monster, box.x, box.y, node.scale);
				break;
			case Ui::NodeKind::Sheet:
				sheet(canvas, node.monster, box.x, box.y, node.scale, static_cast<unsigned char>(node.alpha));
				break;
			case Ui::NodeKind::Image:
				// As wide as its box, in its middle
				if (const auto* image = picture(node.file); image != nullptr && image->getWidth() > 0) {
					const auto scale = static_cast<float>(box.w) / static_cast<float>(image->getWidth());
					canvas.image(*image, box.x + box.w / 2 - static_cast<int>(image->getWidth()) / 2, box.y + box.h / 2 - static_cast<int>(image->getHeight()) / 2, nullptr, scale);
				}
				break;
			case Ui::NodeKind::Bar: {
				auto bar = Ui::Bar{};
				bar.ratio = node.ratio;
				bar.trail = node.ratio;
				if (const auto found = m_tracked.find(node.track); !node.track.empty() && found != m_tracked.end()) {
					bar.ratio = found->second.value;
					bar.trail = found->second.trail;
				}
				bar.fill = Colour(node.color);
				canvas.bar(box, bar);
				break;
			}
			}
		}
	}
	if (!screen.noticeText().empty() && screen.noticeAge() < NoticeTime) {
		const auto alpha = static_cast<unsigned char>(255.F * std::min(1.F, static_cast<float>(NoticeTime - screen.noticeAge()) / 400.F));
		const auto box = ska::Rectangle{ screen.width() / 2 - 260, screen.height() - 142, 520, 46 };
		canvas.panel("panel_small_teal.png", box, 12, alpha);
		auto style = Ui::TextStyle{};
		style.size = 18;
		style.color = Ui::White;
		style.alpha = alpha;
		canvas.text(screen.noticeText(), style, box.x + box.w / 2, box.y + 12, Ui::Align::Center);
	}
}
