#include "Game/__internalConfig/LoggerConfig.h"
#include "PaperLook.h"
#include "../Gameplay/World/Haunt.h"
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include "Core/Draw/Renderer.h"
#include "../Gameplay/World/WorldState.h"
#include "../Gameplay/World/WorldStreamer.h"
#include "../Gameplay/World/Storm.h"
#include "../Gameplay/World/Roof.h"
#include "../Utils/IDs.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/Sizes.h"
#include "../Gameplay/Fight/BattleStage.h"
#include "../Gameplay/Fight/FighterComponent.h"
#include "../Gameplay/CustomEntityManager.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include <vector>

namespace {
	// A fight under a storm : what is seen reaches this far past the middle of the arena (its half diagonal)
	constexpr float ArenaSight = 1.35F;
}

PaperLook::PaperLook(WorldState& worldState) :
	m_worldState(worldState),
	m_camera(worldState.getCamera()),
	m_shader("./Shaders/paper", true),
	m_hook(*this),
	m_mask(*this) {
	const auto* env = std::getenv("SAD_PAPER");
	if (env != nullptr) {
		m_strength = std::clamp(static_cast<float>(std::atof(env)), 0.F, 2.F);
	}
	// The first of the drawings of the world : the shader is set before the world goes on the screen
	m_hook.setPriority(-1000000);
	// The last one
	m_mask.setPriority(WorldInterfacePriority - 1);
}

PaperLook::~PaperLook() {
	if (m_renderer != nullptr) {
		m_renderer->setWorldShader(nullptr);
	}
}

void PaperLook::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_strength > 0.F) {
		drawables.add(m_hook);
		m_sketch = std::clamp(m_sketch + (m_worldState.menuOpen() ? 0.12F : -0.12F), 0.F, 1.F);
		// (A room : its blocks of sketch and of paper, a Croquis)
		if (m_worldState.painted() != nullptr || m_sketch > 0.F || !m_worldState.paperBlocks().empty()) {
			drawables.add(m_mask);
		}
	}
}

void PaperLook::Hook::render(ska::Renderer& renderer) const {
	m_look.m_renderer = &renderer;
	const auto s = m_look.m_strength;
	const auto screen = m_look.m_camera.getScreenSize();
	// (A room : no storm on the screen ; a fight under it : its fog around the arena, what is seen at least the arena)
	auto& weather = m_look.m_worldState.storm();
	const auto player = m_look.m_worldState.playerPosition();
	const auto there = weather.shown() && player;
	const auto* stage = m_look.m_worldState.battleStage();
	const auto& display = m_look.m_camera.getDisplay();
	auto px = there ? player->x + 24.F - static_cast<float>(display.x) : 0.F;
	auto py = there ? player->y + 24.F - static_cast<float>(display.y) : 0.F;
	auto sight = weather.sight() * units::BlockLength;
	if (there && stage != nullptr && stage->arena.w > 0) {
		const auto& arena = stage->arena;
		px = static_cast<float>(arena.x + arena.w / 2 - display.x);
		py = static_cast<float>(arena.y + arena.h / 2 - display.y);
		sight = std::max(sight, ArenaSight * std::hypot(static_cast<float>(arena.w), static_cast<float>(arena.h)) / 2.F);
	}
	struct {
		float paper[4];
		float screen[4];
		float world[4];
		float storm[4];
	} uniforms{ { s, s, s, s }, { static_cast<float>(screen.x), static_cast<float>(screen.y), 7.13F, m_look.m_worldState.roofView().intro() >= 0.F ? 1.F : 0.F },
		{ static_cast<float>(m_look.m_camera.getDisplay().x % 48000), static_cast<float>(m_look.m_camera.getDisplay().y % 48000), there ? weather.light() : m_look.m_worldState.roofView().lit(), 0.F },
		// (In the eye of the storm, on the roof of a tower : its light, hardly its fog)
		{ there ? weather.fog() : m_look.m_worldState.roofView().storm() ? m_look.m_worldState.roofView().gloom() : 0.F, there ? px : static_cast<float>(m_look.m_camera.getDisplay().w) / 2.F, there ? py : static_cast<float>(m_look.m_camera.getDisplay().h) / 2.F, there ? sight : m_look.m_worldState.roofView().sight() } };
	m_look.m_shader.setUniforms(uniforms);
	renderer.setWorldShader(&m_look.m_shader);
}

// The alpha of the world, read by the shader (src/shaders/paper.frag) : the world from Sketch (a sketch) to 255 (painted) ; the bare paper
// (World/Borders) from 0 (its edge) to Blank (as far in as PaperDeep blocks)
namespace {
	constexpr float Sketch = 128.F;
	constexpr float Blank = 76.F;
	// The bare paper of a room (a gap of a Croquis) : as far in as the paper of the borders a few blocks in
	constexpr int RoomPaper = 40;
	// A fighter in its colours : as far as (blocks), fading over
	constexpr float HaloRadius = 2.2F, HaloSoft = 1.2F;
	unsigned char WorldAlpha(const float painted) {
		return static_cast<unsigned char>(Sketch + painted * (255.F - Sketch));
	}
}

void PaperLook::Mask::render(ska::Renderer& renderer) const {
	const auto* painted = m_look.m_worldState.painted();
	const auto kept = 1.F - m_look.m_sketch;
	if (painted == nullptr) {
		const auto size = m_look.m_camera.getScreenSize();
		renderer.drawAlphaRect(WorldAlpha(kept), ska::Rectangle{ 0, 0, size.x, size.y });
		// A room : its blocks drawn as a sketch, as the bare paper (Map.paperBlock : a Croquis)
		const auto& display = m_look.m_camera.getDisplay();
		constexpr auto Block = units::BlockPixels;
		for (const auto& [block, state] : m_look.m_worldState.paperBlocks()) {
			const auto alpha = state == 1 || state == 3 ? WorldAlpha(0.F) : static_cast<unsigned char>(RoomPaper);
			renderer.drawAlphaRect(alpha, ska::Rectangle{ block.first * Block - display.x, block.second * Block - display.y, Block, Block });
		}
		// The ghosts of the haunted cave (World/Haunt) : a restless one is colour without line, a stain that bleeds around it ; a painted one
		// a small painting, its block and its drawing above it in colours
		constexpr auto Bit = 6;
		// (Its body : a little lower than the top of its block, taller than wide)
		constexpr auto Wide = 30.F, Tall = 40.F, Lower = 14.F;
		for (const auto& ghost : m_look.m_worldState.haunt().shown()) {
			const auto x = static_cast<int>(ghost.x) - display.x, y = static_cast<int>(ghost.y) - display.y;
			if (ghost.painted) {
				renderer.drawAlphaRect(255, ska::Rectangle{ x, y - 24, Block, Block + 24 });
				continue;
			}
			const auto cx = static_cast<float>(x + Block / 2), cy = static_cast<float>(y) + Lower;
			for (auto j = -8; j < 8; j++) {
				for (auto i = -6; i < 6; i++) {
					const auto px = cx + static_cast<float>(i * Bit) + Bit / 2.F, py = cy + static_cast<float>(j * Bit) + Bit / 2.F;
					const auto d = std::hypot((px - cx) / Wide, (py - cy) / Tall);
					if (d >= 1.F) {
						continue;
					}
					const auto f = 1.F - d * d * (3.F - 2.F * d);
					renderer.drawAlphaRect(WorldAlpha(std::min(1.F, f * 2.2F)), ska::Rectangle{ static_cast<int>(cx) + i * Bit, static_cast<int>(cy) + j * Bit, Bit, Bit });
				}
			}
		}
		return;
	}
	const auto& display = m_look.m_camera.getDisplay();
	constexpr auto Block = units::BlockPixels;
	constexpr auto Cell = Block * chunks::Painted::Cell;
	// Squares of 2 blocks, cut in smaller ones where the colours fade
	constexpr auto Parts = 8;
	constexpr auto Part = Cell / Parts;
	// (A fight : the world as painted, its fighters in their colours, a halo around each : they bring them where they stand)
	static auto fighters = std::vector<ska::Point<float>>{};
	fighters.clear();
	if (auto* stage = m_look.m_worldState.battleStage(); stage != nullptr) {
		auto& entities = m_look.m_worldState.entities();
		for (const auto entity : stage->fighters) {
			if (entities.hasComponent<ska::PositionComponent>(entity) && entities.hasComponent<ska::HitboxComponent>(entity)
				&& (!entities.hasComponent<FighterComponent>(entity) || !entities.getComponent<FighterComponent>(entity).inVessel)) {
				fighters.push_back(ska::PositionComponent::getCenterPosition(entities.getComponent<ska::PositionComponent>(entity), entities.getComponent<ska::HitboxComponent>(entity)));
			}
		}
	}
	const auto halo = [&](const float x, const float y) {
		auto most = 0.F;
		for (const auto& f : fighters) {
			const auto d = std::hypot(x - f.x, (y - f.y) * 0.8F) / static_cast<float>(Block);
			most = std::max(most, std::clamp((HaloRadius - d) / HaloSoft, 0.F, 1.F));
		}
		return most;
	};
	const auto alpha = [&](const float x, const float y) {
		const auto value = painted->at(x / Block, y / Block) * kept;
		return fighters.empty() || value >= 1.F ? value : std::max(value, halo(x, y));
	};
	// (The squares of a screen, hundreds : drawn all at once, those side by side of one value as one ; a call for each weighed
	// on a phone)
	static auto squares = std::vector<std::pair<unsigned char, ska::Rectangle>>{};
	squares.clear();
	const auto draw = [&](const unsigned char value, const ska::Rectangle& box) {
		if (!squares.empty()) {
			auto& [last, run] = squares.back();
			if (value == last && box.y == run.y && box.h == run.h && box.x == run.x + run.w) {
				run.w += box.w;
				return;
			}
		}
		squares.emplace_back(value, box);
	};
	const auto left = display.x / Cell * Cell - Cell / 2, top = display.y / Cell * Cell - Cell / 2;
	for (auto y = top; y < display.y + display.h + Cell; y += Cell) {
		for (auto x = left; x < display.x + display.w + Cell; x += Cell) {
			// (Between the middles of 4 cells : their values at its corners)
			const auto fx = static_cast<float>(x), fy = static_cast<float>(y);
			const float a = alpha(fx, fy), b = alpha(fx + Cell, fy), c = alpha(fx, fy + Cell), d = alpha(fx + Cell, fy + Cell);
			if (a == b && a == c && a == d) {
				if (a < 1.F) {
					draw(WorldAlpha(a), ska::Rectangle{ x - display.x, y - display.y, Cell, Cell });
				}
				continue;
			}
			for (auto j = 0; j < Parts; j++) {
				const auto v = (static_cast<float>(j) + 0.5F) / Parts;
				for (auto i = 0; i < Parts; i++) {
					const auto u = (static_cast<float>(i) + 0.5F) / Parts;
					const auto value = (a * (1.F - u) + b * u) * (1.F - v) + (c * (1.F - u) + d * u) * v;
					draw(WorldAlpha(value), ska::Rectangle{ x + i * Part - display.x, y + j * Part - display.y, Part, Part });
				}
			}
		}
	}
	// The bare paper : a block all paper at once (how far in it is), a block its edge goes through by its parts (World/Borders, WorldStreamer)
	const auto& world = m_look.m_worldState;
	constexpr auto Pieces = WorldStreamer::PaperParts;
	constexpr auto Small = Block / Pieces;
	for (auto by = display.y / Block - 1; by <= (display.y + display.h) / Block + 1; by++) {
		for (auto bx = display.x / Block - 1; bx <= (display.x + display.w) / Block + 1; bx++) {
			const auto kind = world.paperKind(bx, by);
			// (Its chunk not there yet : bare paper far in, a page not drawn yet, rather than black)
			if (kind == 4) {
				draw(static_cast<unsigned char>(WorldStreamer::PaperAlpha), ska::Rectangle{ bx * Block - display.x, by * Block - display.y, Block, Block });
			} else if (kind == 3) {
				draw(static_cast<unsigned char>(WorldStreamer::PaperFaded), ska::Rectangle{ bx * Block - display.x, by * Block - display.y, Block, Block });
			} else if (kind == 2) {
				draw(static_cast<unsigned char>(world.paperAlpha(bx, by, Pieces / 2, Pieces / 2)), ska::Rectangle{ bx * Block - display.x, by * Block - display.y, Block, Block });
			} else if (kind == 1) {
				for (auto j = 0; j < Pieces; j++) {
					for (auto i = 0; i < Pieces; i++) {
						const auto alpha = world.paperAlpha(bx, by, i, j);
						if (alpha < 255) {
							draw(static_cast<unsigned char>(alpha), ska::Rectangle{ bx * Block + i * Small - display.x, by * Block + j * Small - display.y, Small, Small });
						}
					}
				}
			}
		}
	}
	renderer.drawAlphaRects(squares);
}
