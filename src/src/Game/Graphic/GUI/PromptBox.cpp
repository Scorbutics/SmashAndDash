#include "Game/__internalConfig/LoggerConfig.h"
#include "PromptBox.h"
#include "../../Audio/UiSounds.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Utils/IDs.h"
#include "../../Gameplay/Control/PlayerControls.h"
#include "../../Gameplay/CustomEntityManager.h"
#include "../../Script/ScriptConstants.h"

PromptBox::PromptBox(CreatureGameEventDispatcher& ged, WorldState& worldState) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&PromptBox::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&PromptBox::onMouse, this, std::placeholders::_1), ged),
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 4),
	m_piece(worldState, "./Data/Ui/hud/prompt.miniska") {
}

void PromptBox::refresh(unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	const auto& prompt = m_worldState.prompt();
	// (The trainer waits while a choice is asked, as during a dialog : DialogBox)
	if (prompt.active && !m_heldTrainer.has_value()) {
		if (const auto* trainer = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER); trainer != nullptr) {
			HoldPlayerControls(m_worldState.entities(), *trainer);
			m_heldTrainer = *trainer;
			SLOG(ska::LogLevel::Info) << "Prompt : the trainer waits";
		}
	} else if (!prompt.active && m_heldTrainer.has_value()) {
		ReleasePlayerControls(m_worldState.entities(), *m_heldTrainer);
		m_heldTrainer.reset();
	}
	if (prompt.active && !m_shown) {
		m_shown = true;
		m_choice = Ui::ChoiceList{};
		m_choice.setCount(prompt.choices.size());
		m_lastBack = true;
		m_piece.clear();
	} else if (!prompt.active) {
		m_shown = false;
	}
}

void PromptBox::graphicUpdate(ska::DrawableContainer& drawables) {
	const auto& prompt = m_worldState.prompt();
	if (!prompt.active || !m_shown) {
		return;
	}
	if (!m_piece.built() || m_piece.stale()) {
		auto choices = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& choice : prompt.choices) {
			choices->push_back(ska::NodeValue{ std::make_shared<std::string>(choice) });
		}
		m_piece.begin();
		m_piece.call("build", { ska::NodeValue{ std::make_shared<std::string>(prompt.question) }, ska::NodeValue{ ska::NodeValueArray{ std::move(choices) } } });
	}
	m_piece.model().focus(std::to_string(m_choice.selected()));
	drawables.add(m_layer);
}

bool PromptBox::onKey(ska::InputKeyEvent& event) {
	const auto& actions = event.icm.getActions();
	const auto back = actions[ska::Cancel] || actions[ska::DeleteChar];
	auto& prompt = m_worldState.prompt();
	if (prompt.active && m_shown && !prompt.answer.has_value()) {
		const auto before = m_choice.selected();
		if (m_choice.keys(event.icm)) {
			UiSounds::play(UiSound::Select, 0.8F);
			prompt.answer = static_cast<int>(m_choice.selected());
		} else if (back && !m_lastBack) {
			UiSounds::play(UiSound::Back, 0.8F);
			prompt.answer = -1;
		} else if (m_choice.selected() != before) {
			UiSounds::play(UiSound::Cursor, 0.7F);
		}
	}
	m_lastBack = back;
	return true;
}

bool PromptBox::onMouse(ska::InputMouseEvent& event) {
	auto& prompt = m_worldState.prompt();
	auto boxes = std::vector<ska::Rectangle>{};
	for (auto i = std::size_t{ 0 }; prompt.active && m_piece.built() && i < prompt.choices.size(); i++) {
		boxes.push_back(m_piece.item(std::to_string(i)));
	}
	if (prompt.active && m_shown && m_choice.mouse(event.icm, boxes) && !prompt.answer.has_value()) {
		prompt.answer = static_cast<int>(m_choice.selected());
	}
	return true;
}

void PromptBox::render(Ui::Canvas& canvas) const {
	if (m_worldState.prompt().active && m_shown) {
		m_piece.render(canvas, m_time);
	}
}
