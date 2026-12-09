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
#include "Base/IO/Assets.h"

namespace {
	std::string Kind(const std::string& id) {
		const auto from = id.find('_') + 1;
		return id.substr(from, id.find('_', from) - from);
	}
	// A small dungeon of a land (World/Dungeon/DungeonFiles SmallId : w_<kind>_petit_<land><which>) : its own picture, smaller, never a sketch
	bool Small(const std::string& id) {
		return id.find("_petit_") != std::string::npos;
	}
	// A neutral structure (World/Generation/InfiniteFiles : w_poste_<land>, w_campement_<land>, w_chateau_<land>, w_<kind>_<x>_<y>) : its picture near it, never a light on the edge
	// of the screen (found by walking)
	bool Neutral(const std::string& id) {
		const auto kind = Kind(id);
		// (The crevasse of an ice cave too : found by walking the massif)
		return kind == "poste" || kind == "campement" || kind == "chateau" || kind == "mine" || kind == "tour" || kind == "champignons" || kind == "epave" || kind == "serre"
			|| kind == "glace";
	}
	// The faction of a kind of masterpiece (borders::Land : 0 the Pinceaux, 1 the Racines, 2 the Forges, 3 the Marees), -1 : none
	int FactionOf(const std::string& kind) {
		constexpr const char* Kinds[] = { "atelier", "arbre", "forge", "grotte" };
		for (auto k = 0; k < 4; k++) {
			if (kind == Kinds[k]) {
				return k;
			}
		}
		return -1;
	}
}

Landmarks::Landmarks(WorldState& worldState) :
	m_worldState(worldState),
	m_groundLayer([this](Ui::Canvas& canvas) { renderGround(canvas); }, 0),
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
		// (The white tower : World/Generation/InfiniteFiles white.txt)
		auto white = std::string{};
		ska::Assets::stream(m_world + "white.txt") >> white;
		for (const auto& entry : std::filesystem::directory_iterator{ m_world, error }) {
			if (entry.path().extension() != ".landmark") {
				continue;
			}
			auto landmark = Landmark{};
			landmark.id = entry.path().stem().string();
			auto in = ska::Assets::stream(entry.path());
			if (in >> landmark.x >> landmark.y) {
				in >> landmark.theme;
				const auto variable = [this](const std::string& v) { return m_worldState.getSaveGame().getGameVariable(v); };
				landmark.over = variable(landmark.id + "_done") != 0;
				// (The Croquis of a land : its light once that land is open, Levels/croquis.miniska, crossing.miniska)
				if (Kind(landmark.id) == "croquis" && landmark.id != "w_croquis") {
					landmark.over = landmark.over || variable(landmark.id + "_open") == 0;
				}
				// (The white tower : its sketch until its crown is scraped ; its way shown once the fresco told where it is)
				if (!white.empty() && landmark.id == white) {
					landmark.sketch = variable(landmark.id + "_grattee") == 0;
					landmark.over = landmark.over || variable("tour_blanche") == 0;
				}
				// (A masterpiece : its sketch until the two small dungeons of its land are done, Levels/dungeon.miniska petit_<land>_<which>)
				if (const auto faction = FactionOf(Kind(landmark.id)); faction >= 0 && !Small(landmark.id)) {
					const auto f = std::to_string(faction);
					landmark.strokes = (variable("petit_" + f + "_0") != 0 ? 1 : 0) + (variable("petit_" + f + "_1") != 0 ? 1 : 0);
				}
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
		// (The first Croquis : its light only, the door of the small dungeon of the valley it stands in is drawn ; a world before it, its canvas
		// outdoors drawn as it was)
		if (std::abs(dx) < 18.F && std::abs(dy) < 18.F && (landmark.id != "w_croquis" || !m_near)) {
			m_near = landmark;
		}
		if (!landmark.over && !Neutral(landmark.id) && dx * dx + dy * dy < best) {
			best = dx * dx + dy * dy;
			m_far = landmark;
		}
	}
	// (The first Croquis, until it is painted : its way before any other, the run is learned there ; from the valley around)
	for (const auto& landmark : m_all) {
		const auto dx = static_cast<float>(landmark.x) - player->x / WorldStreamer::BlockSize;
		const auto dy = static_cast<float>(landmark.y) - player->y / WorldStreamer::BlockSize;
		if (Kind(landmark.id) == "croquis" && !landmark.over && dx * dx + dy * dy < static_cast<float>(9 * Sight * Sight)) {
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
		// (On the ground : under all that stands from its far edge on)
		m_groundLayer.setPriority((m_near->y - 11) * static_cast<int>(WorldStreamer::BlockSize) - camera.y + ska::DepthPriority);
		drawables.add(m_groundLayer);
	}
	if (m_far.has_value() && m_worldState.battleStage() == nullptr && !m_worldState.menuOpen()) {
		drawables.add(m_beaconLayer);
	}
}

const ska::Texture* Landmarks::picture(const std::string& name) const {
	auto found = m_pictures.find(name);
	if (found == m_pictures.end()) {
		const auto path = "./Menu/landmarks/" + name + ".png";
		found = m_pictures.emplace(name, ska::Assets::exists(path) ? ska::Texture{ path } : ska::Texture{}).first;
	}
	return &found->second;
}

namespace {
	// The tower : where the threshold of its gate is in its two pictures (tools/render3d/scenes/tower_gate.js)
	constexpr auto GateFoot = 48, GroundFoot = 519;
}

void Landmarks::renderTree(Ui::Canvas& canvas) const {
	const auto kind = Kind(m_near->id);
	// (The canvas of the first Croquis : a character of its own, only its way on the edge of the screen)
	if (kind == "croquis") {
		return;
	}
	// (Unfinished : its sketch, when it has one)
	const auto small = Small(m_near->id);
	// (A kind of a pack : its own pictures)
	const auto look = m_near->theme.empty() ? kind : m_near->theme;
	const auto* unfinished = m_near->strokes < 2 && !small ? picture(look + "_" + std::to_string(std::max(0, m_near->strokes))) : nullptr;
	const auto& shown = m_near->sketch ? *picture("blanche") : unfinished != nullptr && unfinished->getWidth() > 0 ? *unfinished : *picture(small ? look + "_petit" : look);
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto size = static_cast<int>(WorldStreamer::BlockSize);
	const auto x = m_near->x * size + size / 2 - camera.x - static_cast<int>(shown.getWidth()) / 2;
	const auto y = (m_near->y + 1) * size - camera.y - static_cast<int>(shown.getHeight()) + (kind == "fleche" ? GateFoot : 0);
	canvas.image(shown, x, y);
}

void Landmarks::renderGround(Ui::Canvas& canvas) const {
	const auto& camera = m_worldState.getCamera().getDisplay();
	const auto size = static_cast<int>(WorldStreamer::BlockSize);
	if (Kind(m_near->id) != "fleche" || m_near->sketch) {
		return;
	}
	// (A tower of a pack : its own ground, when it has one)
	const auto* own = m_near->theme.empty() ? nullptr : picture(m_near->theme + "_ground");
	const auto& shown = own != nullptr && own->getWidth() > 0 ? *own : *picture("fleche_ground");
	canvas.image(shown, m_near->x * size + size / 2 - camera.x - static_cast<int>(shown.getWidth()) / 2, (m_near->y + 1) * size - camera.y - GroundFoot);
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
	// A scrap of papyrus, a wash on it, how far it is
	const auto fade = static_cast<unsigned char>(alpha);
	const auto tint = Theme::color("landmark");
	canvas.panel("scrap", ska::Rectangle{ x - 34, y - 34, 68, 68 }, 24, fade);
	canvas.panel("wash", ska::Rectangle{ x - 28, y - 28, 56, 54 }, 24, fade, &tint);
	auto style = Ui::TextStyle{};
	style.size = 24;
	style.font = 1;
	style.color = Theme::color("ink");
	style.alpha = fade;
	canvas.text(std::to_string(steps), style, x, y - 19, Ui::Align::Center);
}
