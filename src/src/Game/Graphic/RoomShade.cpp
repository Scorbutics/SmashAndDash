#include "Game/__internalConfig/LoggerConfig.h"
#include "RoomShade.h"
#include "Core/Draw/Renderer.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/WorldState.h"
#include "../Utils/IDs.h"

RoomShade::RoomShade(WorldState& worldState) :
	m_worldState(worldState) {
	setPriority(WorldInterfacePriority - 2);
}

void RoomShade::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.dungeon() && !m_worldState.roof() && m_worldState.battleStage() == nullptr) {
		drawables.add(*this);
	}
}

void RoomShade::render(ska::Renderer& renderer) const {
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto room = m_worldState.roomArea();
	const auto left = room.x - display.x, top = room.y - display.y;
	const auto right = left + room.w, bottom = top + room.h;
	const auto black = ska::Color(12, 8, 10, 255);
	const auto fill = [&](const int x, const int y, const int w, const int h) {
		if (w > 0 && h > 0) {
			renderer.drawColorRect(black, ska::Rectangle{ x, y, w, h });
		}
	};
	fill(0, 0, left, display.h);
	fill(right, 0, display.w - right, display.h);
	fill(left, 0, room.w, top);
	fill(left, bottom, room.w, display.h - bottom);
}
