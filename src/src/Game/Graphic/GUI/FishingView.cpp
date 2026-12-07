#include "Game/__internalConfig/LoggerConfig.h"
#include "FishingView.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include "Base/IO/Assets.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/Utils/SkaConstants.h"
#include "Core/Utils/SpritePath.h"
#include "Graphic/GraphicComponent.h"
#include "Graphic/System/CameraSystem.h"
#include "Graphic/System/CharsetRows.h"
#include "../../Gameplay/Control/GridMovementComponent.h"
#include "../../Gameplay/World/Angler.h"
#include "../../Gameplay/World/Sizes.h"
#include "../../Utils/IDs.h"

namespace {
	constexpr auto Frame = 72;
	constexpr auto BobberSize = 24;

	ska::Color Faded(ska::Color colour, float alpha) {
		colour.a = static_cast<unsigned char>(std::clamp(alpha, 0.F, 1.F) * static_cast<float>(colour.a));
		return colour;
	}

	// A ring on the water : a flat ellipse
	void Ring(const ska::Renderer& renderer, const ska::Color& colour, float x, float y, float radius) {
		constexpr auto Segments = 24;
		auto last = ska::Point<int>{ static_cast<int>(std::lround(x + radius)), static_cast<int>(std::lround(y)) };
		for (auto k = 1; k <= Segments; k++) {
			const auto a = static_cast<float>(k) / Segments * 6.2832F;
			const auto next = ska::Point<int>{ static_cast<int>(std::lround(x + radius * std::cos(a))), static_cast<int>(std::lround(y + radius * 0.42F * std::sin(a))) };
			renderer.drawColorLine(colour, last, next);
			last = next;
		}
	}
}

FishingView::FishingView(ska::EntityManager& entities, ska::CameraSystem& camera, const Angler& angler) :
	m_entities(entities),
	m_camera(camera),
	m_angler(angler),
	m_layer([this](Ui::Canvas& canvas) { render(canvas); }, WalkDustPriority),
	m_markLayer([this](Ui::Canvas& canvas) { renderMark(canvas); }, WorldOverlayPriority) {
	if (ska::Assets::exists("./Sprites/Fishing/bobber.png")) {
		m_bobber.load("./Sprites/Fishing/bobber.png");
	}
	m_tips.assign(8, std::vector<ska::Point<int>>(6, ska::Point<int>{ Frame / 2, Frame / 3 }));
	if (const auto text = ska::Assets::read("./Sprites/Fishing/tips.txt")) {
		auto lines = std::istringstream{ *text };
		auto line = std::string{};
		while (std::getline(lines, line)) {
			auto in = std::istringstream{ line };
			auto row = 0, column = 0, x = 0, y = 0;
			if (line.empty() || line[0] == '#' || !(in >> row >> column >> x >> y) || row < 0 || row >= 8 || column < 0 || column >= 6) {
				continue;
			}
			m_tips[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)] = { x, y };
		}
	}
}

void FishingView::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_angler.fishing()) {
		drawables.add(m_layer);
		drawables.add(m_markLayer);
	}
}

const ska::Texture& FishingView::monster(const int species) {
	auto found = m_monsters.find(species);
	if (found == m_monsters.end()) {
		found = m_monsters.emplace(species, ska::Texture{ ska::SpritePath::getInstance().getPath(SPRITEBANK_CHARSET, species) }).first;
	}
	return found->second;
}

void FishingView::render(Ui::Canvas& canvas) {
	const auto& line = m_angler.line();
	const auto trainer = m_angler.trainer();
	if (!line.has_value() || !trainer.has_value() || !m_entities.hasComponent<ska::GraphicComponent>(*trainer) || !m_entities.hasComponent<ska::HitboxComponent>(*trainer)) {
		return;
	}
	const auto& renderer = canvas.renderer();
	const auto& camera = m_camera.getDisplay();
	constexpr auto block = units::BlockLength;
	auto& graphic = m_entities.getComponent<ska::GraphicComponent>(*trainer);
	const auto drawn = graphic.drawnPosition(m_entities.getComponent<ska::PositionComponent>(*trainer));
	const auto origin = graphic.spriteOrigin(std::lround(drawn.x), std::lround(drawn.y), m_entities.getComponent<ska::HitboxComponent>(*trainer));
	const auto facing = m_entities.hasComponent<GridMovementComponent>(*trainer) ? m_entities.getComponent<GridMovementComponent>(*trainer).facing % 4 : 0;
	const auto row = std::max(0, ska::CharsetRow(facing));
	const auto& tipInFrame = m_tips[static_cast<std::size_t>(row)][static_cast<std::size_t>(line->pose())];
	const auto tipX = static_cast<float>(origin.x - camera.x + tipInFrame.x);
	const auto tipY = static_cast<float>(origin.y - camera.y + tipInFrame.y) - drawn.z;
	m_head = { origin.x - camera.x + Frame / 2, origin.y - camera.y - static_cast<int>(std::lround(drawn.z)) };
	// The middle of the block of water
	const auto waterX = (static_cast<float>(m_angler.block().x) + 0.5F) * block - static_cast<float>(camera.x);
	const auto waterY = (static_cast<float>(m_angler.block().y) + 0.5F) * block - static_cast<float>(camera.y);

	// The rings and the drops on the water, at the float
	for (const auto& splash : line->splashes()) {
		const auto age = static_cast<float>(line->time() - splash.at);
		for (const auto delay : { 0.F, 170.F }) {
			const auto t = (age - delay) / static_cast<float>(fishing::RingLife - 170);
			if (t < 0.F || t > 1.F) {
				continue;
			}
			const auto radius = 5.F + t * (10.F + 18.F * splash.strength);
			Ring(renderer, Faded(Theme::color("fishing.ring"), (1.F - t) * (0.45F + 0.55F * splash.strength)), waterX, waterY + 3.F, radius);
		}
		if (splash.drops && age < 520.F) {
			const auto bits = 4 + static_cast<int>(6.F * splash.strength);
			for (auto i = 0; i < bits; i++) {
				const auto phase = age / 520.F;
				const auto side = (i % 2 == 0 ? -1.F : 1.F) * (3.F + static_cast<float>((i * 5) % 11)) * splash.strength;
				const auto x = waterX + side * phase * 1.6F;
				const auto y = waterY - (14.F + 10.F * splash.strength) * 4.F * phase * (1.F - phase) - static_cast<float>(i % 3) * 2.F * phase;
				canvas.fill(i % 3 == 0 ? Theme::color("burst.water.1") : Theme::color("burst.water.2"),
					ska::Rectangle{ static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)), i % 3 == 0 ? 3 : 2, i % 3 == 0 ? 3 : 2 });
			}
		}
	}

	// The float : from under the tip of the rod (hanging) to the water, in an arc ; on the water, bobbing, pulled under
	const auto hangX = tipX;
	const auto hangY = tipY + 9.F;
	const auto p = line->flight();
	auto floatX = hangX + (waterX - hangX) * p;
	auto floatY = hangY + (waterY - hangY) * p - line->height() * block;
	const auto onWater = p >= 1.F;
	if (onWater) {
		floatY = waterY + line->dip() * 9.F;
	}

	// The Pokemon out of the water : the line goes to it
	const auto leap = line->leap();
	auto endX = floatX, endY = floatY - 3.F;
	if (leap >= 0.F && line->plan().species > 0) {
		const auto& sheet = monster(line->plan().species);
		// Facing the trainer, turning as it flies ; its feet (the row 64 of its frames) from the water up and back
		const auto toward = ska::CharsetRow((facing + 2) % 4);
		const auto feetY = waterY + 12.F - line->leapHeight() * block;
		const auto left = static_cast<int>(std::lround(waterX)) - Frame / 2;
		const auto top = static_cast<int>(std::lround(feetY)) - 64;
		// (Its part under the water not drawn)
		const auto shown = std::clamp(static_cast<int>(std::lround(waterY + 6.F)) - top, 0, Frame);
		if (shown > 0 && sheet.getWidth() > 0) {
			const auto clip = ska::Rectangle{ Frame, std::max(0, toward) * Frame, Frame, shown };
			const auto turn = static_cast<double>((leap - 0.5F) * (facing == 3 ? -50.F : 50.F));
			const auto centre = ska::Point<int>{ Frame / 2, 40 };
			renderer.render(sheet, left, top, &clip, facing == 0 || facing == 2 ? 0. : turn, &centre);
		}
		endX = waterX;
		endY = feetY - 34.F;
	} else if (!(line->phase() == fishing::Phase::Leap)) {
		if (m_bobber.getWidth() > 0) {
			const auto left = static_cast<int>(std::lround(floatX)) - BobberSize / 2;
			const auto top = static_cast<int>(std::lround(floatY)) - BobberSize / 2 - 2;
			// On the water : its lower part under it (cut at the waterline, lower as it is pulled under)
			const auto shown = onWater ? std::clamp(static_cast<int>(std::lround(waterY + 2.F)) - top, 0, BobberSize) : BobberSize;
			if (shown > 0) {
				const auto clip = ska::Rectangle{ 0, 0, BobberSize, shown };
				canvas.image(m_bobber, left, top, &clip);
			}
		}
	}

	// The line : from the tip to the float, sagging when slack (a curve of a few strokes), pale over the water
	const auto dx = endX - tipX, dy = endY - tipY;
	const auto length = std::sqrt(dx * dx + dy * dy);
	const auto sag = (1.F - line->tension()) * (6.F + length * 0.22F);
	const auto midX = (tipX + endX) / 2.F, midY = (tipY + endY) / 2.F + sag;
	const auto colour = Theme::color("fishing.line");
	constexpr auto Strokes = 14;
	auto last = ska::Point<int>{ static_cast<int>(std::lround(tipX)), static_cast<int>(std::lround(tipY)) };
	for (auto k = 1; k <= Strokes; k++) {
		const auto t = static_cast<float>(k) / Strokes;
		const auto x = (1 - t) * (1 - t) * tipX + 2 * (1 - t) * t * midX + t * t * endX;
		const auto y = (1 - t) * (1 - t) * tipY + 2 * (1 - t) * t * midY + t * t * endY;
		const auto next = ska::Point<int>{ static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)) };
		renderer.drawColorLine(colour, last, next);
		renderer.drawColorLine(Faded(colour, 0.35F), ska::Point<int>{ last.x + 1, last.y }, ska::Point<int>{ next.x + 1, next.y });
		last = next;
	}
}

void FishingView::renderMark(Ui::Canvas& canvas) {
	const auto& line = m_angler.line();
	if (!line.has_value() || line->mark() < 0) {
		return;
	}
	// It pops (big, then normal, a small jump)
	const auto age = line->mark();
	auto style = Ui::TextStyle{};
	style.size = 26;
	style.color = Theme::color("fishing.bite");
	style.outline = 2;
	style.outlineColor = Theme::color("ink");
	style.font = 1;
	style.scale = age < 120 ? 1.9F - 0.9F * static_cast<float>(age) / 120.F : 1.F;
	const auto jump = age < 220 ? static_cast<int>(9.F * std::sin(static_cast<float>(age) / 220.F * 3.1416F)) : 0;
	canvas.text("!", style, m_head.x, m_head.y - 22 - jump, Ui::Align::Center);
}
