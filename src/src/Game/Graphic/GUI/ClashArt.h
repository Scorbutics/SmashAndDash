#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <SDL3/SDL.h>
#include "Core/Draw/Renderer.h"
#include "../../Gameplay/Fight/BattleStage.h"
#include "Canvas.h"
#include "Draw.h"

// What the files of the clash drawing share (ClashArena.cpp, ClashGround.cpp, ClashBackdrop.cpp, ClashScreens.cpp) : the
// sizes of the battleground, its easings, its colours and its strokes
namespace clash {
	// The blocks kept around the chromis of the player (each side), the blocks that break around the clash
	inline constexpr int Radius = 18;
	inline constexpr float ShatterRadius = 10.F;
	// The battleground in perspective (as the racing games of the arcades) : the ground from "NearRow" blocks behind the
	// Chromis of the player to "FarRow" blocks in front, "SideBlocks" each side ; the camera "CameraHeight" blocks high,
	// the chromis of the player "PlayerDepth" blocks in front of it
	inline constexpr int NearRow = -1;
	inline constexpr int FarRow = 17;
	inline constexpr int SideBlocks = 22;
	inline constexpr float CameraHeight = 1.5F;
	inline constexpr float PlayerDepth = 2.5F;
	inline constexpr float Pi = 3.14159265F;

	using Step = BattleTurn::Step;
	using Ui::Byte;
	using Ui::Hash;
	using Ui::Rgba;
	using Ui::Upper;

	inline float Clamp01(float value) { return std::clamp(value, 0.F, 1.F); }
	inline float EaseOut(float t) { t = Clamp01(t); return 1.F - (1.F - t) * (1.F - t) * (1.F - t); }
	inline float EaseIn(float t) { t = Clamp01(t); return t * t; }
	inline float EaseOutBack(float t) {
		t = Clamp01(t);
		constexpr auto c = 1.9F;
		const auto u = t - 1.F;
		return 1.F + (c + 1.F) * u * u * u + c * u * u;
	}
	inline float Bounce(float t) {
		t = Clamp01(t);
		if (t < 0.55F) {
			return EaseIn(t / 0.55F);
		}
		const auto u = (t - 0.55F) / 0.45F;
		return 1.F - 0.18F * std::sin(u * Pi) * (1.F - u);
	}
	inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
	// The colours of the theme (tools/tilegen/ui.py) : sumi ink on parchment, the red of a seal, the teal of what is chosen,
	// ochre
	inline ska::Color Sumi(float alpha = 255.F) { return Theme::color("ink", Byte(alpha)); }
	inline ska::Color Paper(float alpha = 255.F) { return Theme::color("carnet.page", Byte(alpha)); }
	inline ska::Color Seal(float alpha = 255.F) { return Theme::color("cinnabar", Byte(alpha)); }
	inline ska::Color Jade(float alpha = 255.F) { return Theme::color("teal", Byte(alpha)); }
	inline ska::Color Ochre(float alpha = 255.F) { return Theme::color("ochre", Byte(alpha)); }

	inline ska::Color Wash(const std::array<std::uint8_t, 4>& c, float alpha) {
		return ska::Color{ c[0], c[1], c[2], Byte(static_cast<float>(c[3]) * alpha) };
	}

	inline Ui::TextStyle Style(unsigned int size, ska::Color color, int outline, ska::Color outlineColor, float scale = 1.F, float alpha = 255.F) {
		auto style = Ui::TextStyle{};
		style.size = size;
		style.color = color;
		style.outline = outline;
		style.outlineColor = outlineColor;
		style.scale = scale;
		style.alpha = Byte(alpha);
		return style;
	}

	// A big word, brushed : its centre at x y, a wash of ink under it, a thick outline
	inline void Shout(const Ui::Canvas& canvas, const std::string& text, unsigned int size, ska::Color color, ska::Color outline, float x, float y, float scale, float alpha) {
		if (alpha <= 0.F || text.empty()) {
			return;
		}
		const auto top = static_cast<int>(y - static_cast<float>(size) * 0.62F);
		const auto shadow = std::max(2, static_cast<int>(static_cast<float>(size) / 16.F));
		canvas.text(text, Style(size, Sumi(), 0, Sumi(), scale, alpha * 0.45F), static_cast<int>(x) + shadow, top + shadow, Ui::Align::Center);
		canvas.text(text, Style(size, color, std::max(2, static_cast<int>(size) / 18), outline, scale, alpha), static_cast<int>(x), top, Ui::Align::Center);
	}

	// A line with transparency, "thickness" lines side by side
	inline void Line(const Ui::Canvas& canvas, ska::Color color, float x1, float y1, float x2, float y2, int thickness = 1) {
		auto& renderer = canvas.renderer();
		renderer.setRenderDrawBlendMode(SDL_BLENDMODE_BLEND);
		const auto dx = x2 - x1;
		const auto dy = y2 - y1;
		const auto length = std::max(0.001F, std::sqrt(dx * dx + dy * dy));
		const auto nx = -dy / length;
		const auto ny = dx / length;
		for (auto i = 0; i < thickness; i++) {
			const auto o = static_cast<float>(i) - static_cast<float>(thickness - 1) / 2.F;
			renderer.drawColorLine(color, ska::Point<int>{ static_cast<int>(x1 + nx * o), static_cast<int>(y1 + ny * o) }, ska::Point<int>{ static_cast<int>(x2 + nx * o), static_cast<int>(y2 + ny * o) });
		}
		renderer.setRenderDrawBlendMode(SDL_BLENDMODE_NONE);
	}

	inline void Ellipse(const Ui::Canvas& canvas, float cx, float cy, float rx, float ry, ska::Color color) {
		if (rx <= 0.F || ry <= 0.F) {
			return;
		}
		for (auto dy = -ry; dy <= ry; dy += 2.F) {
			const auto w = rx * std::sqrt(std::max(0.F, 1.F - (dy / ry) * (dy / ry)));
			canvas.fill(color, ska::Rectangle{ static_cast<int>(cx - w), static_cast<int>(cy + dy), static_cast<int>(2.F * w), 2 });
		}
	}

	// A box slanted as the boxes of the fighting games (its top shifted right by "slant")
	inline void Slanted(const Ui::Canvas& canvas, float x, float y, float w, float h, float slant, ska::Color color) {
		for (auto row = 0.F; row < h; row += 2.F) {
			const auto shift = slant * (1.F - row / h);
			canvas.fill(color, ska::Rectangle{ static_cast<int>(x + shift), static_cast<int>(y + row), static_cast<int>(w), 2 });
		}
	}

	// A jagged bolt from a to b
	inline void Bolt(const Ui::Canvas& canvas, float ax, float ay, float bx, float by, float jitter, int seed, ska::Color glow, float alpha) {
		constexpr auto Segments = 9;
		const auto dx = bx - ax;
		const auto dy = by - ay;
		const auto length = std::max(0.001F, std::sqrt(dx * dx + dy * dy));
		const auto nx = -dy / length;
		const auto ny = dx / length;
		auto px = ax;
		auto py = ay;
		for (auto i = 1; i <= Segments; i++) {
			const auto t = static_cast<float>(i) / static_cast<float>(Segments);
			const auto off = i == Segments ? 0.F : (Hash(seed, i) - 0.5F) * 2.F * jitter;
			const auto qx = ax + dx * t + nx * off;
			const auto qy = ay + dy * t + ny * off;
			Line(canvas, Rgba(glow.r, glow.g, glow.b, alpha * 0.55F), px, py, qx, qy, 7);
			Line(canvas, Rgba(255, 255, 255, alpha), px, py, qx, qy, 3);
			px = qx;
			py = qy;
		}
	}
}
