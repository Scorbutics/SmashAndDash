#pragma once
#include <functional>
#include <map>
#include <optional>
#include <string>
#include "Canvas.h"
#include "Graphic/Texture.h"
#include "../../Gameplay/Data/ScreenModel.h"

namespace Ui {
	// Draws a screen described by a script (ScreenModel), as it is now : the menus (ScriptScreen), the pieces over the map and
	// the battles (ScreenOverlay)
	class ScreenPainter {
	public:
		// By their names (game.screen track) : the bars on their way to their value (and the part lost), the texts being written
		struct Tracked {
			float value = 0.F;
			float trail = 0.F;
			unsigned int hold = 0;
			std::string text;
			unsigned int age = 0;
			bool seen = false;
		};
		using Tracking = std::function<const Tracked*(const std::string&)>;

		// All of it faded and moved
		void render(Canvas& canvas, const ScreenModel& screen, unsigned int time, const Tracking& tracked = {}, unsigned char alpha = 255, int dx = 0, int dy = 0) const;

	private:
		void sprite(Canvas& canvas, int monster, int x, int y, float scale, unsigned char alpha, unsigned int time) const;
		// Its frame of the map, facing, still : x y the top left of the frame, bigger around its centre
		void sheet(Canvas& canvas, int monster, int x, int y, float scale, unsigned char alpha) const;
		const ska::Texture* charset(int monster) const;
		const ska::Texture* picture(const std::string& file) const;

		mutable std::map<int, std::optional<ska::Texture>> m_charsets;
		mutable std::map<std::string, std::optional<ska::Texture>> m_pictures;
	};
}
