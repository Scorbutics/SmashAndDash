#include "ScreenPainter.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "../../Utils/IDs.h"
#include "Graphic/SDLSurface.h"
#include "MemoryPictures.h"
#include "Base/IO/Assets.h"

namespace {
	constexpr unsigned int SlideTime = 160;

	ska::Color Colour(const Ui::Color4& color) {
		return ska::Color{ color.r, color.g, color.b, color.a };
	}

	Ui::Color4 Between(const Ui::Color4& from, const Ui::Color4& to, float at) {
		const auto part = [at](unsigned char a, unsigned char b) { return static_cast<unsigned char>(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * at); };
		return Ui::Color4{ part(from.r, to.r), part(from.g, to.g), part(from.b, to.b), part(from.a, to.a) };
	}
}

const ska::Texture* Ui::ScreenPainter::charset(int monster) const {
	auto found = m_charsets.find(monster);
	if (found == m_charsets.end()) {
		const auto path = ska::SpritePath::getInstance().getPath(SPRITEBANK_CHARSET, monster);
		found = m_charsets.emplace(monster, ska::Assets::exists(path) ? std::optional<ska::Texture>{ ska::Texture{ path } } : std::nullopt).first;
	}
	return found->second.has_value() ? &*found->second : nullptr;
}

const ska::Texture* Ui::ScreenPainter::picture(const std::string& file) const {
	auto found = m_pictures.find(file);
	if (found == m_pictures.end() && file.rfind(MemoryPictures::Prefix, 0) == 0) {
		// A picture of the game : the older ones of its kind are forgotten
		const auto kind = MemoryPictures::kindOf(file);
		for (auto it = m_pictures.begin(); it != m_pictures.end();) {
			it = !kind.empty() && MemoryPictures::kindOf(it->first) == kind ? m_pictures.erase(it) : std::next(it);
		}
		auto texture = std::optional<ska::Texture>{};
		if (const auto* image = MemoryPictures::get(file); image != nullptr && image->width > 0) {
			auto surface = ska::SDLSurface{};
			surface.loadFromRgb(image->rgb.data(), image->width, image->height);
			texture.emplace();
			texture->load(file, std::move(surface));
		}
		found = m_pictures.emplace(file, std::move(texture)).first;
	}
	if (found == m_pictures.end()) {
		found = m_pictures.emplace(file, ska::Assets::exists(file) ? std::optional<ska::Texture>{ ska::Texture{ file } } : std::nullopt).first;
	}
	return found->second.has_value() ? &*found->second : nullptr;
}

void Ui::ScreenPainter::sprite(Canvas& canvas, int monster, int x, int y, float scale, unsigned char alpha, unsigned int time) const {
	const auto* texture = charset(monster);
	if (texture == nullptr) {
		return;
	}
	const auto frame = static_cast<int>(texture->getHeight()) / 8;
	if (frame <= 0) {
		return;
	}
	// From the front, its walk
	const auto column = static_cast<int>(time / 260) % 3;
	const auto clip = ska::Rectangle{ column * frame, 2 * frame, frame, frame };
	canvas.image(*texture, x - frame / 2, y - frame, &clip, scale, alpha, true);
}

void Ui::ScreenPainter::sheet(Canvas& canvas, int monster, int x, int y, float scale, unsigned char alpha) const {
	const auto* texture = charset(monster);
	if (texture == nullptr) {
		return;
	}
	const auto frame = static_cast<int>(texture->getHeight()) / 8;
	const auto clip = ska::Rectangle{ frame, 6 * frame, frame, frame };
	canvas.image(*texture, x, y, &clip, scale, alpha);
}

void Ui::ScreenPainter::render(Canvas& canvas, const ScreenModel& screen, unsigned int time, const Tracking& tracked, unsigned char alpha, int dx, int dy) const {
	const auto fade = [alpha](unsigned char a) { return static_cast<unsigned char>(static_cast<int>(a) * alpha / 255); };
	for (const auto& layer : screen.layers()) {
		const auto in = std::min(1.F, static_cast<float>(layer.age) / static_cast<float>(SlideTime));
		for (const auto& node : layer.nodes) {
			auto box = ska::Rectangle{ node.box.x + static_cast<int>(static_cast<float>(node.slideX) * (1.F - in)) + dx,
				node.box.y + static_cast<int>(static_cast<float>(node.slideY) * (1.F - in)) + dy, node.box.w, node.box.h };
			const auto focused = screen.hasFocus(layer, node);
			if ((node.onlyFocused && !focused) || (!node.bindShown.empty() && screen.value(node.bindShown, 0.F) <= 0.F)) {
				continue;
			}
			box.x += node.bindX.empty() ? 0 : static_cast<int>(screen.value(node.bindX, 0.F));
			box.y += node.bindY.empty() ? 0 : static_cast<int>(screen.value(node.bindY, 0.F));
			if (!node.bindWidth.empty()) {
				box.w = static_cast<int>(static_cast<float>(box.w) * screen.value(node.bindWidth, 0.F));
			}
			const auto wave = 0.5F + 0.5F * std::sin(static_cast<float>(time) / 110.F);
			auto paint = focused && node.kind == NodeKind::Text ? node.focusedColor : node.color;
			if (node.pulses) {
				paint = Between(node.color, node.pulseColor, wave);
			}
			if (node.bob && focused) {
				box.x += static_cast<int>(3.F * std::sin(static_cast<float>(time) / 120.F));
			}
			switch (node.kind) {
			case NodeKind::Fill: {
				auto color = Colour(paint);
				color.a = fade(static_cast<unsigned char>(static_cast<float>(color.a) * in));
				canvas.fill(color, box);
				break;
			}
			case NodeKind::Panel:
			case NodeKind::Item: {
				const auto& image = focused && node.kind == NodeKind::Item ? node.focusedImage : node.image;
				if (!image.empty()) {
					const auto tint = Colour(paint);
					canvas.panel(image, box, node.corner, fade(static_cast<unsigned char>(node.alpha)), node.tinted ? &tint : nullptr);
				}
				break;
			}
			case NodeKind::Text: {
				auto style = TextStyle{};
				style.size = static_cast<unsigned int>(node.size);
				style.font = static_cast<unsigned int>(node.font);
				style.color = Colour(paint);
				style.alpha = alpha;
				style.scale = (node.bindScale.empty() ? 1.F : screen.value(node.bindScale, 1.F)) + node.swell * wave;
				style.outline = node.outline;
				auto text = node.bindText.empty() ? node.text : screen.text(node.bindText);
				if (const auto* found = node.track.empty() || !tracked ? nullptr : tracked(node.track); found != nullptr) {
					// Letter by letter (UTF-8 : not in the middle of a letter)
					auto letters = std::min(text.size(), static_cast<std::size_t>(found->age / 20));
					while (letters < text.size() && (static_cast<unsigned char>(text[letters]) & 0xC0) == 0x80) {
						letters++;
					}
					text.resize(letters);
				}
				canvas.text(text, style, box.x, box.y, node.align == "center" ? Align::Center : (node.align == "right" ? Align::Right : Align::Left));
				break;
			}
			case NodeKind::Stretch:
				canvas.stretch(node.image, box, Colour(paint), alpha);
				break;
			case NodeKind::Sprite:
				sprite(canvas, node.monster, box.x, box.y, node.scale, alpha, time);
				break;
			case NodeKind::Sheet:
				sheet(canvas, node.monster, box.x, box.y, node.scale, fade(static_cast<unsigned char>(node.alpha)));
				break;
			case NodeKind::Image:
				// As wide as its box, in its middle
				if (const auto* image = picture(node.file); image != nullptr && image->getWidth() > 0) {
					if (node.part.w > 0) {
						const auto clip = ska::Rectangle{ node.part.x, node.part.y, node.part.w, node.part.h };
						canvas.image(*image, box.x + box.w / 2 - node.part.w / 2, box.y + box.h / 2 - node.part.h / 2, &clip, static_cast<float>(box.w) / static_cast<float>(node.part.w), alpha);
						break;
					}
					const auto scale = static_cast<float>(box.w) / static_cast<float>(image->getWidth());
					canvas.image(*image, box.x + box.w / 2 - static_cast<int>(image->getWidth()) / 2, box.y + box.h / 2 - static_cast<int>(image->getHeight()) / 2, nullptr, scale, alpha);
				}
				break;
			case NodeKind::Bar: {
				auto bar = Bar{};
				bar.ratio = node.ratio;
				bar.trail = node.ratio;
				if (const auto* found = node.track.empty() || !tracked ? nullptr : tracked(node.track); found != nullptr) {
					bar.ratio = found->value;
					bar.trail = found->trail;
				}
				if (!node.bindRatio.empty()) {
					bar.ratio = screen.value(node.bindRatio, 0.F);
					bar.trail = screen.value(node.bindTrail, bar.ratio);
				}
				bar.fromRight = node.fromRight;
				bar.fill = node.health ? Theme::color(bar.ratio > 0.5F ? "hp.paint.high" : (bar.ratio > 0.25F ? "hp.paint.middle" : "hp.paint.low")) : Colour(paint);
				canvas.bar(box, bar, alpha);
				break;
			}
			}
		}
	}
}
