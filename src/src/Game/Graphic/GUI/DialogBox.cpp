#include "Game/__internalConfig/LoggerConfig.h"
#include "DialogBox.h"
#include "../../Audio/UiSounds.h"
#include "LargeText.h"
#include <algorithm>
#include <cstdlib>
#include "Core/Data/Events/ScriptEvent.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "Core/Inputs/InputRange.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/CustomEntityManager.h"
#include "../../Gameplay/Control/PlayerControls.h"
#include "../../Script/ScriptConstants.h"
#include "../../Gameplay/Data/DialogEvent.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Utils/IDs.h"

namespace {
	bool Inside(const ska::Rectangle& box, const ska::Point<int>& point) {
		return box.w > 0 && point.x >= box.x && point.x < box.x + box.w && point.y >= box.y && point.y < box.y + box.h;
	}

	// The first "count" letters of a text (UTF-8 : a letter is not cut)
	std::string Letters(const std::string& text, std::size_t count) {
		auto end = std::size_t{ 0 };
		auto seen = std::size_t{ 0 };
		while (end < text.size()) {
			if ((static_cast<unsigned char>(text[end]) & 0xC0) != 0x80) {
				if (seen == count) {
					break;
				}
				seen++;
			}
			end++;
		}
		return text.substr(0, end);
	}

	std::size_t Count(const std::string& text) {
		return static_cast<std::size_t>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
	}
}

DialogBox::DialogBox(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& worldState) :
	ska::SubObserver<DialogEvent>(std::bind(&DialogBox::onDialog, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&DialogBox::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&DialogBox::onMouse, this, std::placeholders::_1), ged),
	m_entities(em),
	m_ged(ged),
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 5),
	m_piece(worldState, "./Data/Ui/hud/dialog.miniska"),
	// Nobody reads with SAD_BATTLE_AUTOPLAY : the text is written at once (the dialogs close by themselves)
	m_instant(std::getenv("SAD_BATTLE_AUTOPLAY") != nullptr) {
}

void DialogBox::layOut(std::size_t lines, bool question) {
	if (m_piece.built() && !m_piece.stale() && m_laidLines == lines && m_laidQuestion == question && m_laidHigh == m_high) {
		return;
	}
	m_laidLines = lines;
	m_laidQuestion = question;
	m_laidHigh = m_high;
	m_piece.begin();
	m_piece.call("build", { ska::NodeValue{ static_cast<ska::Integer>(lines) }, ska::NodeValue{ question }, ska::NodeValue{ m_high } });
}

bool DialogBox::onDialog(DialogEvent& event) {
	// (What is said : the tools read it)
	SLOG(ska::LogLevel::Info) << "Dialog : \"" << event.message << "\"";
	auto dialog = Shown{};
	dialog.text = event.message;
	dialog.question = event.question;
	dialog.high = event.box.y == 0;
	dialog.onClose = event.onClose;
	if (event.callbackActive) {
		dialog.script = event.callback;
	}
	if (m_current.has_value()) {
		m_waiting.push_back(std::move(dialog));
	} else {
		// Right after another one : it takes its box
		show(std::move(dialog), m_closedAge.has_value());
	}
	return true;
}

void DialogBox::show(Shown dialog, bool chained) {
	m_lines = Ui::Wrap(dialog.text, m_letters);
	m_high = dialog.high;
	m_current = std::move(dialog);
	m_age = 0;
	m_complete = m_instant;
	m_chained = chained;
	m_answer = 0;
	// (A box that opens : its paper ; one that follows : the page of the key that closed the last one)
	if (!chained) {
		UiSounds::play(UiSound::Open, 0.6F);
	}
	m_closedAge.reset();
	if (!m_heldTrainer.has_value()) {
		if (const auto* trainer = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER); trainer != nullptr) {
			HoldPlayerControls(m_entities, *trainer);
			m_heldTrainer = *trainer;
		}
	}
	m_worldState.setDialogOpen(true);
}

void DialogBox::next() {
	if (!m_waiting.empty()) {
		auto dialog = std::move(m_waiting.front());
		m_waiting.pop_front();
		show(std::move(dialog), true);
	}
}

std::size_t DialogBox::letters() const {
	auto count = std::size_t{ 0 };
	for (const auto& line : m_lines) {
		count += Count(line);
	}
	return count;
}

bool DialogBox::written() const {
	return m_complete || m_age / LetterTime >= letters();
}

void DialogBox::close(bool validated) {
	if (!m_current.has_value()) {
		return;
	}
	auto closed = std::move(*m_current);
	m_current.reset();
	m_closedLines = m_lines;
	m_closedAge = 0;
	// The scripts go on now : the next dialog comes while this box is still shown
	if (closed.onClose) {
		closed.onClose(validated);
	}
	if (closed.script.has_value()) {
		const auto scriptEntity = m_entities.createEntity();
		auto events = std::vector<ska::ScriptEventType>{ ska::ScriptEventType::ScriptCreate };
		auto event = ska::ScriptEvent{ std::move(events), std::move(*closed.script), scriptEntity, {}, {}, {}, {} };
		m_ged.ska::Observable<ska::ScriptEvent>::notifyObservers(event);
	}
	next();
}

void DialogBox::refresh(unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	m_age += ellapsedTime;
	if (const auto width = m_worldState.getCamera().getScreenSize().x; width * (Ui::LargeText() ? -1 : 1) != m_lettersFor) {
		m_lettersFor = width * (Ui::LargeText() ? -1 : 1);
		m_piece.begin();
		m_letters = static_cast<std::size_t>(std::max(20, m_piece.ask("letters", {}, 80)));
		m_piece.clear();
	}
	if (m_closedAge.has_value()) {
		*m_closedAge += ellapsedTime;
		// No dialog after it : the trainer moves again, the box slides out
		if (*m_closedAge >= ChainDelay && m_worldState.dialogOpen()) {
			m_worldState.setDialogOpen(false);
			if (m_heldTrainer.has_value()) {
				ReleasePlayerControls(m_entities, *m_heldTrainer);
				m_heldTrainer.reset();
			}
		}
		if (*m_closedAge >= ChainDelay + SlideTime) {
			m_closedAge.reset();
			m_closedLines.clear();
		}
	}
}

void DialogBox::graphicUpdate(ska::DrawableContainer& drawables) {
	const auto shown = m_current.has_value();
	if (!shown && !m_closedAge.has_value()) {
		return;
	}
	const auto& lines = shown ? m_lines : m_closedLines;
	const auto ended = shown && written();
	layOut(lines.size(), shown && m_current->question);
	// The text, letter by letter
	auto left = !shown || ended ? std::size_t{ 1000000 } : static_cast<std::size_t>(m_age / LetterTime);
	auto& model = m_piece.model();
	for (auto i = std::size_t{ 0 }; i < lines.size(); i++) {
		const auto count = Count(lines[i]);
		model.setText("line" + std::to_string(i), left >= count ? lines[i] : Letters(lines[i], left));
		left = left >= count ? left - count : 0;
	}
	model.set("ask", ended ? 1.F : 0.F);
	// The arrow : more to read
	model.set("more", ended && (m_time / 350) % 2 == 0 ? 1.F : 0.F);
	model.focus(m_answer == 0 ? "yes" : "no");
	drawables.add(m_layer);
}

bool DialogBox::onKey(ska::InputKeyEvent& event) {
	const auto& toggles = event.icm.getToggles();
	const auto& actions = event.icm.getActions();
	const auto confirmKey = actions[ska::DoAction];
	const auto backKey = actions[ska::Cancel] || actions[ska::DeleteChar];
	const auto confirmed = confirmKey && !m_lastConfirm;
	const auto backed = backKey && !m_lastBack;
	const auto pressed = [&](ska::InputToggle toggle) { return toggles[toggle] && !m_lastToggles[toggle]; };
	if (m_current.has_value()) {
		if (m_current->question && written() && (pressed(ska::MoveLeft) || pressed(ska::MoveRight) || pressed(ska::MoveUp) || pressed(ska::MoveDown))) {
			m_answer = 1 - m_answer;
			UiSounds::play(UiSound::Cursor, 0.7F);
		}
		if (confirmed) {
			if (!written()) {
				m_complete = true;
			} else {
				UiSounds::play(m_current->question ? (m_answer == 0 ? UiSound::Select : UiSound::Back) : UiSound::Page, 0.6F);
				close(!m_current->question || m_answer == 0);
			}
		} else if (backed && m_current->question) {
			UiSounds::play(UiSound::Back, 0.6F);
			close(false);
		}
	}
	m_lastToggles = toggles;
	m_lastConfirm = confirmKey;
	m_lastBack = backKey;
	return true;
}

bool DialogBox::onMouse(ska::InputMouseEvent& event) {
	const auto& position = event.icm.getRanges()[ska::MousePos];
	const auto click = event.icm.getActions()[ska::LClic];
	const auto clicked = click && !m_lastClick;
	m_lastClick = click;
	if (!m_current.has_value() || (position.x == 0 && position.y == 0)) {
		return true;
	}
	const auto at = ska::Point<int>{ static_cast<int>(position.x), static_cast<int>(position.y) };
	if (m_current->question && written()) {
		if (Inside(m_piece.item("yes"), at)) {
			m_answer = 0;
		} else if (Inside(m_piece.item("no"), at)) {
			m_answer = 1;
		}
	}
	if (clicked && (Inside(m_piece.item("box"), at) || Inside(m_piece.item("yes"), at) || Inside(m_piece.item("no"), at))) {
		if (!written()) {
			m_complete = true;
		} else {
			close(!m_current->question || m_answer == 0);
		}
	}
	return true;
}

void DialogBox::render(Ui::Canvas& canvas) const {
	const auto shown = m_current.has_value();
	if (!shown && !m_closedAge.has_value()) {
		return;
	}
	// It slides in (not after another one), out (no other one after it)
	auto slide = 0.F;
	if (shown && !m_chained) {
		slide = 1.F - std::min(1.F, static_cast<float>(m_age) / static_cast<float>(SlideTime));
	} else if (!shown && *m_closedAge > ChainDelay) {
		slide = std::min(1.F, static_cast<float>(*m_closedAge - ChainDelay) / static_cast<float>(SlideTime));
	}
	const auto ease = slide * slide;
	const auto travel = static_cast<int>(ease * static_cast<float>(m_piece.item("box").h + 30));
	m_piece.render(canvas, m_time, 255, 0, m_high ? -travel - static_cast<int>(ease * 120.F) : travel);
}
