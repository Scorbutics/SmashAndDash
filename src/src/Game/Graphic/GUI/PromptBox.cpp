#include "Game/__internalConfig/LoggerConfig.h"
#include "PromptBox.h"
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Utils/IDs.h"

namespace {
	Ui::TextStyle Style(unsigned int size, ska::Color color, int outline = 0) {
		auto style = Ui::TextStyle{};
		style.size = size;
		style.color = color;
		style.outline = outline;
		return style;
	}
}

PromptBox::PromptBox(PokemonGameEventDispatcher& ged, WorldState& worldState) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&PromptBox::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&PromptBox::onMouse, this, std::placeholders::_1), ged),
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 4) {
}

void PromptBox::refresh(unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	const auto& prompt = m_worldState.prompt();
	if (prompt.active && !m_shown) {
		m_shown = true;
		m_choice = Ui::ChoiceList{};
		m_choice.setCount(prompt.choices.size());
		m_lastBack = true;
	} else if (!prompt.active) {
		m_shown = false;
	}
}

void PromptBox::graphicUpdate(ska::DrawableContainer& drawables) {
	drawables.add(m_layer);
}

bool PromptBox::onKey(ska::InputKeyEvent& event) {
	const auto& actions = event.icm.getActions();
	const auto back = actions[ska::Cancel] || actions[ska::DeleteChar];
	auto& prompt = m_worldState.prompt();
	if (prompt.active && m_shown && !prompt.answer.has_value()) {
		if (m_choice.keys(event.icm)) {
			prompt.answer = static_cast<int>(m_choice.selected());
		} else if (back && !m_lastBack) {
			prompt.answer = -1;
		}
	}
	m_lastBack = back;
	return true;
}

bool PromptBox::onMouse(ska::InputMouseEvent& event) {
	auto& prompt = m_worldState.prompt();
	if (prompt.active && m_shown && m_choice.mouse(event.icm, m_boxes) && !prompt.answer.has_value()) {
		prompt.answer = static_cast<int>(m_choice.selected());
	}
	return true;
}

void PromptBox::render(Ui::Canvas& canvas) const {
	m_boxes.clear();
	const auto& prompt = m_worldState.prompt();
	if (!prompt.active || !m_shown) {
		return;
	}
	using Ui::Ink;
	using Ui::White;
	const auto size = m_worldState.getCamera().getScreenSize();
	const auto count = static_cast<int>(prompt.choices.size());
	const auto box = ska::Rectangle{ size.x / 2 - 260, size.y / 2 - (80 + count * 48) / 2, 520, 80 + count * 48 };
	canvas.fill(ska::Color{ 10, 14, 30, 120 }, ska::Rectangle{ 0, 0, size.x, size.y });
	canvas.panel("panel_small.png", box, 16, 252);
	canvas.text(prompt.question, Style(20, Ink), box.x + box.w / 2, box.y + 16, Ui::Align::Center);
	for (auto i = 0; i < count; i++) {
		const auto row = ska::Rectangle{ box.x + 20, box.y + 56 + i * 48, box.w - 40, 42 };
		const auto selected = static_cast<std::size_t>(i) == m_choice.selected();
		canvas.panel(selected ? "panel_small_teal.png" : "panel_small_dark.png", row, 10, 245);
		canvas.text(prompt.choices[static_cast<std::size_t>(i)], Style(18, White), row.x + 18, row.y + 10, Ui::Align::Left);
		if (selected) {
			const auto bob = static_cast<int>(3.F * std::sin(static_cast<float>(m_time) / 120.F));
			canvas.text(">", Style(20, White), row.x + row.w - 28 + bob, row.y + 9, Ui::Align::Left);
		}
		m_boxes.push_back(row);
	}
	canvas.text("W S : choisir    Entrée : valider    Échap : annuler", Style(15, White, 2), size.x / 2, box.y + box.h + 14, Ui::Align::Center);
}
