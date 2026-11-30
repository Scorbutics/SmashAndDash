#include "Game/__internalConfig/LoggerConfig.h"
#include "TrainerMenu.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include "Base/IO/Readers/IniReader.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "Core/Inputs/InputRange.h"
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/CustomEntityManager.h"
#include "../../Gameplay/Control/PlayerControls.h"
#include "../../Gameplay/Data/Bag.h"
#include "../../Gameplay/Data/ItemUse.h"
#include "../../Gameplay/Data/Settings.h"
#include "../../Gameplay/Data/Team.h"
#include "../../Gameplay/Fight/BattleRules.h"
#include "../../Gameplay/Fight/Moveset.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Script/ScriptConstants.h"
#include "../../Utils/IDs.h"

namespace {
	const ska::Color Ink = Ui::Ink;
	const ska::Color White = Ui::White;
	const ska::Color Soft{ 96, 104, 120, 255 };
	const ska::Color Gold{ 255, 214, 90, 255 };
	const char* TabNames[] = { "Équipe", "Sac", "Carnet", "Options", "Fermer" };
	const char* TabDetails[] = { "Vos Pokémon", "Vos objets", "Vos rencontres", "Le son, l'affichage", "Retour au jeu" };
	const char* ActionNames[] = { "Résumé", "Déplacer", "Relâcher", "Retour" };
	const char* OptionNames[] = { "Volume général", "Musique", "Effets sonores", "Météo", "Brouillard" };
	constexpr int Tabs = 5;
	// The tabs
	constexpr int TeamTab = 0;
	constexpr int BagTab = 1;
	constexpr int CarnetTab = 2;
	constexpr int OptionsTab = 3;
	constexpr int CloseTab = 4;
	// The grid of a page of the Carnet
	constexpr int CarnetColumns = 4;
	// The ink of the Carnet
	const ska::Color Sumi{ 46, 40, 32, 255 };
	const ska::Color Parchment{ 246, 238, 214, 255 };
	constexpr int Actions = 4;
	// The PC : a page
	constexpr int BoxColumns = 6;
	constexpr int BoxRows = 5;
	constexpr int BoxPage = BoxColumns * BoxRows;
	constexpr int Options = 5;

	Ui::TextStyle Style(unsigned int size, ska::Color color, int outline = 0, float alpha = 255.F) {
		auto style = Ui::TextStyle{};
		style.size = size;
		style.color = color;
		style.outline = outline;
		style.alpha = static_cast<unsigned char>(std::clamp(alpha, 0.F, 255.F));
		return style;
	}

	ska::Color TypeColor(const std::string& type) {
		if (type == "Feu") { return ska::Color{ 236, 92, 48, 255 }; }
		if (type == "Eau") { return ska::Color{ 64, 130, 236, 255 }; }
		if (type == "Plante") { return ska::Color{ 78, 178, 76, 255 }; }
		if (type == "Electrique") { return ska::Color{ 222, 180, 20, 255 }; }
		if (type == "Vol") { return ska::Color{ 120, 150, 230, 255 }; }
		if (type == "Poison") { return ska::Color{ 160, 70, 170, 255 }; }
		if (type == "Sol") { return ska::Color{ 190, 150, 70, 255 }; }
		if (type == "Insecte") { return ska::Color{ 150, 180, 40, 255 }; }
		if (type == "Tenebres") { return ska::Color{ 90, 70, 80, 255 }; }
		if (type == "Dragon") { return ska::Color{ 100, 60, 220, 255 }; }
		if (type == "Acier") { return ska::Color{ 150, 160, 180, 255 }; }
		return ska::Color{ 150, 140, 120, 255 };
	}

	bool Inside(const ska::Rectangle& box, const ska::Point<int>& point) {
		return point.x >= box.x && point.x < box.x + box.w && point.y >= box.y && point.y < box.y + box.h;
	}

	// A type as a pill
	int TypePill(const Ui::Canvas& canvas, const std::string& type, int x, int y) {
		if (type.empty() || type == "Aucun") {
			return 0;
		}
		auto label = type;
		std::transform(label.begin(), label.end(), label.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
		const auto width = 16 + static_cast<int>(label.size()) * 8;
		canvas.fill(TypeColor(type), ska::Rectangle{ x, y, width, 20 });
		canvas.fill(ska::Color{ 255, 255, 255, 60 }, ska::Rectangle{ x, y, width, 6 });
		canvas.text(label, Style(12, White), x + width / 2, y + 3, Ui::Align::Center);
		return width + 6;
	}
}

TrainerMenu::TrainerMenu(CustomEntityManager& em, PokemonGameEventDispatcher& ged, WorldState& worldState, Settings& settings) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&TrainerMenu::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&TrainerMenu::onMouse, this, std::placeholders::_1), ged),
	ska::SubObserver<InterfaceEvent>(std::bind(&TrainerMenu::onInterface, this, std::placeholders::_1), ged),
	m_entities(em),
	m_worldState(worldState),
	m_settings(settings),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY - 1),
	m_ball("./Sprites/Fight/pokeball.png") {
}

ska::Point<int> TrainerMenu::screen() const {
	return m_worldState.getCamera().getScreenSize();
}

bool TrainerMenu::available() const {
	return !m_hidden && m_worldState.battleStage() == nullptr && !m_worldState.dialogOpen() && m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER) != nullptr;
}

bool TrainerMenu::onInterface(InterfaceEvent& event) {
	m_hidden = event.hidden;
	if (m_hidden) {
		close();
	}
	return true;
}

void TrainerMenu::open(Mode mode) {
	if (!available()) {
		return;
	}
	if (m_mode == Mode::Closed) {
		m_openTime = 0;
		// The trainer waits : it does not walk, nor talk nor open (its controls are held)
		if (const auto* trainer = m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER); trainer != nullptr) {
			HoldPlayerControls(m_entities, *trainer);
			m_heldTrainer = *trainer;
		}
		m_worldState.setMenuOpen(true);
	}
	m_mode = mode;
	reload();
	m_tab = mode == Mode::Bag ? BagTab : (mode == Mode::Options ? OptionsTab : (mode == Mode::Team ? TeamTab : (mode == Mode::Carnet ? CarnetTab : m_tab)));
}

void TrainerMenu::close() {
	if (m_mode == Mode::Closed) {
		return;
	}
	m_mode = Mode::Closed;
	m_movingFrom = -1;
	if (m_heldTrainer.has_value()) {
		ReleasePlayerControls(m_entities, *m_heldTrainer);
		m_heldTrainer.reset();
	}
	m_worldState.setMenuOpen(false);
}

TrainerMenu::Member TrainerMenu::load(const Team& team, const int index) const {
	auto& rules = m_worldState.getBattleRules();
	const auto pokemon = team.member(index);
	const auto moves = pokemon->skills;
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(pokemon->id) + ".ini" };
	auto member = Member{};
	member.index = index;
	member.id = pokemon->id;
	member.name = data.exists("Description name") ? data.get<std::string>("Description name") : "?";
	member.type1 = data.exists("Description type1") ? data.get<std::string>("Description type1") : "";
	member.type2 = data.exists("Description type2") ? data.get<std::string>("Description type2") : "";
	const auto needed = data.exists("Experience level_1_exp_needed") ? data.get<int>("Experience level_1_exp_needed") : 0;
	member.level = rules.level(pokemon->experience, needed);
	member.maxHp = std::max(1, rules.maxHp(data.exists("BaseStats hp") ? data.get<int>("BaseStats hp") : 10, member.level));
	member.hp = std::clamp(pokemon->hp, 0, member.maxHp);
	const auto start = rules.levelExperience(member.level, needed);
	const auto next = rules.levelExperience(member.level + 1, needed);
	member.experience = next > start ? std::clamp(static_cast<float>(pokemon->experience - start) / static_cast<float>(next - start), 0.F, 1.F) : 0.F;
	const auto learnable = LearnableSkills(data);
	for (const auto skill : moves) {
		const auto found = std::find_if(learnable.begin(), learnable.end(), [skill](const LearnableSkill& s) { return s.index == skill; });
		if (found == learnable.end()) {
			continue;
		}
		member.skills.push_back(found->name);
		auto reader = ska::IniReader{};
		member.skillTypes.push_back(reader.load(found->file) && reader.exists("Description type") ? reader.get<std::string>("Description type") : "");
	}
	return member;
}

void TrainerMenu::reload() {
	auto& rules = m_worldState.getBattleRules();
	const auto team = Team{ m_worldState.getSaveGame().getPathName() };
	m_team.clear();
	for (auto index = 0; index < team.size(); index++) {
		if (!team.member(index).has_value()) {
			continue;
		}
		// (Its moveset is chosen and saved, the first time)
		TeamMoveset(m_worldState, index);
		m_team.push_back(load(team, index));
	}
	m_box.clear();
	if (m_mode == Mode::Box || m_mode == Mode::BoxActions || m_mode == Mode::BoxSwap || (m_mode == Mode::Release && m_releaseFromBox)) {
		const auto box = Team::Box(m_worldState.getSaveGame().getPathName());
		const auto count = box.size();
		for (auto index = 0; index < count; index++) {
			m_box.push_back(load(box, index));
		}
		m_boxCursor = std::clamp(m_boxCursor, 0, std::max(0, count - 1));
		m_boxTeam = std::clamp(m_boxTeam, 0, std::max(0, static_cast<int>(m_team.size()) - 1));
	}
	m_leadId = m_team.empty() ? -1 : m_team.front().id;
	auto& bag = m_worldState.getBag();
	m_items.clear();
	for (const auto id : bag.items()) {
		const auto data = Bag::data(id);
		auto item = Item{};
		item.id = id;
		item.amount = bag.count(id);
		item.name = data.has_value() ? data->name : "?";
		item.description = data.has_value() ? data->description : "";
		item.heal = data.has_value() && data->heal > 0;
		item.capture = data.has_value() && data->capture;
		m_items.push_back(std::move(item));
	}
	m_money = bag.money();
	m_carnetPages.clear();
	for (auto& page : rules.carnetPages()) {
		m_carnetPages.push_back(CarnetPage{ std::move(page.name), std::move(page.species) });
	}
	m_carnetPage = std::clamp(m_carnetPage, 0, std::max(0, static_cast<int>(m_carnetPages.size()) - 1));
	m_teamCursor = std::clamp(m_teamCursor, 0, std::max(0, static_cast<int>(m_team.size()) - 1));
	m_bagCursor = std::clamp(m_bagCursor, 0, std::max(0, static_cast<int>(m_items.size()) - 1));
}

void TrainerMenu::notice(std::string text) {
	m_notice = std::move(text);
	m_noticeAge = 0;
}

void TrainerMenu::refresh(unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	m_openTime += ellapsedTime;
	m_noticeAge += ellapsedTime;
	// A battle (or a hidden interface) : the menu closes
	if (m_mode != Mode::Closed && !available()) {
		close();
	}
	// The PC, asked for by a script : once its messages are closed
	if (m_mode == Mode::Closed && available() && !m_worldState.prompt().active && m_worldState.takeBox()) {
		m_boxSide = 0;
		m_boxCursor = m_boxTeam = 0;
		open(Mode::Box);
	}
	// The card of the team : the first Pokemon (it changes : a capture, a script)
	m_leadCheck += ellapsedTime;
	if (m_mode == Mode::Closed && m_leadCheck >= 1500) {
		m_leadCheck = 0;
		const auto first = Team{ m_worldState.getSaveGame().getPathName() }.member(0);
		m_leadId = first.has_value() ? first->id : -1;
	}
	// A choice asked by a script
	const auto& prompt = m_worldState.prompt();
	if (prompt.active && !m_promptShown) {
		m_promptShown = true;
		m_promptChoice = Ui::ChoiceList{};
		m_promptChoice.setCount(prompt.choices.size());
	} else if (!prompt.active) {
		m_promptShown = false;
	}
}

void TrainerMenu::graphicUpdate(ska::DrawableContainer& drawables) {
	drawables.add(m_layer);
}

bool TrainerMenu::onKey(ska::InputKeyEvent& event) {
	const auto& toggles = event.icm.getToggles();
	const auto& actions = event.icm.getActions();
	const auto pressed = [&](ska::InputToggle toggle) { return toggles[toggle] && !m_lastToggles[toggle]; };
	const auto confirmKey = actions[ska::DoAction];
	const auto backKey = actions[ska::Cancel] || actions[ska::DeleteChar];
	const auto menuKey = actions[ska::Menu];
	const auto confirmed = confirmKey && !m_lastConfirm;
	const auto backed = backKey && !m_lastBack;
	const auto menu = menuKey && !m_lastMenu;
	const auto dx = (pressed(ska::MoveRight) ? 1 : 0) - (pressed(ska::MoveLeft) ? 1 : 0);
	const auto dy = (pressed(ska::MoveDown) ? 1 : 0) - (pressed(ska::MoveUp) ? 1 : 0);

	// A choice asked by a script comes first (on the map, in a battle)
	auto& prompt = m_worldState.prompt();
	if (prompt.active && m_promptShown && !prompt.answer.has_value()) {
		if (m_promptChoice.keys(event.icm)) {
			prompt.answer = static_cast<int>(m_promptChoice.selected());
		} else if (backed) {
			prompt.answer = -1;
		}
	} else if (m_mode == Mode::Closed) {
		if (menu) {
			open(Mode::Tabs);
		}
	} else if (menu) {
		close();
	} else if (backed) {
		back();
	} else if (confirmed) {
		confirm();
	} else if (dx != 0 || dy != 0) {
		move(dx, dy);
	}
	m_lastToggles = toggles;
	m_lastConfirm = confirmKey;
	m_lastBack = backKey;
	m_lastMenu = menuKey;
	return true;
}

bool TrainerMenu::onMouse(ska::InputMouseEvent& event) {
	const auto& position = event.icm.getRanges()[ska::MousePos];
	const auto click = event.icm.getActions()[ska::LClic];
	const auto clicked = click && !m_lastClick;
	m_lastClick = click;
	if (position.x == 0 && position.y == 0) {
		return true;
	}
	const auto at = ska::Point<int>{ static_cast<int>(position.x), static_cast<int>(position.y) };
	auto& prompt = m_worldState.prompt();
	for (const auto& hit : m_hits) {
		if (!Inside(hit.box, at)) {
			continue;
		}
		// The choice of a script
		if (prompt.active && hit.mode == Mode::Closed && hit.index >= 100) {
			const auto choice = static_cast<std::size_t>(hit.index - 100);
			m_promptChoice.select(choice);
			if (clicked && !prompt.answer.has_value()) {
				prompt.answer = static_cast<int>(choice);
			}
			return true;
		}
		if (prompt.active) {
			continue;
		}
		switch (hit.mode) {
		case Mode::Closed:
			// A card at the bottom : it opens its page
			if (clicked) {
				open(hit.index == 0 ? Mode::Team : (hit.index == 1 ? Mode::Bag : (hit.index == 2 ? Mode::Carnet : Mode::Options)));
			}
			break;
		case Mode::Tabs:
			m_tab = hit.index;
			if (clicked) {
				m_mode = Mode::Tabs;
				confirm();
			}
			break;
		case Mode::Team:
		case Mode::Moving:
			if (m_mode == Mode::Team || m_mode == Mode::Moving || m_mode == Mode::Tabs) {
				m_teamCursor = hit.index;
				if (clicked) {
					if (m_mode == Mode::Tabs) {
						m_mode = Mode::Team;
					}
					confirm();
				}
			}
			break;
		case Mode::TeamActions:
			if (m_mode == Mode::TeamActions) {
				m_actionCursor = hit.index;
				if (clicked) {
					confirm();
				}
			}
			break;
		case Mode::Bag:
			if (m_mode == Mode::Bag || m_mode == Mode::Tabs) {
				m_bagCursor = hit.index;
				if (clicked) {
					m_mode = Mode::Bag;
					confirm();
				}
			}
			break;
		case Mode::BagTarget:
			if (m_mode == Mode::BagTarget) {
				m_targetCursor = hit.index;
				if (clicked) {
					confirm();
				}
			}
			break;
		case Mode::Options:
			if (m_mode == Mode::Options || m_mode == Mode::Tabs) {
				m_mode = Mode::Options;
				const auto row = hit.index % 10;
				m_optionCursor = row;
				if (clicked) {
					if (hit.index >= 10 && row < 3) {
						// On a slider : the volume where it is clicked
						const auto value = std::clamp(static_cast<float>(at.x - hit.box.x) / static_cast<float>(std::max(1, hit.box.w)), 0.F, 1.F);
						if (row == 0) {
							m_settings.setMasterVolume(value);
						} else if (row == 1) {
							m_settings.setMusicVolume(value);
						} else {
							m_settings.setSoundVolume(value);
						}
					} else {
						option(row, 1);
					}
				}
			}
			break;
		case Mode::Box:
			if (m_mode == Mode::Box && clicked) {
				m_boxSide = hit.index >= 100 ? 1 : 0;
				(m_boxSide == 1 ? m_boxCursor : m_boxTeam) = hit.index >= 100 ? hit.index - 100 : hit.index;
				confirm();
			} else if (m_mode == Mode::BoxSwap && hit.index < 100) {
				m_boxTeam = hit.index;
				if (clicked) {
					confirm();
				}
			}
			break;
		case Mode::BoxActions:
			if (m_mode == Mode::BoxActions) {
				m_actionCursor = hit.index;
				if (clicked) {
					confirm();
				}
			}
			break;
		case Mode::Release:
			m_releaseChoice = hit.index;
			if (clicked) {
				confirm();
			}
			break;
		case Mode::BoxSwap:
			break;
		case Mode::Summary:
		case Mode::CarnetEntry:
			if (clicked) {
				back();
			}
			break;
		case Mode::Carnet:
			// A page of the list
			if (m_mode == Mode::Carnet || m_mode == Mode::CarnetGrid || m_mode == Mode::Tabs) {
				if (hit.index != m_carnetPage) {
					m_carnetCursor = 0;
				}
				m_carnetPage = hit.index;
				if (clicked) {
					m_mode = Mode::Carnet;
				}
			}
			break;
		case Mode::CarnetGrid:
			if (m_mode == Mode::Carnet || m_mode == Mode::CarnetGrid) {
				m_carnetCursor = hit.index;
				m_mode = Mode::CarnetGrid;
				if (clicked) {
					confirm();
				}
			}
			break;
		}
		return true;
	}
	return true;
}

void TrainerMenu::move(int dx, int dy) {
	const auto count = static_cast<int>(m_team.size());
	switch (m_mode) {
	case Mode::Tabs:
		if (dy != 0) {
			m_tab = (m_tab + dy + Tabs) % Tabs;
		} else if (dx > 0 && m_tab < CloseTab) {
			confirm();
		}
		break;
	case Mode::Carnet:
		// The pages : W S, D into its grid, A back to the tabs
		if (dy != 0 && !m_carnetPages.empty()) {
			const auto pages = static_cast<int>(m_carnetPages.size());
			m_carnetPage = (m_carnetPage + dy + pages) % pages;
			m_carnetCursor = 0;
		} else if (dx > 0) {
			confirm();
		} else if (dx < 0) {
			m_mode = Mode::Tabs;
		}
		break;
	case Mode::CarnetGrid: {
		const auto cells = m_carnetPages.empty() ? 0 : static_cast<int>(m_carnetPages[static_cast<std::size_t>(m_carnetPage)].species.size());
		if (dx < 0 && m_carnetCursor % CarnetColumns == 0) {
			m_mode = Mode::Carnet;
		} else if (cells > 0) {
			m_carnetCursor = std::clamp(m_carnetCursor + dx + CarnetColumns * dy, 0, cells - 1);
		}
		break;
	}
	case Mode::CarnetEntry: {
		// The other species of the page
		const auto cells = m_carnetPages.empty() ? 0 : static_cast<int>(m_carnetPages[static_cast<std::size_t>(m_carnetPage)].species.size());
		if (cells > 0) {
			m_carnetCursor = (m_carnetCursor + dx + dy + cells) % cells;
		}
		break;
	}
	case Mode::Team:
	case Mode::Moving:
		if (count == 0) {
			break;
		}
		if (dx < 0 && m_teamCursor % 2 == 0 && m_mode == Mode::Team) {
			m_mode = Mode::Tabs;
			break;
		}
		m_teamCursor = std::clamp(m_teamCursor + dx + 2 * dy, 0, count - 1);
		break;
	case Mode::Box: {
		const auto boxed = static_cast<int>(m_box.size());
		if (m_boxSide == 0) {
			if (dx > 0) {
				m_boxSide = 1;
			} else if (count > 0) {
				m_boxTeam = std::clamp(m_boxTeam + dy, 0, count - 1);
			}
		} else if (dx < 0 && (boxed == 0 || m_boxCursor % BoxColumns == 0)) {
			m_boxSide = 0;
		} else if (boxed > 0) {
			m_boxCursor = std::clamp(m_boxCursor + dx + BoxColumns * dy, 0, boxed - 1);
		}
		break;
	}
	case Mode::BoxActions: {
		const auto actions = static_cast<int>(boxActions().size());
		m_actionCursor = (m_actionCursor + dy + actions) % actions;
		break;
	}
	case Mode::BoxSwap:
		if (count > 0) {
			m_boxTeam = (m_boxTeam + dy + count) % count;
		}
		break;
	case Mode::Release:
		m_releaseChoice = 1 - m_releaseChoice;
		break;
	case Mode::TeamActions:
		m_actionCursor = (m_actionCursor + dy + Actions) % Actions;
		break;
	case Mode::Summary:
		if (count > 0) {
			m_teamCursor = (m_teamCursor + dx + dy + count) % count;
		}
		break;
	case Mode::Bag:
		if (dx < 0) {
			m_mode = Mode::Tabs;
		} else if (!m_items.empty()) {
			m_bagCursor = (m_bagCursor + dy + static_cast<int>(m_items.size())) % static_cast<int>(m_items.size());
		}
		break;
	case Mode::BagTarget:
		if (count > 0) {
			m_targetCursor = (m_targetCursor + dy + count) % count;
		}
		break;
	case Mode::Options:
		if (dy != 0) {
			m_optionCursor = (m_optionCursor + dy + Options) % Options;
		} else {
			option(m_optionCursor, dx);
		}
		break;
	default:
		break;
	}
}

void TrainerMenu::option(int row, int direction) {
	const auto step = 0.05F * static_cast<float>(direction);
	switch (row) {
	case 0:
		m_settings.setMasterVolume(std::clamp(m_settings.getMasterVolume() / 100.F + step, 0.F, 1.F));
		break;
	case 1:
		m_settings.setMusicVolume(std::clamp(m_settings.getMusicVolume() / 100.F + step, 0.F, 1.F));
		break;
	case 2:
		m_settings.setSoundVolume(std::clamp(m_settings.getSoundVolume() / 100.F + step, 0.F, 1.F));
		break;
	case 3:
		m_settings.setWeather(!m_settings.getWeatherActive());
		break;
	case 4:
		m_settings.setFog(!m_settings.getFogActive());
		break;
	default:
		break;
	}
}

void TrainerMenu::confirm() {
	switch (m_mode) {
	case Mode::Tabs:
		if (m_tab == CloseTab) {
			close();
		} else {
			m_mode = m_tab == TeamTab ? Mode::Team : (m_tab == BagTab ? Mode::Bag : (m_tab == CarnetTab ? Mode::Carnet : Mode::Options));
		}
		break;
	case Mode::Carnet:
		if (!m_carnetPages.empty()) {
			m_mode = Mode::CarnetGrid;
		}
		break;
	case Mode::CarnetGrid:
		// A species met : its page (an unknown one has none)
		if (carnetSpecies() > 0 && m_worldState.getCarnet().stage(carnetSpecies()) != Carnet::Stage::Unknown) {
			m_mode = Mode::CarnetEntry;
		}
		break;
	case Mode::CarnetEntry:
		m_mode = Mode::CarnetGrid;
		break;
	case Mode::Team:
		if (!m_team.empty()) {
			m_mode = Mode::TeamActions;
			m_actionCursor = 0;
		}
		break;
	case Mode::TeamActions:
		if (m_actionCursor == 0) {
			m_mode = Mode::Summary;
		} else if (m_actionCursor == 1 && m_team.size() > 1) {
			m_mode = Mode::Moving;
			m_movingFrom = m_teamCursor;
		} else if (m_actionCursor == 2) {
			if (Team{ m_worldState.getSaveGame().getPathName() }.spares(m_team[static_cast<std::size_t>(m_teamCursor)].index)) {
				m_releaseFromBox = false;
				m_releaseChoice = 0;
				m_mode = Mode::Release;
			} else {
				notice("Il te faut un Pokémon en état de se battre.");
			}
		} else {
			m_mode = Mode::Team;
		}
		break;
	case Mode::Moving:
		if (m_movingFrom >= 0 && m_movingFrom != m_teamCursor) {
			const auto name = m_team[static_cast<std::size_t>(m_movingFrom)].name;
			Team{ m_worldState.getSaveGame().getPathName() }.move(m_movingFrom, m_teamCursor);
			SLOG(ska::LogLevel::Info) << "Team : the Pokemon " << m_movingFrom << " goes to the place " << m_teamCursor;
			reload();
			notice(m_teamCursor == 0 ? name + " passe en tête de l'équipe !" : name + " change de place.");
		}
		m_movingFrom = -1;
		m_mode = Mode::Team;
		break;
	case Mode::Box:
		if (boxMember() != nullptr) {
			m_mode = Mode::BoxActions;
			m_actionCursor = 0;
		}
		break;
	case Mode::BoxActions:
		boxAction();
		break;
	case Mode::BoxSwap: {
		auto team = Team{ m_worldState.getSaveGame().getPathName() };
		auto box = Team::Box(m_worldState.getSaveGame().getPathName());
		const auto in = m_boxCursor < static_cast<int>(m_box.size()) ? m_box[static_cast<std::size_t>(m_boxCursor)] : Member{};
		const auto& out = m_team[static_cast<std::size_t>(m_boxTeam)];
		m_mode = Mode::Box;
		if (in.hp <= 0 && !team.spares(out.index)) {
			notice("Il te faut un Pokémon en état de se battre.");
		} else if (box.exchange(m_boxCursor, team, out.index)) {
			const auto text = in.name + " rejoint l'équipe, " + out.name + " va au PC.";
			SLOG(ska::LogLevel::Info) << "PC : exchanged " << in.id << " and " << out.id;
			reload();
			notice(text);
		}
		break;
	}
	case Mode::Release:
		release();
		break;
	case Mode::Summary:
		m_mode = Mode::Team;
		break;
	case Mode::Bag:
		if (m_items.empty()) {
			break;
		}
		if (m_items[static_cast<std::size_t>(m_bagCursor)].heal) {
			m_mode = Mode::BagTarget;
			m_targetCursor = 0;
		} else if (m_items[static_cast<std::size_t>(m_bagCursor)].capture) {
			notice("Elle se lance pendant un combat.");
		} else {
			notice("Ce n'est pas le moment de l'utiliser.");
		}
		break;
	case Mode::BagTarget:
		useItem(m_targetCursor);
		break;
	case Mode::Options:
		option(m_optionCursor, 1);
		break;
	default:
		break;
	}
}

void TrainerMenu::back() {
	switch (m_mode) {
	case Mode::Tabs:
		close();
		break;
	case Mode::Team:
	case Mode::Bag:
	case Mode::Options:
	case Mode::Carnet:
		m_mode = Mode::Tabs;
		break;
	case Mode::CarnetGrid:
		m_mode = Mode::Carnet;
		break;
	case Mode::CarnetEntry:
		m_mode = Mode::CarnetGrid;
		break;
	case Mode::Box:
		close();
		break;
	case Mode::BoxActions:
	case Mode::BoxSwap:
		m_mode = Mode::Box;
		break;
	case Mode::Release:
		m_mode = m_releaseFromBox ? Mode::Box : Mode::Team;
		break;
	case Mode::TeamActions:
	case Mode::Summary:
	case Mode::Moving:
		m_movingFrom = -1;
		m_mode = Mode::Team;
		break;
	case Mode::BagTarget:
		m_mode = Mode::Bag;
		break;
	default:
		break;
	}
}

const TrainerMenu::Member* TrainerMenu::boxMember() const {
	const auto& list = m_boxSide == 0 ? m_team : m_box;
	const auto index = m_boxSide == 0 ? m_boxTeam : m_boxCursor;
	return index >= 0 && index < static_cast<int>(list.size()) ? &list[static_cast<std::size_t>(index)] : nullptr;
}

std::vector<std::string> TrainerMenu::boxActions() const {
	if (m_boxSide == 0) {
		return { "Déposer", "Relâcher", "Retour" };
	}
	return { static_cast<int>(m_team.size()) < Team::MaxSize ? "Retirer" : "Échanger", "Relâcher", "Retour" };
}

void TrainerMenu::boxAction() {
	const auto* member = boxMember();
	if (member == nullptr || m_actionCursor == 2) {
		m_mode = Mode::Box;
		return;
	}
	auto team = Team{ m_worldState.getSaveGame().getPathName() };
	auto box = Team::Box(m_worldState.getSaveGame().getPathName());
	const auto name = member->name;
	m_mode = Mode::Box;
	if (m_boxSide == 0 && !team.spares(member->index)) {
		notice("Il te faut un Pokémon en état de se battre.");
	} else if (m_actionCursor == 1) {
		m_releaseFromBox = true;
		m_releaseChoice = 0;
		m_mode = Mode::Release;
	} else if (m_boxSide == 0) {
		if (!team.give(member->index, box)) {
			notice("Le PC est plein.");
			return;
		}
		SLOG(ska::LogLevel::Info) << "PC : " << name << " is put there";
		reload();
		notice(name + " est au PC.");
	} else if (static_cast<int>(m_team.size()) < Team::MaxSize) {
		if (box.give(member->index, team)) {
			SLOG(ska::LogLevel::Info) << "PC : " << name << " is taken back";
			reload();
			notice(name + " rejoint l'équipe !");
		}
	} else {
		m_mode = Mode::BoxSwap;
	}
}

void TrainerMenu::release() {
	const auto fromTeam = !m_releaseFromBox || m_boxSide == 0;
	const auto* member = m_releaseFromBox ? boxMember() : (m_teamCursor < static_cast<int>(m_team.size()) ? &m_team[static_cast<std::size_t>(m_teamCursor)] : nullptr);
	const auto next = m_releaseFromBox ? Mode::Box : Mode::Team;
	if (member == nullptr || m_releaseChoice == 0) {
		m_mode = next;
		return;
	}
	auto from = fromTeam ? Team{ m_worldState.getSaveGame().getPathName() } : Team::Box(m_worldState.getSaveGame().getPathName());
	const auto name = member->name;
	const auto done = (!fromTeam || from.spares(member->index)) && from.remove(member->index);
	m_mode = next;
	reload();
	SLOG(ska::LogLevel::Info) << "Release : " << name << (done ? " is released" : " stays");
	notice(done ? "Au revoir, " + name + " !" : "Il te faut un Pokémon en état de se battre.");
}

void TrainerMenu::useItem(int teamIndex) {
	if (m_items.empty() || teamIndex < 0 || teamIndex >= static_cast<int>(m_team.size())) {
		return;
	}
	const auto& item = m_items[static_cast<std::size_t>(m_bagCursor)];
	const auto& member = m_team[static_cast<std::size_t>(teamIndex)];
	const auto before = member.hp;
	const auto name = member.name;
	const auto itemName = item.name;
	if (UseItem(m_worldState, m_worldState.getBag(), item.id, member.index)) {
		reload();
		const auto after = teamIndex < static_cast<int>(m_team.size()) ? m_team[static_cast<std::size_t>(teamIndex)].hp : before;
		notice(name + " récupère " + std::to_string(std::max(0, after - before)) + " PV !");
		if (m_items.empty() || m_bagCursor >= static_cast<int>(m_items.size()) || m_items[static_cast<std::size_t>(m_bagCursor)].id != item.id || m_items[static_cast<std::size_t>(m_bagCursor)].amount <= 0) {
			m_mode = Mode::Bag;
		}
	} else {
		notice(itemName + " n'a aucun effet sur " + name + ".");
	}
}

const ska::Texture& TrainerMenu::charset(int id) const {
	auto found = m_charsets.find(id);
	if (found == m_charsets.end()) {
		found = m_charsets.emplace(id, ska::Texture{ ska::SpritePath::getInstance().getPath(SPRITEBANK_CHARSET, id) }).first;
	}
	return found->second;
}

void TrainerMenu::pokemon(Ui::Canvas& canvas, int id, int x, int y, float scale) const {
	if (id < 0) {
		return;
	}
	const auto& texture = charset(id);
	const auto frame = static_cast<int>(texture.getHeight()) / 8;
	if (frame <= 0) {
		return;
	}
	// From the front, its walk
	const auto column = static_cast<int>(m_time / 260) % 3;
	const auto clip = ska::Rectangle{ column * frame, 2 * frame, frame, frame };
	canvas.image(texture, x - frame / 2, y - frame, &clip, scale, 255, true);
}

void TrainerMenu::hint(Ui::Canvas& canvas, const std::string& text) const {
	const auto size = screen();
	canvas.text(text, Style(15, White, 2), size.x / 2, size.y - 30, Ui::Align::Center);
}

void TrainerMenu::render(Ui::Canvas& canvas) const {
	m_hits.clear();
	const auto size = screen();
	if (m_mode == Mode::Closed) {
		if (available()) {
			renderCards(canvas);
		}
	} else {
		const auto in = std::min(1.F, static_cast<float>(m_openTime) / 160.F);
		canvas.fill(ska::Color{ 10, 14, 30, static_cast<unsigned char>(130.F * in) }, ska::Rectangle{ 0, 0, size.x, size.y });
		const auto slide = static_cast<int>((1.F - in) * 40.F);
		const auto tabs = ska::Rectangle{ 32 - slide, 72, 230, size.y - 150 };
		const auto inBox = m_mode == Mode::Box || m_mode == Mode::BoxActions || m_mode == Mode::BoxSwap || (m_mode == Mode::Release && m_releaseFromBox);
		const auto content = inBox ? ska::Rectangle{ 32 + slide, 72, size.x - 64, size.y - 150 } : ska::Rectangle{ 280 + slide, 72, size.x - 312, size.y - 150 };
		// The header : the trainer, its money
		canvas.text(inBox ? "PC" : "Menu du dresseur", Style(30, White, 3), 36, 24, Ui::Align::Left);
		canvas.text("Argent : " + std::to_string(m_money), Style(22, Gold, 3), size.x - 36, 28, Ui::Align::Right);
		if (!inBox) {
			renderTabs(canvas, tabs);
		}
		canvas.panel("panel_small.png", content, 16, 245);
		switch (m_mode) {
		case Mode::Tabs:
			if (m_tab == 0) {
				renderTeam(canvas, content);
			} else if (m_tab == 1) {
				renderBag(canvas, content);
			} else if (m_tab == CarnetTab) {
				renderCarnet(canvas, content);
			} else if (m_tab == OptionsTab) {
				renderOptions(canvas, content);
			} else {
				canvas.text("À bientôt !", Style(26, Soft), content.x + content.w / 2, content.y + content.h / 2 - 16, Ui::Align::Center);
			}
			hint(canvas, "W S : choisir    Entrée / D : ouvrir    Échap : fermer");
			break;
		case Mode::Team:
		case Mode::TeamActions:
		case Mode::Moving:
			renderTeam(canvas, content);
			break;
		case Mode::Box:
		case Mode::BoxActions:
		case Mode::BoxSwap:
			renderBox(canvas, content);
			break;
		case Mode::Release:
			if (m_releaseFromBox) {
				renderBox(canvas, content);
			} else {
				renderTeam(canvas, content);
			}
			renderRelease(canvas, content);
			break;
		case Mode::Summary:
			renderSummary(canvas, content);
			hint(canvas, "A D : autre Pokémon    Échap : retour");
			break;
		case Mode::Bag:
		case Mode::BagTarget:
			renderBag(canvas, content);
			break;
		case Mode::Options:
			renderOptions(canvas, content);
			hint(canvas, "W S : choisir    A D : régler    Échap : retour");
			break;
		case Mode::Carnet:
		case Mode::CarnetGrid:
			renderCarnet(canvas, content);
			hint(canvas, m_mode == Mode::Carnet ? "W S : une page    D / Entrée : ses Pokémon    Échap : retour" : "W S A D : choisir    Entrée : sa page    Échap : retour");
			break;
		case Mode::CarnetEntry:
			renderCarnetEntry(canvas, content);
			hint(canvas, "A D : autre Pokémon    Échap : retour");
			break;
		default:
			break;
		}
		// A message (a Pokemon moved, an item used)
		if (!m_notice.empty() && m_noticeAge < 2600) {
			const auto alpha = 255.F * std::min(1.F, static_cast<float>(2600 - m_noticeAge) / 400.F);
			const auto box = ska::Rectangle{ content.x + content.w / 2 - 260, content.y + content.h - 64, 520, 46 };
			canvas.panel("panel_small_teal.png", box, 12, static_cast<unsigned char>(alpha));
			canvas.text(m_notice, Style(18, White, 0, alpha), box.x + box.w / 2, box.y + 12, Ui::Align::Center);
		}
	}
	renderPrompt(canvas);
}

void TrainerMenu::renderCards(Ui::Canvas& canvas) const {
	const auto size = screen();
	constexpr int Card = 76;
	constexpr int Gap = 10;
	const auto x0 = size.x - 4 * Card - 3 * Gap - 16;
	const auto y = size.y - Card - 16;
	const char* labels[] = { "Équipe", "Sac", "Carnet", "Options" };
	canvas.text("Tab : menu", Style(13, White, 2), x0 + (4 * Card + 3 * Gap) / 2, y - 22, Ui::Align::Center);
	for (auto i = 0; i < 4; i++) {
		const auto box = ska::Rectangle{ x0 + i * (Card + Gap), y, Card, Card };
		canvas.panel("panel_small.png", box, 12, 235);
		if (i == 0) {
			pokemon(canvas, m_leadId, box.x + Card / 2, box.y + Card - 14, 0.75F);
		} else if (i == 1) {
			const auto frame = static_cast<int>(m_ball.getHeight());
			const auto clip = ska::Rectangle{ 0, 0, frame, frame };
			canvas.image(m_ball, box.x + Card / 2 - frame / 2, box.y + 18, &clip, 2.4F);
		} else if (i == 2) {
			// The Carnet : a sketchbook, its open pages and an ink line
			const auto book = ska::Rectangle{ box.x + 16, box.y + 12, Card - 32, 34 };
			canvas.fill(Sumi, ska::Rectangle{ book.x - 2, book.y - 2, book.w + 4, book.h + 4 });
			canvas.fill(Parchment, book);
			canvas.fill(Sumi, ska::Rectangle{ book.x + book.w / 2 - 1, book.y, 2, book.h });
			for (auto k = 0; k < 3; k++) {
				canvas.fill(ska::Color{ 46, 40, 32, 150 }, ska::Rectangle{ book.x + 5, book.y + 8 + k * 8, book.w / 2 - 10, 2 });
			}
			canvas.fill(ska::Color{ 196, 74, 60, 255 }, ska::Rectangle{ book.x + book.w / 2 + 8, book.y + 9, book.w / 2 - 16, 16 });
		} else {
			// The options : three sliders
			for (auto k = 0; k < 3; k++) {
				const auto ly = box.y + 16 + k * 12;
				canvas.fill(Soft, ska::Rectangle{ box.x + 18, ly, Card - 36, 3 });
				const auto knob = box.x + 18 + (Card - 44) * ((k * 37 + 20) % 100) / 100;
				canvas.fill(Ui::Teal, ska::Rectangle{ knob, ly - 3, 8, 9 });
			}
		}
		canvas.text(labels[i], Style(13, Ink), box.x + Card / 2, box.y + Card - 22, Ui::Align::Center);
		m_hits.push_back(Hit{ box, Mode::Closed, i });
	}
}

void TrainerMenu::renderTabs(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	const auto focused = m_mode == Mode::Tabs;
	for (auto i = 0; i < Tabs; i++) {
		const auto box = ska::Rectangle{ area.x, area.y + i * 74, area.w, 64 };
		const auto selected = i == m_tab;
		canvas.panel(selected ? (focused ? "panel_small_teal.png" : "panel_small_dark.png") : "panel_small.png", box, 14, 240);
		const auto ink = selected ? White : Ink;
		canvas.text(TabNames[i], Style(22, ink), box.x + 20, box.y + 8, Ui::Align::Left);
		canvas.text(TabDetails[i], Style(13, selected ? ska::Color{ 220, 240, 240, 255 } : Soft), box.x + 20, box.y + 38, Ui::Align::Left);
		if (selected && focused) {
			const auto bob = static_cast<int>(3.F * std::sin(static_cast<float>(m_time) / 120.F));
			canvas.text(">", Style(24, White), box.x + box.w - 28 + bob, box.y + 16, Ui::Align::Left);
		}
		m_hits.push_back(Hit{ box, Mode::Tabs, i });
	}
}

void TrainerMenu::renderTeam(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	const auto focused = m_mode == Mode::Team || m_mode == Mode::TeamActions || m_mode == Mode::Moving;
	if (m_team.empty()) {
		canvas.text("Aucun Pokémon dans l'équipe.", Style(20, Soft), area.x + area.w / 2, area.y + 40, Ui::Align::Center);
		return;
	}
	const auto pad = 18;
	const auto cardW = (area.w - 3 * pad) / 2;
	const auto cardH = (area.h - 4 * pad - 40) / 3;
	for (auto i = 0; i < static_cast<int>(m_team.size()); i++) {
		const auto& member = m_team[static_cast<std::size_t>(i)];
		const auto box = ska::Rectangle{ area.x + pad + (i % 2) * (cardW + pad), area.y + pad + (i / 2) * (cardH + pad), cardW, cardH };
		const auto selected = focused && i == m_teamCursor;
		const auto moving = m_mode == Mode::Moving && i == m_movingFrom;
		const auto knocked = member.hp <= 0;
		canvas.panel(selected ? "panel_small_teal.png" : (knocked ? "panel_small_red.png" : "panel_small_dark.png"), box, 14, moving ? 140 : 240);
		pokemon(canvas, member.id, box.x + 54, box.y + cardH + 6, 1.7F);
		const auto textX = box.x + 110;
		canvas.text(member.name, Style(20, White), textX, box.y + 10, Ui::Align::Left);
		canvas.text("N. " + std::to_string(member.level), Style(16, Gold), box.x + box.w - 14, box.y + 12, Ui::Align::Right);
		auto bar = Ui::Bar{};
		bar.ratio = static_cast<float>(member.hp) / static_cast<float>(member.maxHp);
		bar.trail = bar.ratio;
		bar.fill = bar.ratio > 0.5F ? ska::Color{ 90, 210, 110, 255 } : (bar.ratio > 0.2F ? ska::Color{ 240, 200, 60, 255 } : ska::Color{ 230, 70, 60, 255 });
		canvas.bar(ska::Rectangle{ textX, box.y + 42, box.w - 110 - 18, 10 }, bar);
		canvas.text(knocked ? "K.O." : std::to_string(member.hp) + " / " + std::to_string(member.maxHp) + " PV", Style(13, White), textX, box.y + 58, Ui::Align::Left);
		auto px = textX;
		px += TypePill(canvas, member.type1, px, box.y + cardH - 30);
		TypePill(canvas, member.type2, px, box.y + cardH - 30);
		if (i == 0) {
			canvas.text("EN TÊTE", Style(11, Gold), box.x + box.w - 14, box.y + cardH - 24, Ui::Align::Right);
		}
		if (moving) {
			canvas.text("À DÉPLACER", Style(13, Gold, 2), box.x + box.w / 2, box.y + cardH / 2 - 8, Ui::Align::Center);
		}
		m_hits.push_back(Hit{ box, m_mode == Mode::Moving ? Mode::Moving : Mode::Team, i });
	}
	// The actions of the Pokemon chosen
	if (m_mode == Mode::TeamActions && m_teamCursor < static_cast<int>(m_team.size())) {
		const auto i = m_teamCursor;
		const auto cardX = area.x + pad + (i % 2) * (cardW + pad);
		const auto cardY = area.y + pad + (i / 2) * (cardH + pad);
		const auto menu = ska::Rectangle{ std::min(cardX + cardW - 60, area.x + area.w - 200), std::min(cardY + 20, area.y + area.h - 214), 190, 194 };
		canvas.panel("panel_small.png", menu, 14, 250);
		for (auto k = 0; k < Actions; k++) {
			const auto row = ska::Rectangle{ menu.x + 10, menu.y + 12 + k * 44, menu.w - 20, 38 };
			const auto selected = k == m_actionCursor;
			if (selected) {
				canvas.panel("panel_small_teal.png", row, 10, 255);
			}
			const auto disabled = k == 1 && m_team.size() < 2;
			canvas.text(ActionNames[k], Style(18, selected ? White : (disabled ? Soft : Ink)), row.x + 16, row.y + 8, Ui::Align::Left);
			m_hits.push_back(Hit{ row, Mode::TeamActions, k });
		}
	}
	if (m_mode == Mode::Moving) {
		hint(canvas, "W S A D : la nouvelle place    Entrée : poser    Échap : annuler");
	} else if (m_mode == Mode::TeamActions) {
		hint(canvas, "W S : choisir    Entrée : valider    Échap : retour");
	} else if (m_mode == Mode::Team) {
		hint(canvas, "W S A D : choisir    Entrée : actions    Échap : retour");
	}
}

void TrainerMenu::renderSummary(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	if (m_teamCursor >= static_cast<int>(m_team.size())) {
		return;
	}
	const auto& member = m_team[static_cast<std::size_t>(m_teamCursor)];
	// Its portrait, big, on a lit floor
	const auto left = ska::Rectangle{ area.x + 20, area.y + 20, area.w * 2 / 5, area.h - 40 };
	canvas.panel("panel_small_dark.png", left, 16, 240);
	canvas.fill(ska::Color{ 255, 255, 255, 30 }, ska::Rectangle{ left.x + 30, left.y + left.h - 90, left.w - 60, 24 });
	pokemon(canvas, member.id, left.x + left.w / 2, left.y + left.h - 40, 4.2F);
	canvas.text(member.name, Style(28, White), left.x + left.w / 2, left.y + 16, Ui::Align::Center);
	canvas.text("N. " + std::to_string(member.level), Style(18, Gold), left.x + left.w / 2, left.y + 54, Ui::Align::Center);
	m_hits.push_back(Hit{ left, Mode::Summary, 0 });

	auto x = left.x + left.w + 24;
	auto y = area.y + 26;
	const auto width = area.x + area.w - 24 - x;
	auto px = x;
	px += TypePill(canvas, member.type1, px, y);
	TypePill(canvas, member.type2, px, y);
	y += 40;
	canvas.text("Points de vie", Style(15, Soft), x, y, Ui::Align::Left);
	canvas.text(std::to_string(member.hp) + " / " + std::to_string(member.maxHp), Style(15, Ink), x + width, y, Ui::Align::Right);
	auto bar = Ui::Bar{};
	bar.ratio = static_cast<float>(member.hp) / static_cast<float>(member.maxHp);
	bar.trail = bar.ratio;
	bar.fill = bar.ratio > 0.5F ? ska::Color{ 90, 210, 110, 255 } : (bar.ratio > 0.2F ? ska::Color{ 240, 200, 60, 255 } : ska::Color{ 230, 70, 60, 255 });
	canvas.bar(ska::Rectangle{ x, y + 24, width, 12 }, bar);
	y += 52;
	canvas.text("Expérience", Style(15, Soft), x, y, Ui::Align::Left);
	auto xp = Ui::Bar{};
	xp.ratio = member.experience;
	xp.trail = xp.ratio;
	xp.fill = ska::Color{ 80, 170, 240, 255 };
	canvas.bar(ska::Rectangle{ x, y + 24, width, 8 }, xp);
	y += 54;
	canvas.text("Capacités", Style(20, Ink), x, y, Ui::Align::Left);
	y += 34;
	for (auto k = std::size_t{ 0 }; k < member.skills.size(); k++) {
		const auto row = ska::Rectangle{ x, y + static_cast<int>(k) * 50, width, 42 };
		const auto type = k < member.skillTypes.size() ? member.skillTypes[k] : std::string{};
		canvas.fill(TypeColor(type), row);
		canvas.fill(ska::Color{ 255, 255, 255, 50 }, ska::Rectangle{ row.x, row.y, row.w, 8 });
		canvas.text(member.skills[k], Style(18, White, 2), row.x + 14, row.y + 10, Ui::Align::Left);
		canvas.text(type, Style(13, White, 2), row.x + row.w - 12, row.y + 13, Ui::Align::Right);
	}
	if (member.skills.empty()) {
		canvas.text("Aucune capacité connue.", Style(16, Soft), x, y, Ui::Align::Left);
	}
}

void TrainerMenu::renderBox(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	// The team on the left
	const auto left = ska::Rectangle{ area.x + 16, area.y + 16, 290, area.h - 32 };
	canvas.text("Équipe", Style(20, Ink), left.x + 6, left.y, Ui::Align::Left);
	const auto rowH = (left.h - 34) / Team::MaxSize;
	for (auto i = 0; i < Team::MaxSize; i++) {
		const auto box = ska::Rectangle{ left.x, left.y + 32 + i * rowH, left.w, rowH - 6 };
		const auto chosen = i == m_boxTeam && (m_boxSide == 0 || m_mode == Mode::BoxSwap);
		canvas.panel(chosen ? "panel_small_teal.png" : "panel_small_dark.png", box, 12, i < static_cast<int>(m_team.size()) ? 240 : 90);
		if (i >= static_cast<int>(m_team.size())) {
			continue;
		}
		const auto& member = m_team[static_cast<std::size_t>(i)];
		pokemon(canvas, member.id, box.x + 34, box.y + box.h + 2, 1.F);
		canvas.text(member.name, Style(17, White), box.x + 72, box.y + box.h / 2 - 18, Ui::Align::Left);
		canvas.text("N. " + std::to_string(member.level) + (member.hp <= 0 ? "   K.O." : ""), Style(13, Gold), box.x + 72, box.y + box.h / 2 + 4, Ui::Align::Left);
		m_hits.push_back(Hit{ box, Mode::Box, i });
	}
	// The PC, a page of it
	const auto right = ska::Rectangle{ left.x + left.w + 20, area.y + 16, area.w - left.w - 52, area.h - 32 };
	const auto page = m_boxCursor / BoxPage;
	const auto pages = std::max(1, (static_cast<int>(m_box.size()) + BoxPage - 1) / BoxPage);
	canvas.text("PC : " + std::to_string(m_box.size()) + " / " + std::to_string(Team::BoxSize), Style(20, Ink), right.x + 6, right.y, Ui::Align::Left);
	if (pages > 1) {
		canvas.text("Page " + std::to_string(page + 1) + " / " + std::to_string(pages), Style(15, Soft), right.x + right.w - 6, right.y + 4, Ui::Align::Right);
	}
	const auto cellW = right.w / BoxColumns;
	const auto cellH = (right.h - 80) / BoxRows;
	for (auto k = 0; k < BoxPage; k++) {
		const auto index = page * BoxPage + k;
		const auto cell = ska::Rectangle{ right.x + (k % BoxColumns) * cellW, right.y + 32 + (k / BoxColumns) * cellH, cellW - 6, cellH - 6 };
		const auto here = index < static_cast<int>(m_box.size());
		const auto chosen = m_boxSide == 1 && here && index == m_boxCursor;
		canvas.panel(chosen ? "panel_small_teal.png" : "panel_small_dark.png", cell, 10, here ? 235 : 60);
		if (here) {
			const auto& member = m_box[static_cast<std::size_t>(index)];
			pokemon(canvas, member.id, cell.x + cell.w / 2, cell.y + cell.h + 2, 1.F);
			canvas.text(std::to_string(member.level), Style(12, Gold, 2), cell.x + cell.w - 8, cell.y + 4, Ui::Align::Right);
			m_hits.push_back(Hit{ cell, Mode::Box, 100 + index });
		}
	}
	// Who is chosen
	const auto* member = boxMember();
	if (member != nullptr) {
		const auto y = right.y + right.h - 38;
		canvas.text(member->name + "   N. " + std::to_string(member->level) + "   " + std::to_string(member->hp) + " / " + std::to_string(member->maxHp) + " PV", Style(17, Ink), right.x + 6, y, Ui::Align::Left);
		auto px = right.x + right.w - 190;
		px += TypePill(canvas, member->type1, px, y);
		TypePill(canvas, member->type2, px, y);
	} else {
		canvas.text("Aucun Pokémon ici.", Style(16, Soft), right.x + 6, right.y + right.h - 38, Ui::Align::Left);
	}
	if (m_mode == Mode::BoxActions) {
		const auto actions = boxActions();
		const auto menu = ska::Rectangle{ area.x + area.w / 2 - 95, area.y + area.h / 2 - 75, 190, 24 + static_cast<int>(actions.size()) * 44 };
		canvas.panel("panel_small.png", menu, 14, 252);
		for (auto k = 0; k < static_cast<int>(actions.size()); k++) {
			const auto row = ska::Rectangle{ menu.x + 10, menu.y + 12 + k * 44, menu.w - 20, 38 };
			const auto selected = k == m_actionCursor;
			if (selected) {
				canvas.panel("panel_small_teal.png", row, 10, 255);
			}
			canvas.text(actions[static_cast<std::size_t>(k)], Style(18, selected ? White : Ink), row.x + 16, row.y + 8, Ui::Align::Left);
			m_hits.push_back(Hit{ row, Mode::BoxActions, k });
		}
	}
	if (m_mode == Mode::Release) {
		return;
	}
	hint(canvas, m_mode == Mode::BoxSwap ? "W S : contre qui l'échanger    Entrée : valider    Échap : retour"
		: m_mode == Mode::BoxActions ? "W S : choisir    Entrée : valider    Échap : retour" : "W S A D : choisir    Entrée : actions    Échap : fermer");
}

void TrainerMenu::renderRelease(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	const auto* member = m_releaseFromBox ? boxMember() : (m_teamCursor < static_cast<int>(m_team.size()) ? &m_team[static_cast<std::size_t>(m_teamCursor)] : nullptr);
	if (member == nullptr) {
		return;
	}
	m_hits.clear();
	const auto box = ska::Rectangle{ area.x + area.w / 2 - 230, area.y + area.h / 2 - 80, 460, 160 };
	canvas.panel("panel_small.png", box, 16, 255);
	canvas.text("Relâcher " + member->name + " (N. " + std::to_string(member->level) + ") ?", Style(21, Ink), box.x + box.w / 2, box.y + 20, Ui::Align::Center);
	canvas.text("Il partira pour toujours.", Style(16, Soft), box.x + box.w / 2, box.y + 54, Ui::Align::Center);
	const char* names[] = { "Le garder", "Le relâcher" };
	for (auto k = 0; k < 2; k++) {
		const auto row = ska::Rectangle{ box.x + 24 + k * 214, box.y + 96, 198, 44 };
		const auto selected = k == m_releaseChoice;
		canvas.panel(selected ? (k == 1 ? "panel_small_red.png" : "panel_small_teal.png") : "panel_small_dark.png", row, 10, 255);
		canvas.text(names[k], Style(18, White), row.x + row.w / 2, row.y + 11, Ui::Align::Center);
		m_hits.push_back(Hit{ row, Mode::Release, k });
	}
	hint(canvas, "A D : choisir    Entrée : valider    Échap : annuler");
}

void TrainerMenu::renderBag(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	const auto focused = m_mode == Mode::Bag || m_mode == Mode::BagTarget;
	const auto listW = area.w * 11 / 20;
	if (m_items.empty()) {
		canvas.text("Le sac est vide.", Style(20, Soft), area.x + listW / 2, area.y + 40, Ui::Align::Center);
	}
	for (auto i = 0; i < static_cast<int>(m_items.size()); i++) {
		const auto& item = m_items[static_cast<std::size_t>(i)];
		const auto row = ska::Rectangle{ area.x + 18, area.y + 18 + i * 52, listW - 18, 44 };
		const auto selected = focused && i == m_bagCursor;
		canvas.panel(selected ? "panel_small_teal.png" : "panel_small_dark.png", row, 12, 240);
		canvas.text(item.name, Style(18, White), row.x + 18, row.y + 10, Ui::Align::Left);
		canvas.text("x " + std::to_string(item.amount), Style(16, Gold), row.x + row.w - 16, row.y + 12, Ui::Align::Right);
		m_hits.push_back(Hit{ row, Mode::Bag, i });
	}
	// The item chosen : its description
	const auto detail = ska::Rectangle{ area.x + listW + 14, area.y + 18, area.w - listW - 32, area.h - 36 };
	if (!m_items.empty() && m_bagCursor < static_cast<int>(m_items.size())) {
		const auto& item = m_items[static_cast<std::size_t>(m_bagCursor)];
		canvas.text(item.name, Style(24, Ink), detail.x + 8, detail.y + 4, Ui::Align::Left);
		auto y = detail.y + 44;
		for (const auto& line : Ui::Wrap(item.description, static_cast<std::size_t>(std::max(12, detail.w / 10)))) {
			canvas.text(line, Style(16, Soft), detail.x + 8, y, Ui::Align::Left);
			y += 24;
		}
		y += 12;
		canvas.text(item.heal ? "Soigne un Pokémon de l'équipe." : (item.capture ? "Se lance sur un Pokémon sauvage, en combat." : ""), Style(15, Ink), detail.x + 8, y, Ui::Align::Left);
	}
	// On which Pokemon
	if (m_mode == Mode::BagTarget) {
		const auto box = ska::Rectangle{ detail.x, detail.y + detail.h / 3, detail.w, std::min(detail.h * 2 / 3, 40 + static_cast<int>(m_team.size()) * 50) };
		canvas.panel("panel_small.png", box, 14, 252);
		canvas.text("Sur quel Pokémon ?", Style(17, Ink), box.x + 16, box.y + 10, Ui::Align::Left);
		for (auto i = 0; i < static_cast<int>(m_team.size()); i++) {
			const auto& member = m_team[static_cast<std::size_t>(i)];
			const auto row = ska::Rectangle{ box.x + 10, box.y + 38 + i * 48, box.w - 20, 42 };
			const auto selected = i == m_targetCursor;
			if (selected) {
				canvas.panel("panel_small_teal.png", row, 10, 255);
			}
			canvas.text(member.name, Style(16, selected ? White : Ink), row.x + 12, row.y + 4, Ui::Align::Left);
			auto bar = Ui::Bar{};
			bar.ratio = static_cast<float>(member.hp) / static_cast<float>(member.maxHp);
			bar.trail = bar.ratio;
			bar.fill = ska::Color{ 90, 210, 110, 255 };
			canvas.bar(ska::Rectangle{ row.x + 12, row.y + 28, row.w / 2, 6 }, bar);
			canvas.text(std::to_string(member.hp) + " / " + std::to_string(member.maxHp), Style(13, selected ? White : Soft), row.x + row.w - 10, row.y + 20, Ui::Align::Right);
			m_hits.push_back(Hit{ row, Mode::BagTarget, i });
		}
		hint(canvas, "W S : choisir    Entrée : utiliser    Échap : retour");
	} else if (m_mode == Mode::Bag) {
		hint(canvas, "W S : choisir    Entrée : utiliser    Échap : retour");
	}
}

void TrainerMenu::renderOptions(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	const auto focused = m_mode == Mode::Options;
	const float volumes[] = { m_settings.getMasterVolume(), m_settings.getMusicVolume(), m_settings.getSoundVolume() };
	const bool toggles[] = { m_settings.getWeatherActive(), m_settings.getFogActive() };
	for (auto i = 0; i < Options; i++) {
		const auto row = ska::Rectangle{ area.x + 18, area.y + 18 + i * 64, area.w - 36, 54 };
		const auto selected = focused && i == m_optionCursor;
		canvas.panel(selected ? "panel_small_teal.png" : "panel_small_dark.png", row, 12, 240);
		canvas.text(OptionNames[i], Style(19, White), row.x + 18, row.y + 14, Ui::Align::Left);
		if (i < 3) {
			// A slider : the bar, its value
			const auto track = ska::Rectangle{ row.x + row.w / 2, row.y + 22, row.w / 2 - 90, 10 };
			auto bar = Ui::Bar{};
			bar.ratio = volumes[i] / 100.F;
			bar.trail = bar.ratio;
			bar.fill = Gold;
			canvas.bar(track, bar);
			canvas.text(std::to_string(static_cast<int>(std::lround(volumes[i]))) + " %", Style(17, White), row.x + row.w - 16, row.y + 15, Ui::Align::Right);
			m_hits.push_back(Hit{ ska::Rectangle{ track.x, row.y, track.w, row.h }, Mode::Options, 10 + i });
		} else {
			const auto on = toggles[i - 3];
			const auto pill = ska::Rectangle{ row.x + row.w - 110, row.y + 12, 92, 30 };
			canvas.fill(on ? ska::Color{ 90, 200, 120, 255 } : ska::Color{ 120, 120, 140, 255 }, pill);
			canvas.text(on ? "OUI" : "NON", Style(16, White), pill.x + pill.w / 2, pill.y + 6, Ui::Align::Center);
		}
		m_hits.push_back(Hit{ row, Mode::Options, i });
	}
}

const ska::Texture* TrainerMenu::picture(const std::string& name) const {
	auto found = m_pictures.find(name);
	if (found == m_pictures.end()) {
		const auto path = "./Menu/carnet/" + name + ".png";
		found = m_pictures.emplace(name, std::ifstream{ path }.good() ? std::optional<ska::Texture>{ ska::Texture{ path } } : std::nullopt).first;
	}
	return found->second.has_value() ? &*found->second : nullptr;
}

int TrainerMenu::carnetSpecies() const {
	if (m_carnetPages.empty()) {
		return -1;
	}
	const auto& species = m_carnetPages[static_cast<std::size_t>(m_carnetPage)].species;
	return m_carnetCursor >= 0 && m_carnetCursor < static_cast<int>(species.size()) ? species[static_cast<std::size_t>(m_carnetCursor)] : -1;
}

namespace {
	std::string SpeciesName(int id) {
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(id) + ".ini" };
		return data.exists("Description name") ? data.get<std::string>("Description name") : "?";
	}
}

void TrainerMenu::renderCarnet(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	const auto& carnet = m_worldState.getCarnet();
	if (m_carnetPages.empty()) {
		canvas.text("Le Carnet est vide.", Style(20, Soft), area.x + area.w / 2, area.y + 40, Ui::Align::Center);
		return;
	}
	// The pages : their names, their species sketched and painted
	const auto listW = 210;
	const auto pagesFocused = m_mode == Mode::Carnet;
	// (The pages that fit, around the one open)
	const auto rows = std::max(1, (area.h - 16) / 62);
	const auto all = static_cast<int>(m_carnetPages.size());
	const auto first = std::clamp(m_carnetPage - rows / 2, 0, std::max(0, all - rows));
	if (first > 0) {
		canvas.text("^", Style(14, Soft), area.x + listW + 8, area.y + 14, Ui::Align::Left);
	}
	if (first + rows < all) {
		canvas.text("v", Style(14, Soft), area.x + listW + 8, area.y + area.h - 34, Ui::Align::Left);
	}
	for (auto i = first; i < std::min(all, first + rows); i++) {
		const auto& page = m_carnetPages[static_cast<std::size_t>(i)];
		const auto row = ska::Rectangle{ area.x + 16, area.y + 16 + (i - first) * 62, listW, 54 };
		const auto selected = i == m_carnetPage;
		canvas.panel(selected ? (pagesFocused ? "panel_small_teal.png" : "panel_small_dark.png") : "panel_small.png", row, 12, 240);
		auto seen = 0;
		auto caught = 0;
		for (const auto id : page.species) {
			seen += carnet.stage(id) != Carnet::Stage::Unknown ? 1 : 0;
			caught += carnet.stage(id) == Carnet::Stage::Caught ? 1 : 0;
		}
		const auto total = static_cast<int>(page.species.size());
		canvas.text(page.name, Style(17, selected ? White : Ink), row.x + 14, row.y + 6, Ui::Align::Left);
		canvas.text("esquisses " + std::to_string(seen) + "/" + std::to_string(total) + "   peints " + std::to_string(caught) + "/" + std::to_string(total),
			Style(12, selected ? ska::Color{ 220, 240, 240, 255 } : Soft), row.x + 14, row.y + 31, Ui::Align::Left);
		if (caught == total) {
			canvas.text("*", Style(22, Gold, 2), row.x + row.w - 22, row.y + 12, Ui::Align::Left);
		}
		m_hits.push_back(Hit{ row, Mode::Carnet, i });
	}
	// The page : parchment, a cell for each species
	const auto sheet = ska::Rectangle{ area.x + listW + 30, area.y + 16, area.w - listW - 46, area.h - 32 };
	canvas.fill(Sumi, ska::Rectangle{ sheet.x - 3, sheet.y - 3, sheet.w + 6, sheet.h + 6 });
	canvas.fill(Parchment, sheet);
	const auto& page = m_carnetPages[static_cast<std::size_t>(m_carnetPage)];
	canvas.text(page.name, Style(22, Sumi), sheet.x + sheet.w / 2, sheet.y + 8, Ui::Align::Center);
	const auto gap = 10;
	const auto cellW = (sheet.w - (CarnetColumns + 1) * gap) / CarnetColumns;
	const auto cellH = std::min(cellW + 26, (sheet.h - 48 - 2 * gap) / 2);
	const auto gridFocused = m_mode == Mode::CarnetGrid;
	for (auto i = 0; i < static_cast<int>(page.species.size()); i++) {
		const auto id = page.species[static_cast<std::size_t>(i)];
		const auto stage = carnet.stage(id);
		const auto cell = ska::Rectangle{ sheet.x + gap + (i % CarnetColumns) * (cellW + gap), sheet.y + 44 + (i / CarnetColumns) * (cellH + gap), cellW, cellH };
		const auto selected = gridFocused && i == m_carnetCursor;
		if (selected) {
			canvas.fill(ska::Color{ 196, 74, 60, 255 }, ska::Rectangle{ cell.x - 3, cell.y - 3, cell.w + 6, cell.h + 6 });
			canvas.fill(Parchment, cell);
		}
		canvas.fill(ska::Color{ 46, 40, 32, 30 }, ska::Rectangle{ cell.x, cell.y + cell.h - 24, cell.w, 1 });
		const auto* image = stage == Carnet::Stage::Unknown ? nullptr : picture(std::to_string(id) + (stage == Carnet::Stage::Caught ? "" : "_sketch"));
		if (image != nullptr) {
			const auto side = static_cast<float>(std::min(cell.w, cell.h - 26));
			const auto scale = side / static_cast<float>(std::max(1U, image->getWidth()));
			canvas.image(*image, cell.x + cell.w / 2 - static_cast<int>(image->getWidth()) / 2, cell.y + (cell.h - 26) / 2 - static_cast<int>(image->getHeight()) / 2, nullptr, scale);
		} else if (stage != Carnet::Stage::Unknown) {
			renderSheet(canvas, id, ska::Rectangle{ cell.x, cell.y, cell.w, cell.h - 26 }, stage == Carnet::Stage::Caught);
		} else {
			canvas.text("?", Style(40, ska::Color{ 46, 40, 32, 90 }), cell.x + cell.w / 2, cell.y + (cell.h - 26) / 2 - 24, Ui::Align::Center);
		}
		canvas.text(stage == Carnet::Stage::Unknown ? "???" : SpeciesName(id), Style(14, Sumi), cell.x + cell.w / 2, cell.y + cell.h - 21, Ui::Align::Center);
		m_hits.push_back(Hit{ cell, Mode::CarnetGrid, i });
	}
}

void TrainerMenu::renderSheet(Ui::Canvas& canvas, const int id, const ska::Rectangle& box, const bool painted) const {
	// No portrait : the species as it stands on the map, facing (faded : only sketched)
	auto found = m_sheets.find(id);
	if (found == m_sheets.end()) {
		const auto path = "./Sprites/Charsets/" + std::to_string(id) + ".png";
		found = m_sheets.emplace(id, std::ifstream{ path }.good() ? std::optional<ska::Texture>{ ska::Texture{ path } } : std::nullopt).first;
	}
	if (!found->second.has_value()) {
		return;
	}
	constexpr auto Frame = 72;
	const auto clip = ska::Rectangle{ Frame, FacingRow * Frame, Frame, Frame };
	// (Its feet are on the row 64 of the frame : a whole number of times bigger, it stays sharp)
	const auto scale = static_cast<float>(std::max(1, static_cast<int>(1.5F * static_cast<float>(std::min(box.w, box.h)) / Frame)));
	canvas.image(*found->second, box.x + box.w / 2 - Frame / 2, box.y + box.h / 2 - Frame / 2 - static_cast<int>(8.F * scale), &clip, scale, painted ? 255 : 110);
}

void TrainerMenu::renderCarnetEntry(Ui::Canvas& canvas, const ska::Rectangle& area) const {
	const auto id = carnetSpecies();
	if (id <= 0) {
		return;
	}
	const auto entry = m_worldState.getCarnet().entry(id);
	const auto sheet = ska::Rectangle{ area.x + 16, area.y + 16, area.w - 32, area.h - 32 };
	canvas.fill(Sumi, ska::Rectangle{ sheet.x - 3, sheet.y - 3, sheet.w + 6, sheet.h + 6 });
	canvas.fill(Parchment, sheet);
	m_hits.push_back(Hit{ sheet, Mode::CarnetEntry, 0 });
	// Its portrait : sketched, painted once caught
	const auto caught = entry.stage == Carnet::Stage::Caught;
	if (const auto* image = picture(std::to_string(id) + (caught ? "" : "_sketch")); image != nullptr) {
		const auto side = std::min(sheet.h - 60, sheet.w / 2 - 40);
		const auto scale = static_cast<float>(side) / static_cast<float>(std::max(1U, image->getWidth()));
		canvas.image(*image, sheet.x + 30 + side / 2 - static_cast<int>(image->getWidth()) / 2, sheet.y + 30 + side / 2 - static_cast<int>(image->getHeight()) / 2, nullptr, scale);
	}
	else {
		const auto side = std::min(sheet.h - 60, sheet.w / 2 - 40);
		renderSheet(canvas, id, ska::Rectangle{ sheet.x + 30, sheet.y + 30, side, side }, caught);
	}
	const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(id) + ".ini" };
	auto x = sheet.x + sheet.w / 2;
	auto y = sheet.y + 24;
	canvas.text(SpeciesName(id), Style(30, Sumi), x, y, Ui::Align::Left);
	y += 46;
	const char* stages[] = { "", "Esquisse : aperçu dans la nature", "Notes : affronté en combat", "Peint : capturé" };
	canvas.text(stages[static_cast<int>(entry.stage)], Style(15, ska::Color{ 120, 104, 80, 255 }), x, y, Ui::Align::Left);
	y += 36;
	// Its notes once fought : its types, where it lives, its strength
	if (static_cast<int>(entry.stage) >= static_cast<int>(Carnet::Stage::Fought)) {
		auto px = x;
		px += TypePill(canvas, data.exists("Description type1") ? data.get<std::string>("Description type1") : "", px, y);
		TypePill(canvas, data.exists("Description type2") ? data.get<std::string>("Description type2") : "", px, y);
		y += 36;
	} else {
		canvas.text("Affrontez-le pour en savoir plus.", Style(15, Sumi), x, y, Ui::Align::Left);
		y += 30;
	}
	if (entry.zone > 0) {
		canvas.text("Vu pour la première fois : " + m_worldState.getBattleRules().zoneName(entry.zone), Style(15, Sumi), x, y, Ui::Align::Left);
		y += 26;
	}
	if (entry.level > 0) {
		canvas.text("Niveau le plus haut rencontré : " + std::to_string(entry.level), Style(15, Sumi), x, y, Ui::Align::Left);
		y += 26;
	}
	if (entry.fought > 0) {
		canvas.text("Combats : " + std::to_string(entry.fought), Style(15, Sumi), x, y, Ui::Align::Left);
		y += 26;
	}
	if (!caught) {
		canvas.text("Capturez-le pour peindre sa page.", Style(15, ska::Color{ 196, 74, 60, 255 }), x, sheet.y + sheet.h - 40, Ui::Align::Left);
	}
}

void TrainerMenu::renderPrompt(Ui::Canvas& canvas) const {
	const auto& prompt = m_worldState.prompt();
	if (!prompt.active || !m_promptShown) {
		return;
	}
	const auto size = screen();
	const auto count = static_cast<int>(prompt.choices.size());
	const auto box = ska::Rectangle{ size.x / 2 - 260, size.y / 2 - (80 + count * 48) / 2, 520, 80 + count * 48 };
	canvas.fill(ska::Color{ 10, 14, 30, 120 }, ska::Rectangle{ 0, 0, size.x, size.y });
	canvas.panel("panel_small.png", box, 16, 252);
	canvas.text(prompt.question, Style(20, Ink), box.x + box.w / 2, box.y + 16, Ui::Align::Center);
	for (auto i = 0; i < count; i++) {
		const auto row = ska::Rectangle{ box.x + 20, box.y + 56 + i * 48, box.w - 40, 42 };
		const auto selected = static_cast<std::size_t>(i) == m_promptChoice.selected();
		canvas.panel(selected ? "panel_small_teal.png" : "panel_small_dark.png", row, 10, 245);
		canvas.text(prompt.choices[static_cast<std::size_t>(i)], Style(18, White), row.x + 18, row.y + 10, Ui::Align::Left);
		if (selected) {
			const auto bob = static_cast<int>(3.F * std::sin(static_cast<float>(m_time) / 120.F));
			canvas.text(">", Style(20, White), row.x + row.w - 28 + bob, row.y + 9, Ui::Align::Left);
		}
		m_hits.push_back(Hit{ row, Mode::Closed, 100 + i });
	}
	canvas.text("W S : choisir    Entrée : valider    Échap : annuler", Style(15, White, 2), size.x / 2, box.y + box.h + 14, Ui::Align::Center);
}
