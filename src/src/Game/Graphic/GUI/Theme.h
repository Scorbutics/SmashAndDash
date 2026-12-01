#pragma once
#include <string>
#include "Core/Rectangle.h"
#include "Core/Draw/Color.h"

namespace ska {
	class Renderer;
	class Texture;
}

// The theme of the interface (Menu/default_theme, made by tools/tilegen/ui.py) for the screens that draw themselves
// (the battle) : the same panels as the windows, over any rectangle.
namespace Theme {
	// A colour of the theme by its name (Data/Ui/theme.ini), its own opacity or another one (0 to 255)
	ska::Color color(const std::string& name);
	ska::Color color(const std::string& name, unsigned char alpha);

	// An image of Menu/default_theme (cached), ex : "balloon.png"
	const ska::Texture& image(const std::string& name);

	// A panel of the theme by its name (Data/Ui/theme.ini, "paper"), a 9-slice image over a rectangle : its corners ("corner" pixels) as they are, its edges and its centre
	// repeated. "alpha" : its opacity
	void panel(ska::Renderer& renderer, const std::string& name, const ska::Rectangle& box, int corner, unsigned char alpha = 255, const ska::Color* tint = nullptr);

	// A part of an image of the theme (by its name) stretched over a rectangle, tinted
	void stretch(ska::Renderer& renderer, const std::string& name, const ska::Rectangle& part, const ska::Rectangle& box, const ska::Color& tint, unsigned char alpha = 255);
	const ska::Texture& picture(const std::string& name);
}
