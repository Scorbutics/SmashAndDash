#include "Game/__internalConfig/LoggerConfig.h"
#include "RoofIntro.h"
#include "../Gameplay/Fight/BattleRules.h"
#include <algorithm>
#include <cmath>
#include "Base/IO/Assets.h"
#include "Base/IO/Readers/IniReader.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Graphic/System/CameraSystem.h"
#include "../Gameplay/World/WorldState.h"
#include "../Utils/IDs.h"

namespace {
	// Where the colours gather (pixels from the middle of the floor)
	constexpr auto Top = -215.F;
	// The strokes of the rune of the floor (tools/render3d/scenes/tower_roof.js) : their middle, half their length (pixels from the middle)
	constexpr float StrokeX[] = { -43.F, -21.6F, 0.F, 21.6F, 43.F };
	constexpr float StrokeHalf[] = { 40.F, 45.F, 50.F, 45.F, 40.F };
	// The forks (pixels from the middle of the floor) : their tip
	constexpr float ForkX[] = { -174.F, 174.F, -170.F, 170.F };
	constexpr float ForkY[] = { -184.F, -184.F, -8.F, -8.F };

	float Part(const float at, const float from, const float to) {
		const auto u = std::clamp((at - from) / (to - from), 0.F, 1.F);
		return u * u * (3.F - 2.F * u);
	}
}

RoofIntro::RoofIntro(WorldState& worldState) :
	m_worldState(worldState),
	m_layer([this](Ui::Canvas& canvas) { name(canvas); }, GUI_DEFAULT_DISPLAY_PRIORITY + 3) {
}

void RoofIntro::load() const {
	if (!m_loaded) {
		m_spark.load("./Menu/tower_spark.png");
		m_master.load("./Menu/roof_master.png");
		m_shadow.load("./Menu/roof_shadow.png");
		m_loaded = true;
	}
	// The name of its master, as the scripts tell it (none told, a species without its data : no name)
	if (const auto master = m_worldState.roofView().master(); master != m_named) {
		const auto path = "./Data/Monsters/" + std::to_string(master) + ".ini";
		m_name = master > 0 && ska::Assets::exists(path) ? ska::IniReader{ path }.get<std::string>("Description name") : std::string{};
		m_named = master;
	}
}

void RoofIntro::graphicUpdate(ska::DrawableContainer& drawables) {
	if (m_worldState.roofView().intro() > Roof::Intro::Name) {
		drawables.add(m_layer);
	}
}

void RoofIntro::light(ska::Renderer& renderer, const float x, const float y, const float scale, const float alpha) const {
	auto effect = ska::RenderEffect{};
	effect.alpha = static_cast<unsigned char>(std::clamp(alpha, 0.F, 1.F) * 255.F);
	effect.scaleX = effect.scaleY = scale;
	effect.anchorBottom = false;
	renderer.setEffect(&effect);
	renderer.render(m_spark, static_cast<int>(x) - 24, static_cast<int>(y) - 24, nullptr, 0., nullptr);
	renderer.setEffect(nullptr);
}

// The colours of the land : threads that rise from it, around the tower, and gather over it. Those behind the tower, then those before it
void RoofIntro::threads(ska::Renderer& renderer, const float middleX, const float middleY, const bool behind) const {
	using I = Roof::Intro;
	const auto at = m_worldState.roofView().intro();
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto w = static_cast<float>(display.w), h = static_cast<float>(display.h);
	constexpr unsigned char Colours[][3] = { { 232, 88, 70 }, { 246, 172, 60 }, { 120, 190, 88 }, { 66, 164, 206 }, { 158, 112, 200 }, { 244, 222, 110 } };
	const auto up = std::clamp((at - I::Threads) / 1900.F, 0.F, 1.F), gone = Part(at, I::Shadow + 900.F, I::Flash - 300.F);
	if (up <= 0.F || gone >= 1.F) {
		return;
	}
	constexpr auto Threads = 26, Steps = 190;
	const auto topY = middleY + Top;
	for (auto i = 0; i < Threads; i++) {
		const auto a = static_cast<float>(i) * 6.2831853F / Threads + 0.2F * std::sin(static_cast<float>(i) * 5.F);
		const auto far = 0.80F + 0.26F * static_cast<float>((i * 7) % 5) / 4.F;
		const auto& c = Colours[i % 6];
		const auto own = std::clamp(up * 1.5F - 0.5F * static_cast<float>((i * 5) % 8) / 8.F, 0.F, 1.F);
		for (auto n = static_cast<int>(gone * Steps); n < static_cast<int>(own * own * (3.F - 2.F * own) * Steps); n++) {
			const auto u = static_cast<float>(n) / Steps;
			const auto turn = a + 2.0F * u * u;
			const auto r = std::pow(1.F - u, 1.25F) * far;
			if ((std::sin(turn) < -0.05F) != behind && u < 0.8F) {
				continue;
			}
			if (u >= 0.8F && behind) {
				continue;
			}
			const auto wave = 1.F + 0.05F * std::sin(u * 11.F + a * 3.F + at / 300.F);
			const auto x = w / 2.F + (middleX - w / 2.F) * u + std::cos(turn) * w * 0.52F * r * wave;
			const auto y = h * 0.52F + (topY - h * 0.52F) * u * u + std::sin(turn) * h * 0.50F * r * wave;
			// (A brush stroke : it swells, then runs thin)
			const auto thick = std::max(2, static_cast<int>(2.F + 8.F * std::pow(std::sin(std::min(1.F, u * 1.15F + 0.03F) * 3.14159F), 0.8F) * (0.65F + 0.35F * std::sin(static_cast<float>(i) * 3.F + u * 6.F))));
			renderer.drawColorRect(ska::Color(c[0], c[1], c[2], 255), ska::Rectangle{ static_cast<int>(x) - thick / 2, static_cast<int>(y) - thick / 2, thick + 3, thick + 1 });
		}
	}
}

// Under the tower, over the clouds
void RoofIntro::below(ska::Renderer& renderer, const float middleX, const float middleY) const {
	load();
	using I = Roof::Intro;
	const auto at = m_worldState.roofView().intro();
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto w = static_cast<float>(display.w), h = static_cast<float>(display.h);
	// The shadow : it passes over the land, huge, its wings beating slowly, from a corner to the other ; a second time, nearer
	for (auto k = 0; k < 2; k++) {
		const auto from = I::Shadow + 1250.F * static_cast<float>(k);
		const auto u = (at - from) / 1500.F;
		if (u <= 0.F || u >= 1.F) {
			continue;
		}
		const auto beat = static_cast<int>(at / 190.F) % 4;
		const auto clip = ska::Rectangle{ (beat == 3 ? 1 : beat) * 256, 0, 256, 256 };
		auto effect = ska::RenderEffect{};
		effect.alpha = 215;
		effect.scaleX = effect.scaleY = k == 0 ? 2.6F : 3.3F;
		effect.anchorBottom = false;
		renderer.setEffect(&effect);
		// (Up on the left, down on the right : where the land is seen)
		const auto x = w * (k == 0 ? 0.20F + 0.05F * u : 0.81F - 0.05F * u), y = h * (k == 0 ? 1.35F - 1.7F * u : -0.35F + 1.7F * u);
		renderer.render(m_shadow, static_cast<int>(x) - 128, static_cast<int>(y) - 128, &clip, k == 0 ? 8. : 188., nullptr);
		renderer.setEffect(nullptr);
	}
	threads(renderer, middleX, middleY, true);
}

void RoofIntro::floor(ska::Renderer& renderer, const float middleX, const float middleY) const {
	const auto at = m_worldState.roofView().intro();
	using I = Roof::Intro;
	// The strokes of the rune, one by one ; each rings
	for (auto k = 0; k < 5; k++) {
		const auto since = at - I::Strokes - static_cast<float>(k) * I::Stroke;
		if (since <= 0.F) {
			break;
		}
		const auto lit = Part(since, 0.F, 260.F), born = 1.F - Part(since, 200.F, 900.F);
		const auto turn = static_cast<float>(k - 2) * 0.07F;
		for (auto n = -8; n <= 8; n++) {
			const auto u = static_cast<float>(n) / 8.F;
			if (u < 1.F - 2.F * lit) {
				continue;
			}
			light(renderer, middleX + StrokeX[k] - u * StrokeHalf[k] * std::sin(turn), middleY + u * StrokeHalf[k] * std::cos(turn), 0.75F + 0.9F * born, 0.75F + 0.25F * born);
		}
		if (since < 700.F) {
			const auto r = 30.F + since * 0.42F;
			for (auto n = 0; n < 40; n++) {
				const auto a = static_cast<float>(n) * 6.2831853F / 40.F;
				light(renderer, middleX + std::cos(a) * r, middleY + std::sin(a) * r * 0.92F, 0.5F, 0.8F * (1.F - since / 700.F));
			}
		}
		// (A fork each, the last one all of them)
		if (k < 4) {
			light(renderer, middleX + ForkX[k], middleY + ForkY[k], 1.5F + 2.2F * born, 0.95F);
		}
	}
}

void RoofIntro::over(ska::Renderer& renderer, const float middleX, const float middleY) const {
	load();
	const auto at = m_worldState.roofView().intro();
	const auto& display = m_worldState.getCamera().getDisplay();
	const auto w = static_cast<float>(display.w), h = static_cast<float>(display.h);
	using I = Roof::Intro;
	threads(renderer, middleX, middleY, false);
	// What gathers over the tower
	const auto ball = Part(at, I::Threads + 700.F, I::Shadow) * (1.F - Part(at, I::Flash - 120.F, I::Flash));
	if (ball > 0.F) {
		const auto beat = 1.F + 0.08F * std::sin(at / 70.F);
		light(renderer, middleX, middleY + Top, 5.2F * ball * beat, 0.95F);
		light(renderer, middleX, middleY + Top, 2.4F * ball * beat, 1.F);
	}
	// The flash : all white, then its silhouette in front of the light
	if (at > I::Flash) {
		const auto since = at - I::Flash;
		const auto white = 1.F - Part(since, 500.F, 1500.F);
		// (A light, textures only : nothing half transparent is filled)
		light(renderer, w / 2.F, h * 0.42F, 40.F * std::min(1.F, since / 90.F), white);
		light(renderer, middleX, middleY - 200.F, 9.F, 0.85F);
		// In ink, then in its colours
		const auto beat = static_cast<int>(since / 200.F) % 4;
		const auto hover = 8.F * std::sin(since / 420.F);
		const auto lands = Part(since, 60.F, 500.F), shown = Part(since, I::Name - I::Flash + 300.F, I::Name - I::Flash + 1500.F);
		const auto clip = ska::Rectangle{ (beat == 3 ? 1 : beat) * 480, 0, 480, 480 };
		auto effect = ska::RenderEffect{};
		effect.red = static_cast<unsigned char>(12.F + 243.F * shown);
		effect.green = static_cast<unsigned char>(12.F + 243.F * shown);
		effect.blue = static_cast<unsigned char>(28.F + 227.F * shown);
		effect.scaleX = effect.scaleY = 1.22F - 0.22F * lands;
		effect.anchorBottom = false;
		renderer.setEffect(&effect);
		renderer.render(m_master, static_cast<int>(middleX) - 240, static_cast<int>(middleY - 190.F + 30.F * lands + hover) - 240, &clip, 0., nullptr);
		renderer.setEffect(nullptr);
	}
}

void RoofIntro::hovering(ska::Renderer& renderer, const float middleX, const float middleY, const bool shadow) const {
	load();
	const auto& roof = m_worldState.roofView();
	const auto& bolts = roof.bolts();
	const auto t = static_cast<float>(roof.time()) / 1000.F;
	const auto charge = bolts.charge();
	// (It circles ; down, hurt, at each bolt it took)
	const auto x = middleX + 150.F * std::cos(t * 0.7F), y = middleY - 40.F + 70.F * std::sin(t * 0.7F);
	const auto beat = static_cast<int>(roof.time() / (bolts.done() ? 420U : 190U)) % 4;
	auto effect = ska::RenderEffect{};
	effect.anchorBottom = false;
	if (shadow) {
		const auto clip = ska::Rectangle{ (beat == 3 ? 1 : beat) * 256, 0, 256, 256 };
		effect.alpha = 120;
		effect.scaleX = effect.scaleY = 0.75F;
		renderer.setEffect(&effect);
		renderer.render(m_shadow, static_cast<int>(x) - 128, static_cast<int>(y) - 128, &clip, 0., nullptr);
	} else {
		const auto clip = ska::Rectangle{ (beat == 3 ? 1 : beat) * 480, 0, 480, 480 };
		const auto high = 190.F - 30.F * static_cast<float>(bolts.grounded());
		effect.scaleX = effect.scaleY = 0.52F;
		// (It shines more and more as the bolt comes)
		effect.flash = static_cast<unsigned char>(150.F * charge * charge * (0.6F + 0.4F * std::sin(static_cast<float>(roof.time()) / 45.F)));
		renderer.setEffect(&effect);
		renderer.render(m_master, static_cast<int>(x) - 240, static_cast<int>(y - high + 10.F * std::sin(t * 3.F)) - 240, &clip, 0., nullptr);
	}
	renderer.setEffect(nullptr);
	if (!shadow && charge > 0.F) {
		light(renderer, x, y - 190.F + 30.F * static_cast<float>(bolts.grounded()), 1.2F + 3.5F * charge, 0.5F * charge);
	}
}

void RoofIntro::name(Ui::Canvas& canvas) const {
	load();
	using I = Roof::Intro;
	const auto since = m_worldState.roofView().intro() - I::Name;
	const auto leaving = 1.F - Part(since, I::End - I::Name - 350.F, I::End - I::Name);
	const auto screen = m_worldState.getCamera().getScreenSize();
	const auto alpha = static_cast<unsigned char>(255.F * leaving);
	constexpr auto Wide = 620, High = 132;
	const auto x = (screen.x - Wide) / 2, y = screen.y - High - 84;
	// The brush goes, the ink follows ; the letters after it
	const auto painted = Part(since, 0.F, 650.F);
	canvas.stretch("stroke.banner", ska::Rectangle{ x, y, std::max(1, static_cast<int>(Wide * painted)), High }, Theme::color("ink"), alpha);
	auto letters = std::size_t{ 0 };
	for (const auto c : m_name) {
		letters += (static_cast<unsigned char>(c) & 0xC0U) != 0x80U ? 1U : 0U;
	}
	const auto shown = static_cast<std::size_t>(static_cast<float>(letters) * Part(since, 350.F, 1200.F) + 0.01F);
	auto cut = std::size_t{ 0 };
	for (auto n = std::size_t{ 0 }; cut < m_name.size(); cut++) {
		if ((static_cast<unsigned char>(m_name[cut]) & 0xC0U) != 0x80U && n++ == shown) {
			break;
		}
	}
	auto style = Ui::TextStyle{};
	style.font = 1;
	style.size = 64;
	style.color = Theme::color("gold.bright");
	style.alpha = alpha;
	if (cut > 0) {
		// (From the left : the letters already there do not move)
		canvas.text(m_name.substr(0, cut), style, x + 170, y + 20);
	}
	if (since > 1250.F) {
		auto note = Ui::TextStyle{};
		note.font = 2;
		note.size = 22;
		note.color = Theme::color("banner");
		note.alpha = static_cast<unsigned char>(255.F * leaving * Part(since, 1250.F, 1600.F));
		canvas.text(m_worldState.getBattleRules().keptBanner("stormMaster"), note, screen.x / 2, y + 92, Ui::Align::Center);
	}
}
