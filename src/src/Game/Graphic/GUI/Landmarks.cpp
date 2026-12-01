#include "Game/__internalConfig/LoggerConfig.h"
#include "Landmarks.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include "Core/Draw/DrawableContainer.h"
#include "Core/Priorized.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Gameplay/Data/SavePaths.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/World/WorldStreamer.h"
#include "../../Utils/IDs.h"

Landmarks::Landmarks(WorldState& worldState) :
	m_worldState(worldState),
	m_treeLayer([this](Ui::Canvas& canvas) { renderTree(canvas); }, 0),
	m_beaconLayer([this](Ui::Canvas& canvas) { renderBeacon(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 1) {
}

void Landmarks::refresh(const unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	m_age += ellapsedTime;
	if (m_age >= Delay || m_world != WorldDirectory()) {
		m_age = 0;
		m_world = WorldDirectory();
		m_all.clear();
		auto error = std::error_code{};
		for (const auto& entry : std::filesystem::directory_iterator{ m_world, error }) {
			if (entry.path().extension() != ".landmark") {
				continue;
			}
			auto landmark = Landmark{};
			landmark.id = entry.path().stem().string();
			auto in = std::ifstream{ entry.path() };
			if (in >> landmark.x >> landmark.y) {
				landmark.over = m_worldState.getSaveGame().getGameVariable(landmark.id + "_done") != 0;
				m_all.push_back(landmark);
			}
		}
	}
	m_near.reset();
	m_far.reset();
	const auto player = m_worldState.playerPosition();
	// (Outdoors only : a room, a floor of a dungeon have blocks of their own)
	if (!player || !m_worldState.outdoors()) {
		return;
	}
	auto best = static_cast<float>(Sight * Sight);
	for (const auto& landmark : m_all) {
		const auto dx = static_cast<float>(landmark.x) - player->x / WorldStreamer::BlockSize;
		const auto dy = static_cast<float>(landmark.y) - player->y / WorldStreamer::BlockSize;
		if (std::abs(dx) < 18.F && std::abs(dy) < 18.F) {
			m_near = landmark;
		}
		if (!landmark.over && dx * dx + dy * dy < best) {
			best = dx * dx + dy * dy;
			m_far = landmark;
		}
	}
}

void Landmarks::graphicUpdate(ska::DrawableContainer& drawables) {
	const auto& camera = m_worldState.getCamera().getDisplay();
	if (m_near.has_value()) {
		// Sorted with the world by its foot : the bottom of its block
		m_treeLayer.setPriority((m_near->y + 1) * static_cast<int>(WorldStreamer::BlockSize) - 4 - camera.y + ska::DepthPriority);
		drawables.add(m_treeLayer);
	}
	if (m_far.has_value() && m_worldState.battleStage() == nullptr && !m_worldState.menuOpen()) {
		drawables.add(m_beaconLayer);
	}
}

void Landmarks::renderTree(Ui::Canvas& canvas) const {
	const auto from = m_near->id.find('_') + 1;
	const auto kind = m_near->id.substr(from, m_near->id.find('_', from) - from);
	auto found = m_pictures.find(kind);
	if (found == m_pictures.end()) {
		found = m_pictures.emplace(kind, ska::Texture{ "./Menu/landmarks/" + kind + ".png" }).first;
	}
	const auto& picture = found->second;
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto size = static_cast<int>(WorldStreamer::BlockSize);
	const auto x = m_near->x * size + size / 2 - camera.x - static_cast<int>(picture.getWidth()) / 2;
	const auto y = (m_near->y + 1) * size - camera.y - static_cast<int>(picture.getHeight());
	canvas.image(picture, x, y);
}

void Landmarks::renderBeacon(Ui::Canvas& canvas) const {
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto zoom = static_cast<float>(screen.x) / static_cast<float>(std::max(1, camera.w));
	const auto size = static_cast<float>(WorldStreamer::BlockSize);
	// Its middle, on the screen
	const auto tx = (static_cast<float>(m_far->x) * size + size / 2.F - static_cast<float>(camera.x)) * zoom;
	const auto ty = (static_cast<float>(m_far->y) * size - size * 1.5F - static_cast<float>(camera.y)) * zoom;
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	if (tx > 0.F && tx < w && ty > 0.F && ty < h) {
		return;
	}
	const auto cx = w / 2.F;
	const auto cy = h / 2.F;
	constexpr auto Margin = 60.F;
	const auto dx = tx - cx;
	const auto dy = ty - cy;
	const auto k = std::min((cx - Margin) / std::max(1.F, std::abs(dx)), (cy - Margin) / std::max(1.F, std::abs(dy)));
	const auto x = static_cast<int>(cx + dx * k);
	const auto y = static_cast<int>(cy + dy * k);
	const auto steps = static_cast<int>(std::hypot(dx, dy) / zoom / size);
	// Nearer, brighter ; it breathes
	const auto near = 1.F - std::min(1.F, static_cast<float>(steps) / static_cast<float>(Sight));
	const auto alpha = (170.F + 80.F * near) * (0.8F + 0.2F * std::sin(static_cast<float>(m_time) / 380.F));
	for (auto ring = 4; ring >= 1; ring--) {
		const auto r = 12 + ring * 7;
		canvas.fill(Theme::color("landmark.halo", static_cast<unsigned char>(alpha * 0.26F)), ska::Rectangle{ x - r, y - r / 2, r * 2, r });
		canvas.fill(Theme::color("landmark.halo", static_cast<unsigned char>(alpha * 0.26F)), ska::Rectangle{ x - r / 2, y - r, r, r * 2 });
	}
	canvas.fill(Theme::color("landmark", static_cast<unsigned char>(alpha)), ska::Rectangle{ x - 16, y - 10, 32, 20 });
	canvas.fill(Theme::color("landmark", static_cast<unsigned char>(alpha)), ska::Rectangle{ x - 10, y - 16, 20, 32 });
	auto style = Ui::TextStyle{};
	style.size = 17;
	style.outline = 2;
	style.color = Theme::color("white");
	style.alpha = static_cast<unsigned char>(alpha);
	// (Under it, over it at the bottom of the screen)
	canvas.text(std::to_string(steps), style, x, y > screen.y - 80 ? y - 46 : y + 20, Ui::Align::Center);
}
