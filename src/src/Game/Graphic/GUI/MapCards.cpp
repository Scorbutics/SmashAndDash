#include "Game/__internalConfig/LoggerConfig.h"
#include "MapCards.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Inputs/InputContextManager.h"
#include "Core/Inputs/InputAction.h"
#include "Core/Inputs/InputRange.h"
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "Graphic/System/CameraSystem.h"
#include "Scripting/ScriptVM.h"
#include "../../Gameplay/Data/ScreenModel.h"
#include "../../Gameplay/Data/Team.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Script/ScriptConstants.h"
#include "../../Utils/IDs.h"

namespace {
	constexpr auto MenuFile = "./Data/Ui/menu.miniska";
	const ska::Color Soft{ 96, 104, 120, 255 };
	const ska::Color Sumi{ 46, 40, 32, 255 };
	const ska::Color Parchment{ 246, 238, 214, 255 };

	Ui::TextStyle Style(unsigned int size, ska::Color color, int outline = 0) {
		auto style = Ui::TextStyle{};
		style.size = size;
		style.color = color;
		style.outline = outline;
		return style;
	}
}

MapCards::MapCards(PokemonGameEventDispatcher& ged, WorldState& worldState) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&MapCards::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&MapCards::onMouse, this, std::placeholders::_1), ged),
	ska::SubObserver<InterfaceEvent>(std::bind(&MapCards::onInterface, this, std::placeholders::_1), ged),
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY - 1),
	m_ball("./Sprites/Fight/pokeball.png") {
}

bool MapCards::available() const {
	return !m_hidden && !m_worldState.screen().active() && m_worldState.battleStage() == nullptr && !m_worldState.dialogOpen() &&
		!m_worldState.prompt().active && m_worldState.getEntityLocator().getEntityId(SCRIPT_ENTITY_TRAINER) != nullptr;
}

bool MapCards::onInterface(InterfaceEvent& event) {
	m_hidden = event.hidden;
	return true;
}

void MapCards::open(const char* tab) {
	auto& scripts = m_worldState.getScripts();
	if (!available() || scripts.running(MenuFile, { tab })) {
		return;
	}
	auto context = ska::scripting::ScriptContext{};
	context.name = MenuFile;
	scripts.start(MenuFile, { tab }, std::move(context));
}

void MapCards::refresh(unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	m_leadCheck += ellapsedTime;
	// (It changes : a capture, a script, the menu)
	if (m_leadCheck >= 1500 || m_worldState.screen().active()) {
		m_leadCheck = m_worldState.screen().active() ? 1500 : 0;
		if (!m_worldState.screen().active()) {
			const auto first = Team{ m_worldState.getSaveGame().getPathName() }.member(0);
			m_leadId = first.has_value() ? first->id : -1;
		}
	}
}

void MapCards::graphicUpdate(ska::DrawableContainer& drawables) {
	drawables.add(m_layer);
}

bool MapCards::onKey(ska::InputKeyEvent& event) {
	const auto menu = event.icm.getActions()[ska::Menu];
	if (menu && !m_lastMenu) {
		open("menu");
	}
	m_lastMenu = menu;
	return true;
}

bool MapCards::onMouse(ska::InputMouseEvent& event) {
	const auto& position = event.icm.getRanges()[ska::MousePos];
	const auto click = event.icm.getActions()[ska::LClic];
	const auto clicked = click && !m_lastClick;
	m_lastClick = click;
	if (!clicked || !available()) {
		return true;
	}
	const char* tabs[] = { "team", "bag", "carnet", "options" };
	for (auto i = 0u; i < m_boxes.size() && i < 4; i++) {
		const auto& box = m_boxes[i];
		if (position.x >= box.x && position.x < box.x + box.w && position.y >= box.y && position.y < box.y + box.h) {
			open(tabs[i]);
		}
	}
	return true;
}

void MapCards::render(Ui::Canvas& canvas) const {
	m_boxes.clear();
	if (!available()) {
		return;
	}
	if (m_leadId != m_leadShown) {
		m_leadShown = m_leadId;
		m_lead.reset();
		if (m_leadId >= 0) {
			m_lead.emplace(ska::SpritePath::getInstance().getPath(SPRITEBANK_CHARSET, m_leadId));
		}
	}
	const auto size = m_worldState.getCamera().getScreenSize();
	constexpr int Card = 76;
	constexpr int Gap = 10;
	const auto x0 = size.x - 4 * Card - 3 * Gap - 16;
	const auto y = size.y - Card - 16;
	const char* labels[] = { "Équipe", "Sac", "Carnet", "Options" };
	canvas.text("Tab : menu", Style(13, Ui::White, 2), x0 + (4 * Card + 3 * Gap) / 2, y - 22, Ui::Align::Center);
	for (auto i = 0; i < 4; i++) {
		const auto box = ska::Rectangle{ x0 + i * (Card + Gap), y, Card, Card };
		canvas.panel("panel_small.png", box, 12, 235);
		if (i == 0) {
			if (m_lead.has_value()) {
				// From the front, its walk
				const auto frame = static_cast<int>(m_lead->getHeight()) / 8;
				const auto clip = ska::Rectangle{ static_cast<int>(m_time / 260) % 3 * frame, 2 * frame, frame, frame };
				canvas.image(*m_lead, box.x + Card / 2 - frame / 2, box.y + Card - 14 - frame, &clip, 0.75F, 255, true);
			}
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
		canvas.text(labels[i], Style(13, Ui::Ink), box.x + Card / 2, box.y + Card - 22, Ui::Align::Center);
		m_boxes.push_back(box);
	}
}

