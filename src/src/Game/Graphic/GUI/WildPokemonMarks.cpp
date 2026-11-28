#include "Game/__internalConfig/LoggerConfig.h"
#include "WildPokemonMarks.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Utils/IDs.h"

WildPokemonMarks::WildPokemonMarks(ska::EntityManager& entityManager, ska::CameraSystem& camera, const ArrivalSystem* arrivals) :
	System(entityManager),
	m_camera(camera),
	m_arrivals(arrivals),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, WorldOverlayPriority) {
}

void WildPokemonMarks::graphicUpdate(ska::DrawableContainer& drawables) {
	drawables.add(m_layer);
}

void WildPokemonMarks::render(Ui::Canvas& canvas) {
	const auto& camera = m_camera.getDisplay();
	if (m_arrivals != nullptr) {
		// A hideout rustles : bits of leaves and dust jump out of its top, more and more
		constexpr auto blockSize = 48;
		for (const auto& rustle : m_arrivals->rustles()) {
			const auto x0 = rustle.block.x * blockSize - camera.x;
			const auto y0 = rustle.block.y * blockSize - camera.y;
			const auto bits = 2 + static_cast<int>(rustle.age / 150);
			for (auto i = 0; i < bits; i++) {
				const auto phase = static_cast<float>((rustle.age + static_cast<unsigned int>(i) * 97u) % 420u) / 420.F;
				const auto side = (i % 2 == 0 ? -1.F : 1.F) * (6.F + static_cast<float>((i * 7) % 13));
				const auto x = x0 + blockSize / 2 + static_cast<int>(side * phase);
				const auto y = y0 + 10 - static_cast<int>(22.F * 4.F * phase * (1.F - phase));
				// Leaves and dust (a bush, a bin, tall grass, a tree) ; dust and pebbles (a rock) ; drops and foam (the water)
				const auto first = i % 3 != 0;
				auto colour = first ? ska::Color{ 70, 150, 60, 255 } : ska::Color{ 200, 190, 160, 255 };
				if (rustle.effect == ArrivalComponent::Effect::Dust) {
					colour = first ? ska::Color{ 150, 140, 130, 255 } : ska::Color{ 205, 195, 175, 255 };
				} else if (rustle.effect == ArrivalComponent::Effect::Splash) {
					colour = first ? ska::Color{ 120, 190, 245, 255 } : ska::Color{ 240, 250, 255, 255 };
				}
				canvas.fill(colour, ska::Rectangle{ x, y, first ? 4 : 3, 3 });
			}
		}
		// The silk threads of the Pokemon coming down from the trees
		for (const auto& thread : m_arrivals->threads()) {
			canvas.fill(ska::Color{ 235, 235, 225, 220 }, ska::Rectangle{ thread.x - camera.x, thread.top - camera.y, 1, thread.bottom - thread.top });
		}
	}
	for (const auto entity : getEntities()) {
		const auto* gridPtr = m_componentPossibleAccessor.get<GridMovementComponent>(entity);
		const auto& wild = m_componentAccessor.get<WildPokemonComponent>(entity);
		// Over its sprite, as the GraphicSystem draws it
		auto& graphic = m_componentAccessor.get<ska::GraphicComponent>(entity);
		const auto& hc = m_componentAccessor.get<ska::HitboxComponent>(entity);
		const auto drawn = graphic.drawnPosition(m_componentAccessor.get<ska::PositionComponent>(entity));
		const auto width = graphic.animatedSprites.empty() ? 0 : static_cast<int>(graphic.animatedSprites[0].getWidth());
		const auto height = graphic.animatedSprites.empty() ? 0 : static_cast<int>(graphic.animatedSprites[0].getHeight());
		const auto origin = graphic.spriteOrigin(std::lround(drawn.x), std::lround(drawn.y), hc);
		const auto x = origin.x - camera.x + width / 2;
		const auto y = origin.y - camera.y - static_cast<int>(std::lround(drawn.z));

		// Its grade : its name over it, in its colour (bigger, it stands higher : Mobs/Grade.h)
		if (wild.grade != Grade::Ordinary) {
			auto label = Ui::TextStyle{};
			label.size = wild.grade >= Grade::Champion ? 15 : 13;
			label.outline = 2;
			auto text = std::string{ "Meneur" };
			switch (wild.grade) {
			case Grade::Alpha: text = "Alpha"; label.color = ska::Color{ 255, 170, 60, 255 }; break;
			case Grade::Champion: text = "Champion"; label.color = ska::Color{ 200, 130, 255, 255 }; break;
			case Grade::Boss: text = "BOSS"; label.color = ska::Color{ 255, 70, 70, 255 }; break;
			default: label.color = ska::Color{ 240, 230, 160, 255 }; break;
			}
			const auto top = y + height - static_cast<int>(static_cast<float>(height) * graphic.effect.scaleY);
			canvas.text(text, label, x, top - 4, Ui::Align::Center);
		}

		if (gridPtr == nullptr) {
			continue;
		}
		const auto& grid = *gridPtr;
		if (!grid.seeing || grid.seen >= Duration || wild.calm > 0 || wild.attitude == WildPokemonComponent::Attitude::Passive) {
			continue;
		}

		// It pops (big, then normal, a small jump), then fades
		const auto age = grid.seen;
		const auto scale = age < 120 ? 1.8F - 0.8F * static_cast<float>(age) / 120.F : 1.F;
		const auto jump = age < 220 ? static_cast<int>(8.F * std::sin(static_cast<float>(age) / 220.F * 3.1416F)) : 0;
		const auto alpha = age > Duration - 300 ? static_cast<unsigned char>(255 * (Duration - age) / 300) : static_cast<unsigned char>(255);
		const auto aggressive = wild.attitude == WildPokemonComponent::Attitude::Aggressive;
		auto style = Ui::TextStyle{};
		style.size = 22;
		style.color = aggressive ? ska::Color{ 255, 80, 60, 255 } : ska::Color{ 120, 200, 255, 255 };
		style.outline = 2;
		style.scale = scale;
		style.alpha = alpha;
		canvas.text(aggressive ? "!" : "?!", style, x, y - 26 - jump, Ui::Align::Center);
	}
}
