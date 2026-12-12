#include "Game/__internalConfig/LoggerConfig.h"
#include "ClashArena.h"
#include "ClashArt.h"
#include "Draw.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <unordered_set>
#include <SDL3/SDL.h>
#include "Core/Draw/Renderer.h"
#include "Core/ECS/EntityManager.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "Graphic/GraphicComponent.h"
#include "Graphic/SDLSurface.h"
#include "Graphic/System/CameraSystem.h"
#include "World/TileWorld.h"
#include "World/Tileset.h"
#include "../../Gameplay/Fight/BattleComponent.h"
#include "../../Gameplay/Mobs/Grade.h"
#include "../../Gameplay/Fight/BattleEffects.h"
#include "BattleAuras.h"
#include "../../Gameplay/Fight/FighterComponent.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/Fight/BattleRules.h"
#include "../../Gameplay/World/Generation/Png.h"

// What is behind and around the battleground of a clash : the sky, the land far away, what drifts in the air (ClashArena)
using namespace clash;

namespace {
	// What the drawing of a land is given : where it goes, the backdrop of the turn
	struct Land {
		Ui::Canvas& canvas;
		float alpha;
		ska::Point<int> offset;
		float horizon;
		ska::Point<int> screen;
		const TurnBackdrop& backdrop;
		unsigned int time;
		int bottom;
	};
	constexpr auto LandStep = 4;

	void Column(const Land& land, int x, float top, const std::array<std::uint8_t, 4>& color) {
		const auto from = static_cast<int>(top);
		if (from < land.bottom) {
			land.canvas.fill(Wash(color, land.alpha), ska::Rectangle{ x, from, LandStep, land.bottom - from });
		}
	}

	// A smooth hill of a noise : the same at each frame
	float noise(float x, int seed) {
		const auto i = static_cast<int>(std::floor(x));
		const auto f = x - static_cast<float>(i);
		const auto s = f * f * (3.F - 2.F * f);
		return Lerp(Hash(i, seed), Hash(i + 1, seed), s);
	}

	// Inside a great trunk : the wood up to the top, its ridges, holes where the light comes, roots at the foot
	void Hollow(const Land& land) {
		auto& canvas = land.canvas;
		const auto alpha = land.alpha;
		const auto offset = land.offset;
		const auto horizon = land.horizon;
		const auto screen = land.screen;
		const auto w = static_cast<float>(land.screen.x);
		const auto h = static_cast<float>(land.screen.y);
		const auto bottom = land.bottom;
		const auto& b = land.backdrop;
		const auto column = [&land](int x, float top, const std::array<std::uint8_t, 4>& color) { Column(land, x, top, color); };
		canvas.fill(Wash(b.far, alpha), ska::Rectangle{ 0, 0, screen.x, bottom });
		for (auto x = 0; x < screen.x; x += LandStep) {
			const auto u = static_cast<float>(x) - static_cast<float>(offset.x) / 3.F;
			const auto ridge = noise(u / 22.F + 2.F * noise(u / 140.F, 110), 111);
			if (ridge > 0.58F) {
				canvas.fill(Wash(b.near, alpha * Clamp01((ridge - 0.58F) * 4.F)), ska::Rectangle{ x, 0, LandStep, bottom });
			}
		}
		for (auto i = 0; i < 4; i++) {
			const auto cx = w * (0.12F + 0.25F * static_cast<float>(i) + 0.1F * Hash(i, 112)) + static_cast<float>(offset.x) / 3.F;
			const auto cy = horizon - h * (0.14F + 0.2F * Hash(i, 113));
			const auto rx = w * (0.018F + 0.022F * Hash(i, 114));
			Ellipse(canvas, cx, cy, rx * 1.45F, rx * 1.9F, Wash(b.near, alpha));
			Ellipse(canvas, cx, cy, rx, rx * 1.4F, Wash(b.crest, alpha));
		}
		for (auto x = 0; x < screen.x; x += LandStep) {
			const auto u = static_cast<float>(x) - static_cast<float>(offset.x) / 2.F;
			const auto root = std::abs(std::sin(u / 46.F + 3.F * noise(u / 120.F, 115)));
			column(x, horizon - h * (0.015F + 0.09F * std::pow(root, 3.F) * noise(u / 90.F, 116) + 0.02F * noise(u / 30.F, 117)), b.near);
		}
	}

	// A furnace, a workshop : walls of brick or of plaster
	void Indoors(const Land& land) {
		auto& canvas = land.canvas;
		const auto alpha = land.alpha;
		const auto offset = land.offset;
		const auto horizon = land.horizon;
		const auto screen = land.screen;
		const auto w = static_cast<float>(land.screen.x);
		const auto h = static_cast<float>(land.screen.y);
		const auto bottom = land.bottom;
		const auto& b = land.backdrop;
		canvas.fill(Wash(b.far, alpha), ska::Rectangle{ 0, 0, screen.x, bottom });
		const auto shift = offset.x / 3;
		if (b.land == FarLand::Furnace) {
			// Courses of bricks, then the mouths of the furnaces that breathe
			for (auto row = 0; row * 26 < bottom; row++) {
				canvas.fill(Wash(b.near, alpha), ska::Rectangle{ 0, row * 26, screen.x, 3 });
				for (auto x = (row % 2) * 34 - 68; x < screen.x + 68; x += 68) {
					canvas.fill(Wash(b.near, alpha), ska::Rectangle{ x + shift, row * 26, 3, 26 });
				}
			}
			for (auto i = 0; i < 3; i++) {
				const auto cx = w * (0.2F + 0.3F * static_cast<float>(i)) + static_cast<float>(shift);
				const auto glow = 0.7F + 0.3F * std::sin(static_cast<float>(land.time) / (260.F + 90.F * static_cast<float>(i)) + static_cast<float>(i) * 2.F);
				const auto rx = w * 0.055F;
				const auto top = horizon - h * 0.13F;
				Ellipse(canvas, cx, top, rx * 1.35F, rx * 1.05F, Wash(b.near, alpha));
				canvas.fill(Wash(b.near, alpha), ska::Rectangle{ static_cast<int>(cx - rx * 1.35F), static_cast<int>(top), static_cast<int>(rx * 2.7F), bottom - static_cast<int>(top) });
				Ellipse(canvas, cx, top, rx, rx * 0.75F, Wash(b.crest, alpha * glow));
				canvas.fill(Wash(b.crest, alpha * glow), ska::Rectangle{ static_cast<int>(cx - rx), static_cast<int>(top), static_cast<int>(2.F * rx), bottom - static_cast<int>(top) - static_cast<int>(h * 0.03F) });
			}
			return;
		}
		// The workshop : tall windows, a rail, the splashes of the colours that are left
		for (auto i = 0; i < 4; i++) {
			const auto x = static_cast<int>(w * (0.08F + 0.25F * static_cast<float>(i))) + shift;
			const auto top = static_cast<int>(horizon - h * 0.34F);
			const auto width = static_cast<int>(w * 0.09F);
			const auto height = static_cast<int>(h * 0.24F);
			canvas.fill(Wash(b.near, alpha), ska::Rectangle{ x - 6, top - 6, width + 12, height + 12 });
			canvas.fill(Wash(b.crest, alpha), ska::Rectangle{ x, top, width, height });
			canvas.fill(Wash(b.near, alpha), ska::Rectangle{ x + width / 2 - 2, top, 4, height });
			canvas.fill(Wash(b.near, alpha), ska::Rectangle{ x, top + height / 2 - 2, width, 4 });
		}
		canvas.fill(Wash(b.near, alpha), ska::Rectangle{ 0, static_cast<int>(horizon - h * 0.05F), screen.x, bottom });
		const std::array<ska::Color, 4> paints{ Seal(150.F * alpha), Jade(150.F * alpha), Ochre(160.F * alpha), Rgba(90, 120, 190, 140.F * alpha) };
		for (auto i = 0; i < 9; i++) {
			const auto cx = Hash(i, 120) * w + static_cast<float>(shift);
			const auto cy = horizon - h * (0.02F + 0.36F * Hash(i, 121));
			const auto r = 6.F + 12.F * Hash(i, 122);
			Ellipse(canvas, cx, cy, r, r * 0.7F, paints[static_cast<std::size_t>(i % 4)]);
			// (A drip)
			canvas.fill(paints[static_cast<std::size_t>(i % 4)], ska::Rectangle{ static_cast<int>(cx), static_cast<int>(cy), 3, static_cast<int>(r * (1.2F + 1.6F * Hash(i, 123))) });
		}
	}

	// A cave, a room : a wall up to the top of the screen
	void Walls(const Land& land) {
		auto& canvas = land.canvas;
		const auto alpha = land.alpha;
		const auto offset = land.offset;
		const auto horizon = land.horizon;
		const auto screen = land.screen;
		const auto w = static_cast<float>(land.screen.x);
		const auto h = static_cast<float>(land.screen.y);
		const auto bottom = land.bottom;
		const auto& b = land.backdrop;
		const auto column = [&land](int x, float top, const std::array<std::uint8_t, 4>& color) { Column(land, x, top, color); };
		// A wall up to the top of the screen
		canvas.fill(Wash(b.far, alpha), ska::Rectangle{ 0, 0, screen.x, bottom });
		if (b.land == FarLand::Room) {
			const auto shift = offset.x / 3;
			for (auto x = -80; x < screen.x + 80; x += 132) {
				canvas.fill(Wash(b.near, alpha), ska::Rectangle{ x + shift, 0, 18, bottom });
			}
			canvas.fill(Wash(b.near, alpha), ska::Rectangle{ 0, static_cast<int>(horizon - h * 0.30F), screen.x, 16 });
			canvas.fill(Wash(b.near, alpha), ska::Rectangle{ 0, static_cast<int>(horizon - h * 0.05F), screen.x, bottom });
			// A window of light
			canvas.fill(Wash(b.crest, alpha), ska::Rectangle{ static_cast<int>(w * 0.58F) + shift, static_cast<int>(horizon - h * 0.25F), static_cast<int>(w * 0.11F), static_cast<int>(h * 0.14F) });
			return;
		}
		for (auto x = 0; x < screen.x; x += LandStep) {
			const auto u = static_cast<float>(x - offset.x / 3);
			// The rock at the foot of the wall, the stalactites from the vault
			column(x, horizon - h * (0.03F + 0.14F * noise(u / 90.F, 90) + 0.03F * noise(u / 17.F, 91)), b.near);
			const auto spike = std::pow(noise(u / 34.F, 92), 4.F);
			canvas.fill(Wash(b.near, alpha), ska::Rectangle{ x, 0, LandStep, static_cast<int>(h * (0.05F + 0.04F * noise(u / 120.F, 93) + 0.22F * spike)) });
		}
		// Glints in the rock
		for (auto i = 0; i < 18; i++) {
			const auto twinkle = 0.5F + 0.5F * std::sin(static_cast<float>(land.time) / (300.F + Hash(i, 94) * 400.F) + static_cast<float>(i));
			canvas.fill(Wash(b.crest, alpha * twinkle), ska::Rectangle{ static_cast<int>(Hash(i, 95) * w), static_cast<int>(horizon * (0.35F + 0.55F * Hash(i, 96))), 4, 4 });
		}
	}

	// Two ranges far away : the sea, the peaks, the dunes, a forest, hills
	void Ranges(const Land& land) {
		auto& canvas = land.canvas;
		const auto alpha = land.alpha;
		const auto offset = land.offset;
		const auto horizon = land.horizon;
		const auto screen = land.screen;
		const auto w = static_cast<float>(land.screen.x);
		const auto h = static_cast<float>(land.screen.y);
		const auto bottom = land.bottom;
		const auto& b = land.backdrop;
		const auto column = [&land](int x, float top, const std::array<std::uint8_t, 4>& color) { Column(land, x, top, color); };
		// Two ranges, the far one slides less
		for (auto layer = 0; layer < 2; layer++) {
			const auto& color = layer == 0 ? b.far : b.near;
			const auto slide = static_cast<float>(offset.x) / (layer == 0 ? 4.F : 2.F);
			const auto tall = h * (layer == 0 ? 1.F : 0.62F);
			const auto seed = 80 + layer * 3;
			if (b.land == FarLand::Sea) {
				if (layer == 0) {
					// An island far away
					for (auto x = 0; x < screen.x; x += LandStep) {
						const auto u = (static_cast<float>(x) - slide - w * 0.2F) / (w * 0.13F);
						if (std::abs(u) < 1.F) {
							column(x, horizon - h * 0.12F * (1.F - u * u) * (0.8F + 0.4F * noise(static_cast<float>(x) / 30.F, seed)), color);
						}
					}
				} else {
					// The water, its strokes of foam
					canvas.fill(Wash(color, alpha), ska::Rectangle{ 0, static_cast<int>(horizon - h * 0.075F), screen.x, bottom - static_cast<int>(horizon - h * 0.075F) });
					for (auto i = 0; i < 26; i++) {
						const auto run = std::fmod(static_cast<float>(land.time) * (0.006F + 0.01F * Hash(i, 83)) + Hash(i, 84) * w, w + 120.F) - 60.F;
						canvas.fill(Wash(b.crest, alpha), ska::Rectangle{ static_cast<int>(run), static_cast<int>(horizon - h * 0.07F * Hash(i, 85)), 18 + static_cast<int>(Hash(i, 86) * 40.F), 2 });
					}
				}
				continue;
			}
			for (auto x = 0; x < screen.x; x += LandStep) {
				const auto u = static_cast<float>(x) - slide;
				auto rise = 0.F;
				if (b.land == FarLand::Peaks) {
					// Sharp summits : folds of noise
					const auto fold = 1.F - std::abs(2.F * noise(u / 150.F, seed) - 1.F);
					rise = 0.05F + 0.24F * fold * fold + 0.025F * noise(u / 28.F, seed + 1);
				} else if (b.land == FarLand::Dunes) {
					// Long backs, a sharper side
					const auto wave = noise(u / 260.F + 0.35F * noise(u / 110.F, seed + 1), seed);
					rise = 0.03F + 0.13F * wave * wave;
				} else if (b.land == FarLand::Forest) {
					// A line of round crowns over the hills
					const auto crown = std::abs(std::sin(u / (layer == 0 ? 15.F : 23.F) + 3.F * noise(u / 80.F, seed + 1)));
					rise = 0.07F + 0.07F * noise(u / 210.F, seed) + 0.035F * crown;
				} else {
					rise = 0.04F + 0.14F * noise(u / 230.F, seed) + 0.02F * noise(u / 70.F, seed + 1);
				}
				const auto top = horizon - tall * rise;
				column(x, top, color);
				// Its crest : the snow on the summits, the light on the backs
				const auto snow = b.land == FarLand::Peaks ? std::max(0.F, tall * (rise - 0.19F)) : (layer == 0 ? 0.F : 3.F);
				if (snow > 0.F && b.crest[3] > 0) {
					canvas.fill(Wash(b.crest, alpha), ska::Rectangle{ x, static_cast<int>(top), LandStep, static_cast<int>(snow) + 1 });
				}
			}
		}
	}
}

void ClashArena::renderSky(Ui::Canvas& canvas, float alpha, ska::Point<int> offset) const {
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto horizon = view().horizon + static_cast<float>(offset.y);
	const auto& b = m_stage.turn.backdrop;
	// A wash of watercolour, from the top down to the horizon
	for (auto y = 0; y < static_cast<int>(horizon) + 4; y += 4) {
		const auto u = Clamp01(static_cast<float>(y) / horizon);
		const auto mix = [u](std::uint8_t top, std::uint8_t low) { return static_cast<int>(Lerp(static_cast<float>(top), static_cast<float>(low), u)); };
		canvas.fill(Rgba(mix(b.skyTop[0], b.skyHorizon[0]), mix(b.skyTop[1], b.skyHorizon[1]), mix(b.skyTop[2], b.skyHorizon[2]), 255.F * alpha), ska::Rectangle{ 0, y, screen.x, 4 });
	}
	// The sun (the moon), as stamped
	const auto radius = h * b.sunSize;
	const auto sunX = w * 0.63F + static_cast<float>(offset.x) / 2.F;
	const auto sunY = horizon - h * b.sunHeight;
	for (auto dy = -radius; dy <= radius; dy += 2.F) {
		const auto y = sunY + dy;
		if (y > horizon) {
			break;
		}
		const auto half = radius * std::sqrt(std::max(0.F, 1.F - (dy / radius) * (dy / radius)));
		canvas.fill(Wash(b.sun, alpha), ska::Rectangle{ static_cast<int>(sunX - half), static_cast<int>(y), static_cast<int>(2.F * half), 2 });
	}
	renderLand(canvas, alpha, offset, horizon);
	renderAir(canvas, alpha, offset, horizon);
}

void ClashArena::renderLand(Ui::Canvas& canvas, float alpha, ska::Point<int> offset, float horizon) const {
	const auto& b = m_stage.turn.backdrop;
	if (b.land == FarLand::None) {
		return;
	}
	const auto land = Land{ canvas, alpha, offset, horizon, screenSize(), b, m_time, static_cast<int>(horizon) + 4 };
	switch (b.land) {
	case FarLand::Hollow: Hollow(land); break;
	case FarLand::Furnace:
	case FarLand::Workshop: Indoors(land); break;
	case FarLand::Cave:
	case FarLand::Room: Walls(land); break;
	default: Ranges(land); break;
	}
}

void ClashArena::renderAir(Ui::Canvas& canvas, float alpha, ska::Point<int> offset, float horizon) const {
	const auto& b = m_stage.turn.backdrop;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto time = static_cast<float>(m_time);
	if (b.air == "clouds") {
		// Long strokes that drift
		for (auto i = 0; i < 7; i++) {
			const auto y = horizon * (0.12F + 0.55F * Hash(i, 70));
			const auto run = std::fmod(time * (0.02F + 0.03F * Hash(i, 71)) + Hash(i, 72) * w, w + 400.F) - 200.F;
			const auto length = 180.F + Hash(i, 73) * 200.F;
			canvas.fill(Wash(b.airColor, alpha), ska::Rectangle{ static_cast<int>(w - run), static_cast<int>(y), static_cast<int>(length), 6 });
			canvas.fill(Wash(b.airColor, alpha * 0.6F), ska::Rectangle{ static_cast<int>(w - run + 40.F), static_cast<int>(y) + 6, static_cast<int>(length * 0.7F), 4 });
		}
		return;
	}
	if (b.air.empty()) {
		return;
	}
	if (b.air == "drops") {
		// Water falling from the vault, a ring where it lands
		for (auto i = 0; i < 16; i++) {
			const auto period = 1300.F + 1500.F * Hash(i, 130);
			const auto p = std::fmod(time + Hash(i, 131) * period, period) / period;
			const auto x = Hash(i, 132) * w + static_cast<float>(offset.x) / 2.F;
			const auto land = horizon * (0.9F + 0.1F * Hash(i, 133));
			if (p < 0.75F) {
				const auto fall = (p / 0.75F) * (p / 0.75F);
				canvas.fill(Wash(b.airColor, alpha), ska::Rectangle{ static_cast<int>(x), static_cast<int>(fall * land), 2, 4 + static_cast<int>(fall * 10.F) });
			} else {
				const auto spread = (p - 0.75F) / 0.25F;
				const auto half = static_cast<int>(3.F + 14.F * spread);
				canvas.fill(Wash(b.airColor, alpha * (1.F - spread)), ska::Rectangle{ static_cast<int>(x) - half, static_cast<int>(land), 2 * half, 2 });
			}
		}
		return;
	}
	// What falls (petals, leaves, snow), what floats (motes), what rises (embers), over the sky and the far ground
	const auto embers = b.air == "embers";
	const auto snow = b.air == "snow";
	const auto motes = b.air == "motes";
	const auto count = snow ? 90 : (motes ? 36 : (embers ? 48 : 34));
	for (auto i = 0; i < count; i++) {
		const auto speed = embers ? -0.05F - 0.07F * Hash(i, 101) : (motes ? -0.008F - 0.012F * Hash(i, 101) : (snow ? 0.035F : 0.05F) + 0.04F * Hash(i, 101));
		const auto area = h * 0.78F;
		auto y = std::fmod(time * speed + Hash(i, 102) * area, area);
		y = y < 0.F ? y + area : y;
		const auto sway = std::sin(time / (500.F + 400.F * Hash(i, 103)) + static_cast<float>(i)) * (snow ? 14.F : 28.F);
		const auto drift = time * (snow || motes || embers ? 0.006F : 0.03F);
		const auto x = std::fmod(Hash(i, 104) * w + drift, w) + sway + static_cast<float>(offset.x) / 2.F;
		const auto size = 3 + static_cast<int>(Hash(i, 105) * (snow ? 4.F : 5.F));
		const auto twinkle = motes || embers ? 0.4F + 0.6F * std::abs(std::sin(time / 400.F + static_cast<float>(i))) : 1.F;
		// (A petal, a leaf turns : wider, then thinner)
		const auto turn = snow || motes || embers ? 1.F : 0.3F + 0.7F * std::abs(std::sin(time / 260.F + static_cast<float>(i)));
		canvas.fill(Wash(b.airColor, alpha * twinkle), ska::Rectangle{ static_cast<int>(x), static_cast<int>(y), std::max(2, static_cast<int>(static_cast<float>(size) * (snow || motes || embers ? 1.F : 1.7F) * turn)), size });
	}
}

void ClashArena::renderPlatform(Ui::Canvas& canvas, ska::Point<float> center, float rx, float ry, float drop, float alpha) const {
	if (drop <= 0.F || alpha <= 0.F) {
		return;
	}
	const auto h = static_cast<float>(screenSize().y);
	const auto y = center.y - (1.F - Bounce(drop)) * h * 0.4F;
	const auto spread = 1.F + 0.25F * (1.F - Clamp01(drop * 1.4F));
	Ellipse(canvas, center.x, y + ry * 0.35F, rx * 1.08F * spread, ry * 1.1F, Rgba(0, 0, 0, 90.F * alpha));
	Ellipse(canvas, center.x, y, rx * spread, ry, Rgba(60, 48, 36, 150.F * alpha));
	Ellipse(canvas, center.x, y - ry * 0.12F, rx * 0.86F * spread, ry * 0.76F, Rgba(255, 245, 220, 46.F * alpha));
	Ellipse(canvas, center.x, y - ry * 0.18F, rx * 0.6F * spread, ry * 0.5F, Rgba(255, 255, 255, 30.F * alpha));
	// The dust of its landing
	if (drop >= 1.F) {
		return;
	}
	if (drop > 0.55F) {
		const auto d = (drop - 0.55F) / 0.45F;
		for (auto i = 0; i < 24; i++) {
			const auto angle = static_cast<float>(i) * 2.F * Pi / 24.F;
			const auto radius = 1.F + d * 0.5F;
			canvas.fill(Rgba(240, 220, 190, 200.F * (1.F - d) * alpha), ska::Rectangle{ static_cast<int>(center.x + std::cos(angle) * rx * radius), static_cast<int>(center.y + std::sin(angle) * ry * radius), 6, 6 });
		}
	}
}
