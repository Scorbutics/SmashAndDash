#include "Game/__internalConfig/LoggerConfig.h"
#include "WildCreatureMarks.h"
#include <algorithm>
#include <cmath>
#include "Core/Draw/DrawableContainer.h"
#include "Graphic/System/CameraSystem.h"
#include "../../Utils/IDs.h"
#include "../../Gameplay/Control/CharacterMarkComponent.h"
#include "../../Gameplay/World/Sizes.h"

WildCreatureMarks::WildCreatureMarks(ska::EntityManager& entityManager, ska::CameraSystem& camera, const ArrivalSystem* arrivals) :
	System(entityManager),
	m_entities(entityManager),
	m_camera(camera),
	m_arrivals(arrivals),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, WorldOverlayPriority) {
}

void WildCreatureMarks::graphicUpdate(ska::DrawableContainer& drawables) {
	drawables.add(m_layer);
}

void WildCreatureMarks::render(Ui::Canvas& canvas) {
	const auto& camera = m_camera.getDisplay();
	// What is still to be done there : a mark that bobs over the character
	m_time += 16;
	for (const auto entity : m_entities.entities()) {
		if (!m_entities.hasComponent<CharacterMarkComponent>(entity) || !m_entities.hasComponent<ska::GraphicComponent>(entity) || !m_entities.hasComponent<ska::PositionComponent>(entity)
			|| !m_entities.hasComponent<ska::HitboxComponent>(entity)) {
			continue;
		}
		auto& graphic = m_entities.getComponent<ska::GraphicComponent>(entity);
		const auto drawn = graphic.drawnPosition(m_entities.getComponent<ska::PositionComponent>(entity));
		const auto width = graphic.animatedSprites.empty() ? 0 : static_cast<int>(graphic.animatedSprites[0].getWidth());
		const auto origin = graphic.spriteOrigin(std::lround(drawn.x), std::lround(drawn.y), m_entities.getComponent<ska::HitboxComponent>(entity));
		auto style = Ui::TextStyle{};
		style.size = 22;
		style.color = Theme::color("mark.todo");
		style.outline = 2;
		style.outlineColor = Theme::color("ink");
		style.font = 1;
		const auto bob = static_cast<int>(std::lround(3.F * std::sin(static_cast<float>(m_time % 1200) / 1200.F * 6.2832F)));
		canvas.text(m_entities.getComponent<CharacterMarkComponent>(entity).text, style, origin.x - camera.x + width / 2, origin.y - camera.y - 22 + bob, Ui::Align::Center);
	}
	if (m_arrivals != nullptr) {
		// A hideout rustles : bits of leaves and dust jump out of its top, more and more
		constexpr auto blockSize = units::BlockPixels;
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
				auto colour = first ? Theme::color("burst.leaf.1") : Theme::color("burst.leaf.2");
				if (rustle.effect == ArrivalComponent::Effect::Dust) {
					colour = first ? Theme::color("burst.rock.1") : Theme::color("burst.rock.2");
				} else if (rustle.effect == ArrivalComponent::Effect::Splash) {
					colour = first ? Theme::color("burst.water.1") : Theme::color("burst.water.2");
				}
				canvas.fill(colour, ska::Rectangle{ x, y, first ? 4 : 3, 3 });
			}
		}
		// The silk threads of the chromis coming down from the trees
		for (const auto& thread : m_arrivals->threads()) {
			canvas.fill(Theme::color("thread"), ska::Rectangle{ thread.x - camera.x, thread.top - camera.y, 1, thread.bottom - thread.top });
		}
	}
	for (const auto entity : getEntities()) {
		const auto* gridPtr = m_componentPossibleAccessor.get<GridMovementComponent>(entity);
		const auto& wild = m_componentAccessor.get<WildCreatureComponent>(entity);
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
			label.outlineColor = Theme::color("ink");
			label.font = 1;
			auto text = std::string{ "Meneur" };
			switch (wild.grade) {
			case Grade::Alpha: text = "Alpha"; label.color = Theme::color("grade.alpha"); break;
			case Grade::Champion: text = "Champion"; label.color = Theme::color("grade.champion"); break;
			case Grade::Boss: text = "Boss"; label.color = Theme::color("grade.boss"); break;
			default: label.color = Theme::color("grade.leader"); break;
			}
			const auto top = y + height - static_cast<int>(static_cast<float>(height) * graphic.effect.scaleY);
			canvas.text(text, label, x, top - 4, Ui::Align::Center);
		}

		if (gridPtr == nullptr) {
			continue;
		}
		const auto& grid = *gridPtr;
		if (!grid.seeing || grid.seen >= Duration || wild.calm > 0 || wild.attitude == WildCreatureComponent::Attitude::Passive) {
			continue;
		}

		// It pops (big, then normal, a small jump), then fades
		const auto age = grid.seen;
		const auto scale = age < 120 ? 1.8F - 0.8F * static_cast<float>(age) / 120.F : 1.F;
		const auto jump = age < 220 ? static_cast<int>(8.F * std::sin(static_cast<float>(age) / 220.F * 3.1416F)) : 0;
		const auto alpha = age > Duration - 300 ? static_cast<unsigned char>(255 * (Duration - age) / 300) : static_cast<unsigned char>(255);
		const auto aggressive = wild.attitude == WildCreatureComponent::Attitude::Aggressive;
		auto style = Ui::TextStyle{};
		style.size = 22;
		style.color = aggressive ? Theme::color("wild.aggressive") : Theme::color("wild.shy");
		style.outline = 2;
		style.outlineColor = Theme::color("ink");
		style.font = 1;
		style.scale = scale;
		style.alpha = alpha;
		canvas.text(aggressive ? "!" : "?!", style, x, y - 26 - jump, Ui::Align::Center);
	}
}
