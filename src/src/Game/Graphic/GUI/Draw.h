#pragma once
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include "Core/Draw/Color.h"

// The small things the drawings of the interface share
namespace Ui {
	inline unsigned char Byte(float value) { return static_cast<unsigned char>(std::clamp(value, 0.F, 255.F)); }

	inline ska::Color Rgba(int r, int g, int b, float alpha = 255.F) {
		return ska::Color{ Byte(static_cast<float>(r)), Byte(static_cast<float>(g)), Byte(static_cast<float>(b)), Byte(alpha) };
	}

	// A number in 0 .. 1 from integers : a drawing does not roll the dice of the battle (its replays stay the same), and what
	// it places stays in its place from a frame to the next
	inline float Hash(int a, int b, int c = 0) {
		auto h = static_cast<unsigned int>(a) * 374761393U + static_cast<unsigned int>(b) * 668265263U + static_cast<unsigned int>(c) * 2147483647U;
		h = (h ^ (h >> 13U)) * 1274126177U;
		h ^= h >> 16U;
		return static_cast<float>(h & 0xFFFFU) / 65535.F;
	}

	// Upper case (UTF-8) : the ASCII letters and the accented Latin letters (à .. þ : 0xC3 0xA0 .. 0xC3 0xBE)
	inline std::string Upper(std::string text) {
		for (auto i = std::size_t{ 0 }; i < text.size(); i++) {
			const auto u = static_cast<unsigned char>(text[i]);
			if (u < 0x80) {
				text[i] = static_cast<char>(std::toupper(u));
			} else if (u == 0xC3 && i + 1 < text.size()) {
				const auto next = static_cast<unsigned char>(text[i + 1]);
				if (next >= 0xA0 && next <= 0xBE && next != 0xB7) {
					text[i + 1] = static_cast<char>(next - 0x20);
				}
				i++;
			}
		}
		return text;
	}
}
