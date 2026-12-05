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
	// (A battle, a room : no storm on the screen)
	auto& weather = m_look.m_worldState.storm();
	const auto player = m_look.m_worldState.playerPosition();
	const auto there = weather.shown() && player && m_look.m_worldState.battleStage() == nullptr;
	const auto px = there ? player->x + 24.F - static_cast<float>(m_look.m_camera.getDisplay().x) : 0.F;
	const auto py = there ? player->y + 24.F - static_cast<float>(m_look.m_camera.getDisplay().y) : 0.F;
	struct {
		float paper[4];
		float screen[4];
		float world[4];
		float storm[4];
	} uniforms{ { s, s, s, s }, { static_cast<float>(screen.x), static_cast<float>(screen.y), 7.13F, m_look.m_worldState.roofView().intro() >= 0.F ? 1.F : 0.F },
		{ static_cast<float>(m_look.m_camera.getDisplay().x % 48000), static_cast<float>(m_look.m_camera.getDisplay().y % 48000), there ? weather.light() : m_look.m_worldState.roofView().lit(), 0.F },
		// (In the eye of the storm, on the roof of a tower : its light, hardly its fog)
		{ there ? weather.fog() : m_look.m_worldState.roofView().storm() ? m_look.m_worldState.roofView().gloom() : 0.F, there ? px : static_cast<float>(m_look.m_camera.getDisplay().w) / 2.F, there ? py : static_cast<float>(m_look.m_camera.getDisplay().h) / 2.F, there ? weather.sight() * units::BlockLength : m_look.m_worldState.roofView().sight() } };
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
	// (A battle is in colours, what is not painted yet too ; the bare paper stays)
	const auto battle = m_look.m_worldState.battleStage() != nullptr;
	const auto alpha = [&](const float x, const float y) { return battle ? 1.F : painted->at(x / Block, y / Block) * kept; };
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
