#pragma once
#include <istream>
#include <map>
#include <string>
#include "ScreenModel.h"

// The theme of the interface (Data/Ui/theme.ini) : its colours and its panels by name. The only place where they are : the
// screens of the scripts and those drawn in C++ (Theme) use the names. Plain C++ (tests/screen).
namespace Ui {
	class Palette {
	public:
		// Sections [Color] (name = #rrggbb or #rrggbbaa) and [Panel] (name = image of Menu/default_theme, the size of its corners) ; an error when a line is not one
		void read(std::istream& file);
		const Color4& color(const std::string& name) const;
		const std::string& panel(const std::string& name) const;
		// The size of its corners, 0 : it has none of its own
		int corner(const std::string& name) const;
		bool hasColor(const std::string& name) const { return m_colors.count(name) > 0; }

		// A colour asked by a script : its name, its name and an opacity ("ink/90" : percents), or a value (#rrggbb, #rrggbbaa)
		Color4 parse(const std::string& text) const;

	private:
		std::map<std::string, Color4> m_colors;
		std::map<std::string, std::string> m_panels;
		std::map<std::string, int> m_corners;
	};

	// The one of the game, read at its first use (from the game folder)
	const Palette& GamePalette();
}
