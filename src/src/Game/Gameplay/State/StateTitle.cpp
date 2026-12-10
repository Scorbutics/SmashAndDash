#include "../../Audio/Musics.h"
#include "Audio/Music.h"
#include "Core/Data/Events/SoundEvent.h"
#include "Game/__internalConfig/LoggerConfig.h"
#include <algorithm>
#include <cmath>
#include "StateTitle.h"
#include "../World/Chunks/WorldGeneration.h"
#include "../../Graphic/GUI/LargeText.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "../../Utils/IDs.h"
#include "../Data/SaveSlots.h"
#include "../World/Generation/InfiniteFiles.h"
#include "../World/Chunks/ChunkGenerator.h"

namespace {
	constexpr int EntryWidth = 460;
	constexpr int EntryHeight = 66;
	constexpr int EntryGap = 2;
	constexpr std::size_t MaxSaves = 4;
	constexpr int RemoveWidth = 108;
	constexpr std::size_t ConfirmChoices = 2;
	// (ms) "Oui" can be under the "Supprimer" button : a double click does not remove
	constexpr unsigned int ConfirmClickDelay = 500;

	// "text" (Data/Ui/title.ini), its "{name}" replaced
	std::string Fill(std::string text, const std::string& name, const std::string& value) {
		const auto at = text.find("{" + name + "}");
		return at == std::string::npos ? text : text.replace(at, name.size() + 2, value);
	}

	bool Inside(const ska::Rectangle& box, const ska::InputContextManager& icm) {
		const auto& position = icm.getRanges()[ska::MousePos];
		return position.x >= box.x && position.x < box.x + box.w && position.y >= box.y && position.y < box.y + box.h;
	}

	// The fonts : 0 the texts, 1 the titles, 2 the notes
	Ui::TextStyle Style(unsigned int size, ska::Color color, unsigned int font = 0) {
		auto style = Ui::TextStyle{};
		style.size = size;
		style.color = color;
		style.font = font;
		return style;
	}

	// A sheet of papyrus, on a wash when it is chosen
	void Sheet(Ui::Canvas& canvas, const ska::Rectangle& box, bool selected) {
		canvas.panel("scrap", box);
		if (selected) {
			const auto tint = Theme::color("ochre.deep");
			canvas.panel("wash", ska::Rectangle{ box.x + 6, box.y + 5, box.w - 12, box.h - 14 }, 24, 190, &tint);
		}
	}
}

StateTitle::StateTitle(CreatureGameEventDispatcher& ged, std::function<void(const std::string&)> start, const std::string& direct) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&StateTitle::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&StateTitle::onMouse, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::GameEvent>(std::bind(&StateTitle::onGameEvent, this, std::placeholders::_1), ged),
	m_start(std::move(start)),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 10),
	m_texts("./Data/Ui/title.ini") {
	for (const auto* key : { "name", "motto", "continue", "no_world", "on_map", "new_game", "new_game_detail", "remove", "menu_keys", "remove_question",
		"remove_warning", "remove_no", "remove_yes", "remove_keys", "not_removed", "generating", "loading", "seed", "failed" }) {
		text(key);
	}
	m_backdrop.load("Menu/title/backdrop.png");
	m_clouds.load("Menu/title/clouds.png");
	m_hero.load("Menu/title/hero.png");
	// (A save given played at once, whatever packs it was played with : WGameCore said which are gone)
	if (!direct.empty()) {
		play(direct);
		return;
	}
	// Its music (Data/Music/music.ini [Music] title ; the one of the first map comes over it)
	const auto title = Musics{}.named("title");
	if (!title.empty()) {
		auto music = ska::Music{ title };
		auto event = ska::SoundEvent{ &music, ska::SoundEventType::PLAY_MUSIC };
		ged.ska::Observable<ska::SoundEvent>::notifyObservers(event);
	}
	listEntries();
}

std::string StateTitle::text(const std::string& key) const {
	return m_texts.get<std::string>("Title " + key);
}

void StateTitle::listEntries() {
	m_entries.clear();
	for (const auto& slot : SaveSlots::List()) {
		if (m_entries.size() >= MaxSaves) {
			break;
		}
		const auto detail = !slot.missing.empty() ? Fill(text("missing_packs"), "packs", slot.missing) : slot.map.empty() ? text("no_world") : Fill(text("on_map"), "map", slot.map);
		m_entries.push_back(Entry{ Fill(text("continue"), "save", slot.name), detail, slot.name, slot.missing });
	}
	m_entries.push_back(Entry{ text("new_game"), text("new_game_detail"), "", "" });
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
		m_notice = Fill(text("not_removed"), "save", m_removed);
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
	} else if (!entry.missing.empty() && m_warned != entry.save) {
		// (A save played with packs not in play : said once, played when chosen again ; their lands stay as they were written, the rest blank,
		// their chromis set aside until they come back, SCRIPTING.md "The lands in the saves")
		m_notice = Fill(Fill(text("needs_packs"), "save", entry.save), "packs", entry.missing);
		m_warned = entry.save;
		SLOG(ska::LogLevel::Warn) << "Title : the save " << entry.save << " was played with the packs " << entry.missing << ", not in play";
	} else {
		play(entry.save);
	}
}

void StateTitle::play(const std::string& save) {
	m_save = save;
	if (!SaveSlots::Exists(save)) {
		SaveSlots::Create(save, SaveSlots::NewSeed());
	}
	SaveSlots::UseLands(save);
	const auto seed = SaveSlots::WorldToGenerate(save);
	m_mode = Mode::Loading;
	m_framesShown = 0;
	if (seed) {
		m_seed = *seed;
		m_writer = std::make_unique<chunks::WorldGeneration>(*seed, SaveSlots::WorldPath(save), SaveSlots::WorldPath(save));
		SLOG(ska::LogLevel::Info) << "Title : the world of " << save << " (seed " << *seed << ") is generated";
	}
}

void StateTitle::onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) {
	m_time += ellapsedTime;
	// Loading : the world generated away from the game (chunks::WorldGeneration), once the loading screen has been shown ; drawn meanwhile
	if (m_mode == Mode::Loading && m_framesShown++ > 0) {
		try {
			if (m_writer != nullptr && !m_writer->done()) {
				drawables.add(m_layer);
				return;
			}
			if (m_writer != nullptr && !m_writer->error().empty()) {
				throw std::runtime_error{ m_writer->error() };
			}
			if (m_writer != nullptr) {
				SaveSlots::WorldGenerated(m_save, m_seed, m_writer->start());
				// The game writes the chunks further, from the region planned here
				if (auto writer = m_writer->release()) {
					chunks::HandOver(std::move(writer));
				}
				m_writer = nullptr;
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
	const auto top = h * 7 / 100;
	const auto motto = Ui::LargeText() ? 490 : 390;
	canvas.stretch("stroke.banner", ska::Rectangle{ w / 2 - 370, top - 8, 740, 132 }, Theme::color("ink", 240));
	canvas.text(text("name"), Style(82, Theme::color("paper.sheet"), 1), w / 2, top - 2, Ui::Align::Center);
	canvas.stretch("stroke.line", ska::Rectangle{ w / 2 - 190, top + 100, 380, 10 }, Theme::color("seal"));
	canvas.panel("scrap", ska::Rectangle{ w / 2 - motto / 2, top + 122, motto, 46 });
	canvas.text(text("motto"), Style(21, Theme::color("ink"), 2), w / 2, top + 129, Ui::Align::Center);
}

void StateTitle::renderMenu(Ui::Canvas& canvas) const {
	for (auto i = 0u; i < m_entries.size(); i++) {
		const auto box = entryBox(i);
		const auto selected = i == m_choices.selected();
		Sheet(canvas, box, selected);
		canvas.text(m_entries[i].label, Style(22, Theme::color("ink"), 1), box.x + 22, box.y + 7, Ui::Align::Left);
		canvas.text(m_entries[i].detail, Style(16, Theme::color("graphite"), 2), box.x + 22, box.y + 34, Ui::Align::Left);
		if (!m_entries[i].save.empty()) {
			const auto button = removeBox(i);
			canvas.panel("pencil", button);
			canvas.text(text("remove"), Style(16, Theme::color("seal"), 2), button.x + button.w / 2, button.y + button.h / 2 - 12, Ui::Align::Center);
		}
	}
	if (!m_notice.empty()) {
		canvas.text(m_notice, Style(18, Theme::color("seal"), 2), m_screen.x / 2 + 90, m_screen.y - 58, Ui::Align::Center);
	}
	canvas.text(text("menu_keys"), Style(17, Theme::color("ink"), 2), m_screen.x / 2 + 90, m_screen.y - 34, Ui::Align::Center);
}

void StateTitle::renderConfirm(Ui::Canvas& canvas) const {
	const auto first = confirmBox(0);
	const auto question = ska::Rectangle{ first.x, first.y - 96, first.w, 82 };
	canvas.panel("scrap", question);
	canvas.text(Fill(text("remove_question"), "save", m_removed), Style(23, Theme::color("ink"), 1), question.x + question.w / 2, question.y + 10, Ui::Align::Center);
	canvas.text(text("remove_warning"), Style(17, Theme::color("seal"), 2), question.x + question.w / 2, question.y + 44, Ui::Align::Center);
	const std::string labels[ConfirmChoices] = { text("remove_no"), text("remove_yes") };
	for (auto i = 0u; i < ConfirmChoices; i++) {
		const auto box = confirmBox(i);
		Sheet(canvas, box, i == m_confirm.selected());
		canvas.text(labels[i], Style(21, Theme::color("ink"), 1), box.x + 22, box.y + 16, Ui::Align::Left);
	}
	canvas.text(text("remove_keys"), Style(17, Theme::color("ink"), 2), m_screen.x / 2 + 90, m_screen.y - 34, Ui::Align::Center);
}

void StateTitle::renderLoading(Ui::Canvas& canvas) const {
	const auto w = 520;
	const auto h = 132;
	const auto x = (m_screen.x - w) / 2 + 90;
	const auto y = m_screen.y * 50 / 100;
	canvas.panel("sheet", ska::Rectangle{ x, y, w, h });
	if (m_mode == Mode::Failed) {
		canvas.text(text("failed"), Style(22, Theme::color("seal"), 1), x + w / 2, y + 22, Ui::Align::Center);
		canvas.text(m_error.substr(0, 70), Style(17, Theme::color("graphite"), 2), x + w / 2, y + 60, Ui::Align::Center);
		return;
	}
	const auto generating = m_writer != nullptr;
	canvas.text(text(generating ? "generating" : "loading"), Style(25, Theme::color("ink"), 1), x + w / 2, y + 14, Ui::Align::Center);
	if (generating) {
		canvas.text(Fill(Fill(text("seed"), "seed", std::to_string(m_seed)), "stage", m_writer->stage()), Style(17, Theme::color("graphite"), 2), x + w / 2, y + 48, Ui::Align::Center);
	}
	// The progress bar
	auto bar = Ui::Bar{};
	bar.ratio = static_cast<float>(generating ? m_writer->progress() : 1.0);
	canvas.bar(ska::Rectangle{ x + 30, y + 82, w - 60, 20 }, bar);
}
