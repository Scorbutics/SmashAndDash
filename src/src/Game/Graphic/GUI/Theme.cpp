#include <algorithm>
#include <map>
#include <vector>
#include "Theme.h"
#include "GUI/GUI.h"
#include "Graphic/Texture.h"
#include "Core/Draw/Renderer.h"
#include "../../Gameplay/Data/Palette.h"

ska::Color Theme::color(const std::string& name) {
	const auto& found = Ui::GamePalette().color(name);
	return ska::Color{ found.r, found.g, found.b, found.a };
}

ska::Color Theme::color(const std::string& name, unsigned char alpha) {
	auto found = color(name);
	found.a = alpha;
	return found;
}

const ska::Texture& Theme::image(const std::string& name) {
	static auto images = std::map<std::string, ska::Texture>{};
	auto found = images.find(name);
	if (found == images.end()) {
		found = images.emplace(name, ska::Texture{ ska::GUI::MENU_DEFAULT_THEME_PATH + name }).first;
	}
	return found->second;
}

namespace {
	struct Span {
		int source;
		int destination;
		int length;
	};

	// The pieces of one axis : the first corner, the middle repeated, the last corner
	std::vector<Span> Spans(int from, int length, int corner, int sourceLength) {
		auto spans = std::vector<Span>{};
		const auto to = from + length;
		const auto middle = sourceLength - 2 * corner;
		spans.push_back(Span{ 0, from, corner });
		for (auto position = from + corner; middle > 0 && position < to - corner; position += middle) {
			spans.push_back(Span{ corner, position, std::min(middle, to - corner - position) });
		}
		spans.push_back(Span{ sourceLength - corner, to - corner, corner });
		return spans;
	}
}

void Theme::panel(ska::Renderer& renderer, const std::string& name, const ska::Rectangle& box, int corner, unsigned char alpha, const ska::Color* tint) {
	if (box.w <= 0 || box.h <= 0) {
		return;
	}
	const auto& texture = image(Ui::GamePalette().panel(name));
	const auto width = static_cast<int>(texture.getWidth());
	const auto height = static_cast<int>(texture.getHeight());
	const auto own = Ui::GamePalette().corner(name);
	const auto c = std::max(1, std::min({ own > 0 ? own : corner, box.w / 2, box.h / 2, width / 2, height / 2 }));
	auto effect = ska::RenderEffect{};
	effect.alpha = alpha;
	if (tint != nullptr) {
		effect.red = tint->r;
		effect.green = tint->g;
		effect.blue = tint->b;
		effect.alpha = static_cast<unsigned char>(alpha * tint->a / 255);
	}
	renderer.setEffect(&effect);
	for (const auto& row : Spans(box.y, box.h, c, height)) {
		for (const auto& column : Spans(box.x, box.w, c, width)) {
			if (row.length > 0 && column.length > 0) {
				const auto clip = ska::Rectangle{ column.source, row.source, column.length, row.length };
				renderer.render(texture, column.destination, row.destination, &clip);
			}
		}
	}
	renderer.setEffect(nullptr);
}

const ska::Texture& Theme::picture(const std::string& name) {
	return image(Ui::GamePalette().panel(name));
}

void Theme::stretch(ska::Renderer& renderer, const std::string& name, const ska::Rectangle& part, const ska::Rectangle& box, const ska::Color& tint, unsigned char alpha) {
	if (box.w <= 0 || box.h <= 0 || part.w <= 0 || part.h <= 0) {
		return;
	}
	auto effect = ska::RenderEffect{};
	effect.red = tint.r;
	effect.green = tint.g;
	effect.blue = tint.b;
	effect.alpha = static_cast<unsigned char>(alpha * tint.a / 255);
	effect.scaleX = static_cast<float>(box.w) / static_cast<float>(part.w);
	effect.scaleY = static_cast<float>(box.h) / static_cast<float>(part.h);
	effect.anchorBottom = false;
	renderer.setEffect(&effect);
	// (Scaled around its middle)
	renderer.render(picture(name), box.x + box.w / 2 - part.w / 2, box.y + box.h / 2 - part.h / 2, &part);
	renderer.setEffect(nullptr);
}
