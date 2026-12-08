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
#include "../../Gameplay/World/Roof.h"
#include "../../Script/ScriptConstants.h"
#include "../../Utils/IDs.h"

namespace {
	constexpr auto MenuFile = "./Data/Ui/menu.miniska";
}

MapCards::MapCards(CreatureGameEventDispatcher& ged, WorldState& worldState) :
	ska::SubObserver<ska::InputKeyEvent>(std::bind(&MapCards::onKey, this, std::placeholders::_1), ged),
	ska::SubObserver<ska::InputMouseEvent>(std::bind(&MapCards::onMouse, this, std::placeholders::_1), ged),
	ska::SubObserver<InterfaceEvent>(std::bind(&MapCards::onInterface, this, std::placeholders::_1), ged),
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY - 1),
	m_piece(worldState, "./Data/Ui/hud/cards.miniska") {
}

bool MapCards::available() const {
	return !m_hidden && m_worldState.roofView().intro() < 0.F && !m_worldState.screen().active() && m_worldState.battleStage() == nullptr && !m_worldState.dialogOpen() &&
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
	if (!available()) {
		return;
	}
	if (!m_piece.built() || m_piece.stale() || m_leadId != m_leadShown) {
		m_leadShown = m_leadId;
		m_piece.begin();
		m_piece.call("build", { ska::NodeValue{ static_cast<ska::Integer>(m_leadId) } });
	}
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
	for (const auto* tab : { "team", "bag", "carnet", "route", "options" }) {
		const auto box = m_piece.item(tab);
		if (position.x >= box.x && position.x < box.x + box.w && position.y >= box.y && position.y < box.y + box.h) {
			open(tab);
		}
	}
	return true;
}

void MapCards::render(Ui::Canvas& canvas) const {
	if (available()) {
		m_piece.render(canvas, m_time);
	}
}
