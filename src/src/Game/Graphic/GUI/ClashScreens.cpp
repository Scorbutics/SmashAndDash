#include "Game/__internalConfig/LoggerConfig.h"
#include "ClashArena.h"
#include "ClashArt.h"
#include "Draw.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <unordered_set>
#include <SDL3/SDL.h>
#include "Core/Draw/Renderer.h"
#include "Core/ECS/EntityManager.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "Graphic/GraphicComponent.h"
#include "Graphic/SDLSurface.h"
#include "Graphic/System/CameraSystem.h"
#include "World/TileWorld.h"
#include "World/Tileset.h"
#include "../../Gameplay/Fight/BattleComponent.h"
#include "../../Gameplay/Mobs/Grade.h"
#include "../../Gameplay/Fight/BattleEffects.h"
#include "BattleAuras.h"
#include "../../Gameplay/Fight/FighterComponent.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/Fight/BattleRules.h"
#include "../../Gameplay/World/Generation/Png.h"

// The screens of a clash : the impact, the map that breaks, "VS", the rounds, the K.O. (ClashArena)
using namespace clash;

void ClashArena::renderImpact(Ui::Canvas& canvas) const {
	const auto& turn = m_stage.turn;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto total = static_cast<float>(turn.total);
	const auto zoom = turn.step == Step::Zoom ? static_cast<float>(turn.time) / static_cast<float>(BattleTurn::ZoomDuration) : 0.F;
	const auto focus = toScreen(turn.center);
	const auto frame = static_cast<int>(m_time / 45);

	// The vignette closes, black bars (the zoom)
	const auto vignette = Clamp01(total / 300.F);
	for (auto i = 0; i < 12; i++) {
		const auto band = w * 0.014F;
		const auto inset = static_cast<int>(static_cast<float>(i) * band);
		const auto color = Sumi((16.F + 10.F * zoom) * vignette);
		const auto thick = static_cast<int>(band) + 1;
		canvas.fill(color, ska::Rectangle{ 0, inset, screen.x, thick });
		canvas.fill(color, ska::Rectangle{ 0, screen.y - inset - thick, screen.x, thick });
		canvas.fill(color, ska::Rectangle{ inset, 0, thick, screen.y });
		canvas.fill(color, ska::Rectangle{ screen.x - inset - thick, 0, thick, screen.y });
	}

	// The focus lines of the mangas, on the point of the clash
	const auto linesAlpha = 170.F * Clamp01(total / 60.F);
	for (auto i = 0; i < 80; i++) {
		const auto angle = static_cast<float>(i) * 2.F * Pi / 80.F + Hash(i, 3) * 0.06F;
		const auto inner = (0.30F + 0.16F * Hash(i, frame)) * w * 0.5F * (1.F - 0.35F * zoom);
		const auto dx = std::cos(angle);
		const auto dy = std::sin(angle);
		Line(canvas, Paper(linesAlpha * (0.5F + 0.5F * Hash(i, frame, 1))), focus.x + dx * inner, focus.y + dy * inner, focus.x + dx * w * 1.5F, focus.y + dy * w * 1.5F, 1 + static_cast<int>(Hash(i, 9) * 3.F));
	}

	// The energies of the two chromis meet : bolts, a shock wave, sparks
	if (total < 520.F) {
		const auto reach = EaseOut(total / 120.F) * w * 0.22F;
		const auto fade = 255.F * (1.F - Clamp01((total - 300.F) / 220.F));
		for (auto i = 0; i < 8; i++) {
			const auto angle = static_cast<float>(i) * 2.F * Pi / 8.F + Hash(i, frame / 2) * 0.5F;
			const auto glow = i % 2 == 0 ? Jade() : Seal();
			Bolt(canvas, focus.x, focus.y, focus.x + std::cos(angle) * reach, focus.y + std::sin(angle) * reach, 18.F, i * 31 + frame, glow, fade);
		}
	}
	if (total < 600.F) {
		const auto radius = total * 1.5F;
		const auto alpha = 230.F * (1.F - total / 600.F);
		for (auto i = 0; i < 72; i++) {
			const auto angle = static_cast<float>(i) * 2.F * Pi / 72.F;
			canvas.fill(Paper(alpha), ska::Rectangle{ static_cast<int>(focus.x + std::cos(angle) * radius) - 3, static_cast<int>(focus.y + std::sin(angle) * radius * 0.8F) - 3, 6, 6 });
		}
	}
	if (total < 800.F) {
		for (auto i = 0; i < 40; i++) {
			const auto angle = Hash(i, 11) * 2.F * Pi;
			const auto speed = 0.45F + Hash(i, 12) * 0.9F;
			const auto x = focus.x + std::cos(angle) * speed * total;
			const auto y = focus.y + std::sin(angle) * speed * total + 0.0011F * total * total;
			const auto size = static_cast<int>(8.F * (1.F - total / 800.F)) + 1;
			const auto color = i % 3 == 0 ? Paper() : Ochre();
			canvas.fill(color, ska::Rectangle{ static_cast<int>(x), static_cast<int>(y), size, size });
		}
	}

	// A heartbeat (the zoom), black bars
	if (turn.step == Step::Zoom) {
		const auto beat = [&](float at) { const auto d = static_cast<float>(turn.time) - at; return d >= 0.F && d < 160.F ? 1.F - d / 160.F : 0.F; };
		const auto pulse = std::max(beat(0.F), beat(280.F));
		canvas.fill(Seal(70.F * pulse), ska::Rectangle{ 0, 0, screen.x, screen.y });
	}
	const auto bars = static_cast<int>(EaseOut((total - 250.F) / 350.F) * h * 0.09F);
	canvas.fill(Sumi(), ska::Rectangle{ 0, 0, screen.x, bars });
	canvas.fill(Sumi(), ska::Rectangle{ 0, screen.y - bars, screen.x, bars });

	// "CLASH !" stamped, then it goes up
	if (total >= 60.F) {
		const auto stamp = 1.F + 2.6F * (1.F - EaseOut((total - 60.F) / 150.F));
		const auto y = h * 0.2F - EaseIn(zoom) * h * 0.3F;
		const auto alpha = 255.F * Clamp01((total - 60.F) / 60.F) * (1.F - Clamp01((zoom - 0.6F) / 0.4F));
		const auto wiggle = total < 400.F ? std::sin(total * 0.08F) * 6.F * (1.F - total / 400.F) : 0.F;
		Shout(canvas, m_worldState.getBattleRules().clashWord("clash"), 72, Seal(), Paper(), w / 2.F + wiggle, y, stamp, alpha);
	}

	// The flash of the impact
	canvas.fill(Rgba(255, 255, 255, 255.F * (1.F - Clamp01(total / 130.F))), ska::Rectangle{ 0, 0, screen.x, screen.y });
}

void ClashArena::renderShatter(Ui::Canvas& canvas) const {
	const auto& turn = m_stage.turn;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto t = static_cast<float>(turn.time);
	auto& renderer = canvas.renderer();
	const auto blockSize = static_cast<float>(m_worldState.getWorld().getBlockSize());
	const auto zoom = m_camera.getZoom();
	const auto size = blockSize * zoom;
	const auto night = [h](float y) {
		const auto u = Clamp01(y / h);
		return Rgba(static_cast<int>(Lerp(27.F, 82.F, u)), static_cast<int>(Lerp(23.F, 66.F, u)), static_cast<int>(Lerp(18.F, 48.F, u)));
	};

	// The blocks break away from the middle outwards : the night behind them
	struct Flying { const Cell* cell; float x; float y; float progress; };
	auto flying = std::vector<Flying>{};
	for (const auto& c : m_cells) {
		const auto at = toScreen(ska::Point<float>{ static_cast<float>(c.x) * blockSize, static_cast<float>(c.y) * blockSize });
		if (at.x + size < 0.F || at.y + size < 0.F || at.x > w || at.y > h) {
			continue;
		}
		const auto dx = static_cast<float>(c.x - m_clashX);
		const auto dy = static_cast<float>(c.y - m_clashY);
		const auto departure = std::sqrt(dx * dx + dy * dy) / ShatterRadius * 560.F + Hash(c.x, c.y) * 90.F;
		if (t < departure) {
			continue;
		}
		for (auto y = 0; y < static_cast<int>(size) + 1; y += 4) {
			canvas.fill(night(at.y + static_cast<float>(y)), ska::Rectangle{ static_cast<int>(at.x), static_cast<int>(at.y) + y, static_cast<int>(size) + 1, 4 });
		}
		const auto progress = (t - departure) / 520.F;
		if (progress < 1.F) {
			flying.push_back(Flying{ &c, at.x + size / 2.F, at.y + size / 2.F, progress });
		}
	}
	// Everything else goes dark too
	const auto dark = Clamp01((t - 520.F) / 300.F);
	if (dark > 0.F) {
		for (auto y = 0; y < screen.y; y += 6) {
			auto color = night(static_cast<float>(y));
			color.a = Byte(255.F * dark);
			canvas.fill(color, ska::Rectangle{ 0, y, screen.x, 6 });
		}
	}
	for (const auto& f : flying) {
		const auto seed = Hash(f.cell->x, f.cell->y, 5);
		const auto spin = (seed - 0.5F) * 2.F;
		const auto p = f.progress;
		const auto x = f.x + spin * 90.F * p;
		const auto y = f.y - 110.F * p + 900.F * p * p;
		const auto scale = 1.F - 0.4F * p;
		const auto alpha = Byte(255.F * (1.F - p * p));
		const auto flash = Byte(p < 0.12F ? 200.F * (1.F - p / 0.12F) : 0.F);
		for (const auto& clip : f.cell->clips) {
			if (clip.has_value()) {
				tile(renderer, f.cell->sheet, *clip, x, y, size * scale, size * scale, static_cast<double>(spin * 320.F * p), alpha, 255, flash);
			}
		}
		// Dust
		if (p < 0.5F) {
			for (auto i = 0; i < 3; i++) {
				const auto dx = (Hash(f.cell->x, f.cell->y, 20 + i) - 0.5F) * size;
				canvas.fill(Rgba(210, 190, 160, 200.F * (1.F - p * 2.F)), ska::Rectangle{ static_cast<int>(f.x + dx), static_cast<int>(f.y + size * 0.4F + p * 40.F), 5, 5 });
			}
		}
	}

	// The two chromis stay, lit (as the map draws them)
	for (const auto entity : { turn.player, turn.opponent }) {
		if (!m_entities.hasComponent<ska::GraphicComponent>(entity) || !m_entities.hasComponent<ska::PositionComponent>(entity) || !m_entities.hasComponent<ska::HitboxComponent>(entity)) {
			continue;
		}
		auto& graphic = m_entities.getComponent<ska::GraphicComponent>(entity);
		if (graphic.animatedSprites.empty()) {
			continue;
		}
		const auto& hitbox = m_entities.getComponent<ska::HitboxComponent>(entity);
		const auto drawn = graphic.drawnPosition(m_entities.getComponent<ska::PositionComponent>(entity));
		const auto origin = graphic.spriteOrigin(std::lround(drawn.x), std::lround(drawn.y), hitbox);
		const auto& sprite = graphic.animatedSprites[0];
		const auto sw = static_cast<float>(sprite.getWidth());
		const auto sh = static_cast<float>(sprite.getHeight());
		const auto top = toScreen(ska::Point<float>{ static_cast<float>(origin.x), static_cast<float>(origin.y) - static_cast<float>(drawn.z) });
		const auto feetX = top.x + sw * zoom / 2.F;
		const auto feetY = top.y + sh * zoom;
		const auto glow = entity == turn.player ? Jade(90.F) : Seal(90.F);
		Ellipse(canvas, feetX, feetY - 4.F, sw * zoom * 0.45F, sw * zoom * 0.14F, glow);
		auto effect = ska::RenderEffect{};
		effect.scaleX = zoom;
		effect.scaleY = zoom;
		effect.anchorBottom = true;
		effect.flash = Byte(60.F + 50.F * std::sin(static_cast<float>(m_time) / 70.F));
		renderer.setEffect(&effect);
		sprite.render(renderer, static_cast<int>(feetX - sw / 2.F), static_cast<int>(feetY - sh), nullptr, 0., nullptr);
		renderer.setEffect(nullptr);
	}

	// The black bars stay
	const auto bars = static_cast<int>(h * 0.09F);
	canvas.fill(Sumi(), ska::Rectangle{ 0, 0, screen.x, bars });
	canvas.fill(Sumi(), ska::Rectangle{ 0, screen.y - bars, screen.x, bars });
	// The light grows before the screen "VS"
	canvas.fill(Rgba(255, 255, 255, 255.F * EaseIn((t - 700.F) / 200.F)), ska::Rectangle{ 0, 0, screen.x, screen.y });
}

void ClashArena::renderVersus(Ui::Canvas& canvas) const {
	const auto& turn = m_stage.turn;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto t = static_cast<float>(turn.time);
	auto& renderer = canvas.renderer();
	const auto offset = shake();
	const auto ox = static_cast<float>(offset.x);
	const auto oy = static_cast<float>(offset.y);

	canvas.fill(Paper(), ska::Rectangle{ 0, 0, screen.x, screen.y });
	// The two sides slide in, a wash of colour each, split by a diagonal
	const auto slide = 1.F - EaseOut(t / 260.F);
	for (auto y = 0; y < screen.y; y += 4) {
		const auto u = static_cast<float>(y) / h;
		const auto split = Lerp(w * 0.60F, w * 0.40F, u) + ox;
		const auto left = -slide * w;
		const auto right = slide * w;
		canvas.fill(Jade(80.F + 90.F * u), ska::Rectangle{ static_cast<int>(left), y, static_cast<int>(split - left), 4 });
		canvas.fill(Seal(80.F + 90.F * u), ska::Rectangle{ static_cast<int>(split + right), y, static_cast<int>(w - split + 4.F), 4 });
	}
	// Dry strokes of the brush in each side
	for (auto i = 0; i < 16; i++) {
		const auto y = Hash(i, 40) * h;
		const auto speed = 1.2F + Hash(i, 41) * 1.6F;
		const auto run = std::fmod(static_cast<float>(m_time) * speed + Hash(i, 42) * w, w + 300.F) - 150.F;
		const auto length = 80.F + Hash(i, 43) * 160.F;
		const auto x = y > h * 0.5F ? run : w - run - length;
		Line(canvas, Sumi(34.F), x, y, x + length, y, 2);
	}
	// The stroke of ink between the two sides, drawn from the top : thick in its middle, ragged
	if (t > 200.F) {
		const auto drawn = EaseOut((t - 200.F) / 220.F) * (h + 20.F);
		for (auto y = -10.F; y < drawn - 10.F; y += 3.F) {
			const auto u = Clamp01((y + 10.F) / (h + 20.F));
			const auto x = Lerp(w * 0.60F, w * 0.40F, u) + ox + (Hash(static_cast<int>(y), 44) - 0.5F) * 7.F;
			const auto half = 5.F + 14.F * std::sin(u * Pi) + 4.F * Hash(static_cast<int>(y / 9.F), 45);
			canvas.fill(Sumi(235.F), ska::Rectangle{ static_cast<int>(x - half), static_cast<int>(y), static_cast<int>(2.F * half), 3 });
		}
	}

	// The two chromis, big, their silhouettes then a flash (each faces the other)
	const auto entrance = [&](float delay) { return EaseOutBack((t - delay) / 320.F); };
	const auto reveal = [&](float at) {
		if (t < at) { return std::pair<unsigned char, unsigned char>{ 0, 0 }; }
		return std::pair<unsigned char, unsigned char>{ 255, Byte(255.F * (1.F - (t - at) / 160.F)) };
	};
	const auto scale = h / 95.F;
	const auto bob = std::sin(static_cast<float>(m_time) / 240.F) * 4.F;
	const auto column = static_cast<int>(m_time / 180) % 3;
	{
		const auto [shade, flash] = reveal(440.F);
		const auto x = w * 0.24F - (1.F - entrance(80.F)) * w * 0.6F + ox;
		creature(renderer, monster(turn.player), 1, column, x, h * 0.84F + bob + oy, scale, 255, flash, 0, shade);
	}
	{
		const auto [shade, flash] = reveal(520.F);
		const auto x = w * 0.76F + (1.F - entrance(160.F)) * w * 0.6F + ox;
		creature(renderer, monster(turn.opponent), 3, column, x, h * 0.84F - bob + oy, scale, 255, flash, 0, shade);
	}

	// Their names
	const auto level = [this](ska::EntityId entity) { return m_entities.hasComponent<BattleComponent>(entity) ? m_entities.getComponent<BattleComponent>(entity).level : 1; };
	const auto names = EaseOut((t - 300.F) / 300.F);
	canvas.text(Upper(turn.creature), Style(54, Sumi(), 4, Paper(), 1.F, 255.F * names), static_cast<int>(w * 0.05F - (1.F - names) * 300.F), static_cast<int>(h * 0.04F), Ui::Align::Left);
	canvas.text(m_worldState.getBattleRules().clashWord("level", level(turn.player)), Style(26, Sumi(), 3, Paper(), 1.F, 255.F * names), static_cast<int>(w * 0.05F - (1.F - names) * 300.F), static_cast<int>(h * 0.04F) + 64, Ui::Align::Left);
	canvas.text(Upper(turn.opponentName), Style(54, Sumi(), 4, Paper(), 1.F, 255.F * names), static_cast<int>(w * 0.95F + (1.F - names) * 300.F), static_cast<int>(h * 0.80F), Ui::Align::Right);
	canvas.text(m_worldState.getBattleRules().clashWord("level", level(turn.opponent)), Style(26, Sumi(), 3, Paper(), 1.F, 255.F * names), static_cast<int>(w * 0.95F + (1.F - names) * 300.F), static_cast<int>(h * 0.80F) - 34, Ui::Align::Right);
	// A wild chromis of a grade (Mobs/Grade.h) : its grade over its level, in gold
	const auto grade = m_entities.hasComponent<BattleComponent>(turn.opponent) ? static_cast<Grade>(m_entities.getComponent<BattleComponent>(turn.opponent).grade) : Grade::Ordinary;
	const auto gradeLabel = Upper(m_worldState.getBattleRules().gradeName(GradeName(grade)));
	if (!gradeLabel.empty()) {
		canvas.text(gradeLabel, Style(grade == Grade::Boss ? 40 : 30, Seal(), 4, Paper(), 1.F, 255.F * names), static_cast<int>(w * 0.95F + (1.F - names) * 300.F), static_cast<int>(h * 0.80F) - (grade == Grade::Boss ? 84 : 72), Ui::Align::Right);
	}

	// "VS" lands
	if (t >= 380.F) {
		const auto stamp = 1.F + 4.F * (1.F - EaseOutBack((t - 380.F) / 200.F));
		const auto pulse = 1.F + 0.05F * std::sin(static_cast<float>(m_time) / 90.F);
		Shout(canvas, m_worldState.getBattleRules().clashWord("versus"), 96, Seal(), Paper(), w / 2.F + ox, h * 0.45F + oy, 1.6F * stamp * pulse, 255.F);
	}
	// The flash out
	canvas.fill(Rgba(255, 255, 255, 255.F * EaseIn((t - 1250.F) / 250.F)), ska::Rectangle{ 0, 0, screen.x, screen.y });
}

void ClashArena::renderRound(Ui::Canvas& canvas) const {
	const auto& turn = m_stage.turn;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto t = static_cast<float>(turn.time);
	const auto fightAt = static_cast<float>(BattleTurn::FightAt);
	const auto out = 1.F - Clamp01((t - 1200.F) / 200.F);
	// A strip of parchment unrolls across the screen
	const auto band = EaseOut(t / 200.F);
	const auto y = h * 0.42F;
	Slanted(canvas, -w + band * w - 40.F, y - 62.F, w + 80.F, 124.F, 30.F, Paper(235.F * out));
	canvas.fill(Sumi(255.F * out), ska::Rectangle{ static_cast<int>(w - band * w), static_cast<int>(y) - 68, screen.x, 6 });
	canvas.fill(Sumi(255.F * out), ska::Rectangle{ static_cast<int>(-w + band * w), static_cast<int>(y) + 62, screen.x, 6 });
	if (t < fightAt) {
		const auto stamp = 1.F + 2.2F * (1.F - EaseOutBack((t - 80.F) / 220.F));
		const auto alpha = 255.F * Clamp01((t - 80.F) / 80.F) * (1.F - Clamp01((t - fightAt + 80.F) / 80.F));
		const auto last = turn.round == turn.rounds && turn.rounds > 1;
		Shout(canvas, last ? m_worldState.getBattleRules().clashWord("lastRound") : m_worldState.getBattleRules().clashWord("round", turn.round), 72, Sumi(), Paper(), w / 2.F, y, stamp, alpha);
	} else {
		const auto since = t - fightAt;
		const auto stamp = 1.1F + 2.6F * (1.F - EaseOutBack(since / 180.F)) + 0.06F * std::sin(since / 50.F);
		Shout(canvas, m_worldState.getBattleRules().clashWord("fight"), 88, Seal(), Paper(), w / 2.F, y, stamp, 255.F * out);
		canvas.fill(Paper(200.F * (1.F - Clamp01(since / 140.F))), ska::Rectangle{ 0, 0, screen.x, screen.y });
	}
}

void ClashArena::renderKnockOut(Ui::Canvas& canvas) const {
	const auto& turn = m_stage.turn;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto t = static_cast<float>(turn.time);
	// Red and white flashes
	if (t < 480.F) {
		const auto red = (turn.time / 80) % 2 == 0;
		canvas.fill(red ? Seal(170.F * (1.F - t / 480.F)) : Paper(170.F * (1.F - t / 480.F)), ska::Rectangle{ 0, 0, screen.x, screen.y });
	}
	// Black bars
	const auto bars = static_cast<int>(EaseOut(t / 300.F) * h * 0.1F);
	canvas.fill(Sumi(), ska::Rectangle{ 0, 0, screen.x, bars });
	canvas.fill(Sumi(), ska::Rectangle{ 0, screen.y - bars, screen.x, bars });
	const auto stamp = 1.4F + 3.F * (1.F - EaseOut(t / 160.F));
	const auto alpha = 255.F * (1.F - Clamp01((t - 1600.F) / 400.F));
	Shout(canvas, m_worldState.getBattleRules().clashWord("ko"), 110, Seal(), Paper(), w / 2.F, h * 0.4F, stamp, alpha);
	const auto line = Clamp01((t - 500.F) / 250.F);
	canvas.text(Upper(turn.knockOutLine), Style(32, Paper(), 3, Sumi(), 1.F, 255.F * line * alpha / 255.F), static_cast<int>(w / 2.F), static_cast<int>(h * 0.4F) + 84, Ui::Align::Center);
}
