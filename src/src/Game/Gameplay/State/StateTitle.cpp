#include "Game/__internalConfig/LoggerConfig.h"
#include <algorithm>
#include <cmath>
#include "StateTitle.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "../../Utils/IDs.h"
#include "../Data/SaveSlots.h"
#include "../World/Generation/InfiniteFiles.h"
#include "../World/Chunks/ChunkGenerator.h"

namespace {
	constexpr int EntryWidth = 420;
	constexpr int EntryHeight = 52;
	constexpr int EntryGap = 10;
	constexpr std::size_t MaxSaves = 4;
	constexpr int RemoveWidth = 108;
	constexpr std::size_t ConfirmChoices = 2;
	// (ms) "Oui" can be under the "Supprimer" button : a double click does not remove
	constexpr unsigned int ConfirmClickDelay = 500;

	bool Inside(const ska::Rectangle& box, const ska::InputContextManager& icm) {
		const auto& position = icm.getRanges()[ska::MousePos];
		return position.x >= box.x && position.x < box.x + box.w && position.y >= box.y && position.y < box.y + box.h;
	}

	Ui::TextStyle Style(unsigned int size, ska::Color color, int outline = 0) {
		auto style = Ui::TextStyle{};
		style.size = size;
		style.color = color;
		style.outline = outline;
		style.outlineColor = Theme::color("title.outline");
		return style;
	}
}

StateTitle::StateTitle(PokemonGameEventDispatcher& ged, std::function<void(const std::string&)> start, const std::string& direct) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&StateTitle::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&StateTitle::onMouse, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::GameEvent>(std::bind(&StateTitle::onGameEvent, this, std::placeholders::_1), ged),
	m_start(std::move(start)),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 10) {
	m_backdrop.load("Menu/title/backdrop.png");
	m_clouds.load("Menu/title/clouds.png");
	m_hero.load("Menu/title/hero.png");
	if (!direct.empty()) {
		play(direct);
		return;
	}
	listEntries();
}

void StateTitle::listEntries() {
	m_entries.clear();
	for (const auto& slot : SaveSlots::List()) {
		if (m_entries.size() >= MaxSaves) {
			break;
		}
		m_entries.push_back(Entry{ "Continuer : " + slot.name, slot.map.empty() ? "Son monde n'est pas encore généré" : "Sur la carte " + slot.map, slot.name });
	}
	m_entries.push_back(Entry{ "Nouvelle partie", "Un nouveau monde, généré pour vous", "" });
	m_choices.setCount(m_entries.size());
}

StateTitle::~StateTitle() = default;

bool StateTitle::onGameEvent(ska::GameEvent& event) {
	if (event.getEventType() == ska::GameEventType::GAME_WINDOW_READY || event.getEventType() == ska::GameEventType::GAME_WINDOW_RESIZED) {
		m_screen = { static_cast<int>(event.windowWidth), static_cast<int>(event.windowHeight) };
	}
	return false;
}

bool StateTitle::onKey(ska::InputKeyEvent& event) {
	const auto& actions = event.icm.getActions();
	const auto back = actions[ska::Cancel] || actions[ska::DeleteChar];
	const auto backPressed = back && !m_lastBack;
	m_lastBack = back;
	if (m_mode == Mode::Menu) {
		if (m_choices.keys(event.icm)) {
			choose(m_entries[m_choices.selected()]);
		} else if (actions[ska::DeleteChar] && backPressed) {
			askRemoval(m_entries[m_choices.selected()].save);
		}
	} else if (m_mode == Mode::Confirm) {
		if (m_confirm.keys(event.icm)) {
			answerRemoval(m_confirm.selected() == 1);
		} else if (backPressed) {
			answerRemoval(false);
		}
	}
	return false;
}

bool StateTitle::onMouse(ska::InputMouseEvent& event) {
	auto boxes = std::vector<ska::Rectangle>{};
	if (m_mode == Mode::Menu) {
		for (auto i = 0u; i < m_entries.size(); i++) {
			boxes.push_back(entryBox(i));
		}
		if (m_choices.mouse(event.icm, boxes)) {
			const auto selected = m_choices.selected();
			if (!m_entries[selected].save.empty() && Inside(removeBox(selected), event.icm)) {
				askRemoval(m_entries[selected].save);
			} else {
				choose(m_entries[selected]);
			}
		}
	} else if (m_mode == Mode::Confirm) {
		for (auto i = 0u; i < ConfirmChoices; i++) {
			boxes.push_back(confirmBox(i));
		}
		if (m_confirm.mouse(event.icm, boxes) && m_time - m_askedAt >= ConfirmClickDelay) {
			answerRemoval(m_confirm.selected() == 1);
		}
	}
	return false;
}

void StateTitle::askRemoval(const std::string& save) {
	if (save.empty()) { // "Nouvelle partie"
		return;
	}
	m_removed = save;
	m_notice.clear();
	// A new list : the key or the click that asked is not an answer ; "keep it" first
	m_confirm = Ui::ChoiceList{};
	m_confirm.setCount(ConfirmChoices);
	m_mode = Mode::Confirm;
	m_askedAt = m_time;
}

void StateTitle::answerRemoval(bool remove) {
	const auto selected = m_choices.selected();
	if (remove && !SaveSlots::Remove(m_removed)) {
		m_notice = "La partie " + m_removed + " n'a pas pu être supprimée";
	}
	listEntries();
	// A new list : the key or the click that answered does not choose a save
	m_choices = Ui::ChoiceList{};
	m_choices.setCount(m_entries.size());
	m_choices.select(std::min(selected, m_entries.size() - 1));
	m_mode = Mode::Menu;
}

void StateTitle::choose(const Entry& entry) {
	if (entry.save.empty()) {
		const auto name = SaveSlots::NewName();
		SaveSlots::Create(name, SaveSlots::NewSeed());
		play(name);
	} else {
		play(entry.save);
	}
}

void StateTitle::play(const std::string& save) {
	m_save = save;
	if (!SaveSlots::Exists(save)) {
		SaveSlots::Create(save, SaveSlots::NewSeed());
	}
	const auto seed = SaveSlots::WorldToGenerate(save);
	m_mode = Mode::Loading;
	m_framesShown = 0;
	if (seed) {
		m_seed = *seed;
		m_writer = std::make_unique<worldgen::InfiniteWorldWriter>(*seed, SaveSlots::WorldPath(save), SaveSlots::WorldPath(save));
		SLOG(ska::LogLevel::Info) << "Title : the world of " << save << " (seed " << *seed << ") is generated";
	}
}

void StateTitle::onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) {
	m_time += ellapsedTime;
	// Loading : a step of the generator per frame, once the loading screen has been shown
	if (m_mode == Mode::Loading && m_framesShown++ > 0) {
		try {
			if (m_writer != nullptr && m_writer->step()) {
				drawables.add(m_layer);
				return;
			}
			if (m_writer != nullptr) {
				SaveSlots::WorldGenerated(m_save, m_seed, m_writer->start());
				// The game writes the chunks further, from the region planned here
				chunks::HandOver(m_writer->release());
				SLOG(ska::LogLevel::Info) << "Title : the world of " << m_save << " is generated";
			}
			m_mode = Mode::Started;
			m_start(m_save);
		} catch (std::exception& e) {
			m_error = e.what();
			m_mode = Mode::Failed;
			SLOG(ska::LogLevel::Error) << "Title : the world of " << m_save << " cannot be generated : " << m_error;
		}
	}
	drawables.add(m_layer);
}

ska::Rectangle StateTitle::removeBox(std::size_t index) const {
	const auto box = entryBox(index);
	return ska::Rectangle{ box.x + box.w - RemoveWidth - 10, box.y + 10, RemoveWidth, box.h - 20 };
}

ska::Rectangle StateTitle::confirmBox(std::size_t index) const {
	const auto top = m_screen.y * 46 / 100 + 96;
	return ska::Rectangle{ (m_screen.x - EntryWidth) / 2 + 90, top + static_cast<int>(index) * (EntryHeight + EntryGap), EntryWidth, EntryHeight };
}

ska::Rectangle StateTitle::entryBox(std::size_t index) const {
	const auto count = static_cast<int>(m_entries.size());
	const auto total = count * EntryHeight + (count - 1) * EntryGap;
	const auto top = std::max(m_screen.y * 46 / 100, m_screen.y - 60 - total);
	return ska::Rectangle{ (m_screen.x - EntryWidth) / 2 + 90, top + static_cast<int>(index) * (EntryHeight + EntryGap), EntryWidth, EntryHeight };
}

void StateTitle::render(Ui::Canvas& canvas) const {
	renderBackground(canvas);
	if (m_mode == Mode::Menu) {
		renderMenu(canvas);
	} else if (m_mode == Mode::Confirm) {
		renderConfirm(canvas);
	} else {
		renderLoading(canvas);
	}
}

void StateTitle::renderBackground(Ui::Canvas& canvas) const {
	const auto w = m_screen.x;
	const auto h = m_screen.y;
	// The backdrop (painted in 3D, tools/render3d/scenes/title.js) : it covers the screen, scaled around its centre
	const auto backW = std::max(1, static_cast<int>(m_backdrop.getWidth()));
	const auto backH = std::max(1, static_cast<int>(m_backdrop.getHeight()));
	const auto scale = std::max(static_cast<float>(w) / static_cast<float>(backW), static_cast<float>(h) / static_cast<float>(backH));
	canvas.image(m_backdrop, (w - backW) / 2, (h - backH) / 2, nullptr, scale);
	// The clouds drift over the sky, the band of them again behind it
	const auto cloudsW = static_cast<int>(m_clouds.getWidth());
	if (cloudsW > 0) {
		const auto shift = static_cast<int>((m_time / 45) % static_cast<unsigned int>(cloudsW));
		canvas.image(m_clouds, -shift, 10);
		canvas.image(m_clouds, cloudsW - shift, 10);
	}
	// The hero, big, on the meadow, breathing
	const auto bob = (m_time / 400) % 2 == 0 ? 0 : 3;
	canvas.image(m_hero, w / 2 - 250 - static_cast<int>(m_hero.getWidth()) / 2, h - 120 - static_cast<int>(m_hero.getHeight()) - bob, nullptr, 0.8F, 255, true);
	// The title
	canvas.text("Smash & Dash", Style(76, Theme::color("white"), 3), w / 2, h * 9 / 100, Ui::Align::Center);
	canvas.text("Un monde nouveau à chaque partie", Style(24, Theme::color("title.motto"), 3), w / 2, h * 9 / 100 + 100, Ui::Align::Center);
}

void StateTitle::renderMenu(Ui::Canvas& canvas) const {
	for (auto i = 0u; i < m_entries.size(); i++) {
		const auto box = entryBox(i);
		const auto selected = i == m_choices.selected();
		canvas.panel(selected ? "focus" : "paper", box, 16, selected ? 255 : 235);
		canvas.text(m_entries[i].label, Style(20, selected ? Theme::color("white") : Theme::color("ink")), box.x + 20, box.y + 6, Ui::Align::Left);
		canvas.text(m_entries[i].detail, Style(14, selected ? Theme::color("title.detail.focus") : Theme::color("soft.title")), box.x + 20, box.y + 30, Ui::Align::Left);
		if (!m_entries[i].save.empty()) {
			const auto button = removeBox(i);
			canvas.panel("dark", button, 10, 235);
			canvas.text("Supprimer", Style(14, Theme::color("white")), button.x + button.w / 2, button.y + 7, Ui::Align::Center);
		} else if (selected) {
			canvas.text(">", Style(24, Theme::color("white")), box.x + box.w - 30, box.y + 12, Ui::Align::Left);
		}
	}
	if (!m_notice.empty()) {
		canvas.text(m_notice, Style(16, Theme::color("white"), 3), m_screen.x / 2 + 90, m_screen.y - 56, Ui::Align::Center);
	}
	canvas.text("W / S : choisir    Entrée : valider    Retour arrière : supprimer", Style(14, Theme::color("white"), 3), m_screen.x / 2 + 90, m_screen.y - 32, Ui::Align::Center);
}

void StateTitle::renderConfirm(Ui::Canvas& canvas) const {
	const auto first = confirmBox(0);
	const auto question = ska::Rectangle{ first.x, first.y - 96, first.w, 82 };
	canvas.panel("paper", question, 16, 245);
	canvas.text("Supprimer la partie " + m_removed + " ?", Style(22, Theme::color("ink")), question.x + question.w / 2, question.y + 14, Ui::Align::Center);
	canvas.text("Son monde et sa progression seront perdus", Style(14, Theme::color("warning")), question.x + question.w / 2, question.y + 50, Ui::Align::Center);
	const char* labels[ConfirmChoices] = { "Non, la garder", "Oui, la supprimer" };
	for (auto i = 0u; i < ConfirmChoices; i++) {
		const auto box = confirmBox(i);
		const auto selected = i == m_confirm.selected();
		canvas.panel(selected ? "focus" : "paper", box, 16, selected ? 255 : 235);
		canvas.text(labels[i], Style(20, selected ? Theme::color("white") : Theme::color("ink")), box.x + 20, box.y + 14, Ui::Align::Left);
	}
	canvas.text("W / S : choisir    Entrée : valider    Échap : annuler", Style(14, Theme::color("white"), 3), m_screen.x / 2 + 90, m_screen.y - 32, Ui::Align::Center);
}

void StateTitle::renderLoading(Ui::Canvas& canvas) const {
	const auto w = 520;
	const auto h = 132;
	const auto x = (m_screen.x - w) / 2 + 90;
	const auto y = m_screen.y * 50 / 100;
	canvas.panel("paper", ska::Rectangle{ x, y, w, h }, 16, 245);
	if (m_mode == Mode::Failed) {
		canvas.text("Le monde n'a pas pu être généré", Style(20, Theme::color("warning")), x + w / 2, y + 22, Ui::Align::Center);
		canvas.text(m_error.substr(0, 70), Style(14, Theme::color("soft.title")), x + w / 2, y + 60, Ui::Align::Center);
		return;
	}
	const auto generating = m_writer != nullptr;
	canvas.text(generating ? "Génération du monde" : "Chargement", Style(22, Theme::color("ink")), x + w / 2, y + 16, Ui::Align::Center);
	if (generating) {
		canvas.text("Graine " + std::to_string(m_seed) + " · " + m_writer->stage(), Style(14, Theme::color("soft.title")), x + w / 2, y + 50, Ui::Align::Center);
	}
	// The progress bar
	auto bar = Ui::Bar{};
	bar.ratio = static_cast<float>(generating ? m_writer->progress() : 1.0);
	canvas.bar(ska::Rectangle{ x + 30, y + 82, w - 60, 20 }, bar);
}
