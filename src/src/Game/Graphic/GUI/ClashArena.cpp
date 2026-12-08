#include "Game/__internalConfig/LoggerConfig.h"
#include "ClashArena.h"
#include "../../Gameplay/Capture/CaptureStyle.h"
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

using namespace clash;

ClashArena::ClashArena(ska::EntityManager& em, const BattleStage& stage, ska::CameraSystem& camera, WorldState& worldState,
	std::function<const ska::Texture&(int)> skillSprite, const ska::Texture& impact) :
	m_entities(em),
	m_stage(stage),
	m_camera(camera),
	m_worldState(worldState),
	m_skillSprite(std::move(skillSprite)),
	m_impact(impact) {
}

ska::Point<int> ClashArena::screenSize() const {
	return m_camera.getScreenSize();
}

ska::Point<float> ClashArena::toScreen(ska::Point<float> world) const {
	const auto& display = m_camera.getDisplay();
	const auto zoom = m_camera.getZoom();
	return ska::Point<float>{ (world.x - static_cast<float>(display.x)) * zoom, (world.y - static_cast<float>(display.y)) * zoom };
}

ska::Point<int> ClashArena::shake() const {
	const auto& turn = m_stage.turn;
	auto amplitude = 0.F;
	const auto t = static_cast<float>(turn.time);
	const auto decay = [](float since, float duration, float strength) { return since >= 0.F && since < duration ? strength * (1.F - since / duration) : 0.F; };
	switch (turn.step) {
	case Step::Versus:
		amplitude = decay(t - 560.F, 320.F, 14.F);
		break;
	case Step::Rebuild:
		amplitude = std::max(decay(t - 700.F, 220.F, 9.F), decay(t - 860.F, 220.F, 7.F));
		break;
	case Step::Round:
		amplitude = decay(t - static_cast<float>(BattleTurn::FightAt), 320.F, 12.F);
		break;
	case Step::Acting:
		if (turn.hit && turn.damage > 0) {
			amplitude = decay(static_cast<float>(turn.hitAge), 380.F, 16.F);
		}
		break;
	case Step::KnockOut:
		amplitude = decay(t, 600.F, 22.F);
		break;
	default:
		break;
	}
	const auto time = static_cast<float>(m_time);
	return ska::Point<int>{ static_cast<int>(std::sin(time * 0.11F) * amplitude), static_cast<int>(std::cos(time * 0.137F) * amplitude * 0.7F) };
}

const ska::Texture& ClashArena::charset(int id) const {
	auto found = m_charsets.find(id);
	if (found == m_charsets.end()) {
		found = m_charsets.emplace(id, ska::Texture{ ska::SpritePath::getInstance().getPath(SPRITEBANK_CHARSET, id) }).first;
	}
	return found->second;
}

int ClashArena::monster(ska::EntityId entity) const {
	return m_entities.hasComponent<BattleComponent>(entity) ? m_entities.getComponent<BattleComponent>(entity).monster : 0;
}

void ClashArena::creature(ska::Renderer& renderer, int id, int row, int column, float x, float y, float scale, unsigned char alpha, unsigned char flash, int sink, unsigned char shade, ska::Color tint) const {
	const auto& texture = charset(id);
	const auto frame = static_cast<int>(texture.getHeight()) / 8;
	if (frame <= 0 || alpha == 0) {
		return;
	}
	auto clip = ska::Rectangle{ column * frame, row * frame, frame, std::max(1, frame - sink) };
	auto effect = ska::RenderEffect{};
	effect.scaleX = scale;
	effect.scaleY = scale;
	effect.anchorBottom = true;
	effect.alpha = alpha;
	effect.flash = flash;
	effect.red = static_cast<unsigned char>(shade * tint.r / 255);
	effect.green = static_cast<unsigned char>(shade * tint.g / 255);
	effect.blue = static_cast<unsigned char>(shade * tint.b / 255);
	renderer.setEffect(&effect);
	renderer.render(texture, static_cast<int>(x) - frame / 2, static_cast<int>(y) - clip.h, &clip, 0., nullptr);
	renderer.setEffect(nullptr);
}

ClashArena::Fighter ClashArena::fighter(ska::EntityId entity) const {
	const auto screen = screenSize();
	const auto h = static_cast<float>(screen.y);
	const auto v = view();
	auto result = Fighter{};
	result.entity = entity;
	if (entity == m_stage.turn.player) {
		// From behind, close
		result.feet = project(v, 0.F, 0.F, 0.F);
		result.scale = h / 140.F;
		result.row = 0;
		result.forward = 0.F;
	} else {
		// In front, farther
		result.feet = project(v, v.opponentForward, v.opponentLateral, 0.F);
		result.scale = h / 215.F;
		result.row = 2;
		result.forward = v.opponentForward;
	}
	return result;
}
void ClashArena::render(ska::Renderer& renderer) const {
	const auto& turn = m_stage.turn;
	if (!turn.active()) {
		return;
	}
	capture();
	const auto screen = screenSize();
	layout(screen.x, screen.y);
	auto canvas = Ui::Canvas{ renderer };
	const auto t = static_cast<float>(turn.time);
	const auto all = ska::Rectangle{ 0, 0, screen.x, screen.y };

	switch (turn.step) {
	case Step::Impact:
	case Step::Zoom:
		renderImpact(canvas);
		break;
	case Step::Shatter:
		renderShatter(canvas);
		break;
	case Step::Versus:
		renderVersus(canvas);
		break;
	case Step::Rebuild:
		renderScene(canvas, t, -1.F);
		// The flash of the end of the screen "VS"
		canvas.fill(Rgba(255, 255, 255, 255.F * (1.F - Clamp01(t / 260.F))), all);
		break;
	case Step::Round:
		renderScene(canvas, 1e6F, -1.F);
		renderRound(canvas);
		break;
	case Step::Menu:
		renderScene(canvas, 1e6F, -1.F);
		break;
	case Step::Acting:
	case Step::RoundEnd:
		renderScene(canvas, 1e6F, -1.F);
		break;
	case Step::KnockOut:
		renderScene(canvas, 1e6F, -1.F);
		renderKnockOut(canvas);
		break;
	case Step::Return:
		renderScene(canvas, 1e6F, t);
		canvas.fill(Rgba(255, 255, 255, 230.F * (1.F - Clamp01(t / 160.F))), all);
		break;
	}
}

void ClashArena::renderFighter(Ui::Canvas& canvas, const Fighter& f, float build, float scatter, ska::Point<int> offset) const {
	const auto& turn = m_stage.turn;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto isPlayer = f.entity == turn.player;
	// Its entrance : the chromis of the player slides in, the opponent drops
	const auto entrance = Clamp01((build - (isPlayer ? 880.F : 960.F)) / 260.F);
	if (entrance <= 0.F) {
		return;
	}
	auto x = f.feet.x + static_cast<float>(offset.x);
	auto y = f.feet.y + static_cast<float>(offset.y);
	if (isPlayer) {
		x -= (1.F - EaseOut(entrance)) * w * 0.6F;
	} else {
		y -= (1.F - Bounce(entrance)) * h * 0.5F;
	}
	auto alpha = 255.F * Clamp01(entrance * 3.F);
	if (scatter >= 0.F) {
		alpha *= 1.F - Clamp01(scatter / 260.F);
	}
	auto flash = 0.F;
	auto column = static_cast<int>((m_time + (isPlayer ? 0U : 90U)) / 210) % 3;
	auto bob = std::sin(static_cast<float>(m_time) / 260.F + (isPlayer ? 0.F : 1.7F)) * f.scale * 1.2F;
	auto sink = 0;
	auto shade = 255.F;

	// Its skill : the wind up, the charge (a contact) or a short step (a projectile), back
	const auto t = static_cast<float>(turn.time);
	const auto other = fighter(isPlayer ? turn.opponent : turn.player);
	const auto toward = ska::Point<float>{ other.feet.x - f.feet.x, other.feet.y - f.feet.y };
	if (turn.step == Step::Acting && turn.attacker == f.entity) {
		auto move = 0.F;
		const auto reach = turn.contact ? 0.72F : 0.1F;
		if (t < 420.F) {
			move = -0.06F * EaseOut(t / 420.F);
			flash = 90.F + 70.F * std::sin(t / 35.F);
			bob = 0.F;
		} else if (t < static_cast<float>(BattleTurn::HitDelay)) {
			move = Lerp(-0.06F, reach, EaseIn((t - 420.F) / 280.F));
			column = static_cast<int>(m_time / 55) % 3;
		} else if (t < 1050.F) {
			move = reach * (1.F - EaseOut((t - static_cast<float>(BattleTurn::HitDelay)) / 350.F));
		}
		x += toward.x * move;
		y += toward.y * move;
	}
	// Hit : a white flash, it is pushed back, it blinks
	if (turn.step == Step::Acting && turn.target == f.entity && turn.hit && turn.damage > 0 && turn.hitAge < 520) {
		const auto age = static_cast<float>(turn.hitAge);
		const auto length = std::max(1.F, std::sqrt(toward.x * toward.x + toward.y * toward.y));
		// (Its status hurting it : no push)
		const auto push = turn.tick ? 0.F : 30.F * f.scale / 3.F * (1.F - EaseOut(age / 520.F));
		x -= toward.x / length * push;
		y -= toward.y / length * push * 0.5F;
		flash = age < 100.F ? 255.F : 0.F;
		if (age < 460.F && (turn.hitAge / 60) % 2 == 1) {
			alpha *= 0.35F;
		}
	}
	// K.O. : it sinks, grey
	if (turn.knockedOut == f.entity && (turn.step == Step::KnockOut || turn.step == Step::Return)) {
		const auto since = turn.step == Step::KnockOut ? t : static_cast<float>(BattleTurn::KnockOutDuration);
		sink = static_cast<int>(std::min(72.F, since / 14.F));
		shade = 120.F;
		bob = 0.F;
		column = 0;
		if (since > 1300.F) {
			alpha *= 1.F - Clamp01((since - 1300.F) / 500.F);
		}
	}
	// In a capture item : it turns to light and shrinks into it, it stays in it, it comes out if it breaks free ; captured : gone
	if (m_entities.hasComponent<FighterComponent>(f.entity) && m_entities.getComponent<FighterComponent>(f.entity).captured && turn.step != Step::Acting) {
		return;
	}
	auto shrink = 1.F;
	if (turn.step == Step::Acting && turn.vessel && turn.target == f.entity) {
		const auto flight = static_cast<float>(BattleTurn::VesselFlight);
		const auto into = static_cast<float>(BattleTurn::VesselIn);
		const auto end = static_cast<float>(turn.vesselEnd());
		if (t >= flight && t < into) {
			const auto p = (t - flight) / (into - flight);
			flash = 255.F;
			shrink = 1.F - EaseIn(p);
			y -= p * f.scale * 14.F;
		} else if (t >= into && (turn.caught || t < end)) {
			return;
		} else if (t >= end) {
			// Out again
			flash = 255.F * (1.F - Clamp01((t - end) / 300.F));
			shrink = EaseOutBack((t - end) / 300.F);
		}
	}
	// Its shadow
	Ellipse(canvas, x, f.feet.y + static_cast<float>(offset.y) - f.scale * 2.F, f.scale * 15.F * shrink, f.scale * 4.F * shrink, Rgba(0, 0, 0, 0.35F * alpha));
	if (shrink <= 0.01F) {
		return;
	}
	// A statistic just changed : it pulses red (up) or blue (down)
	const auto* state = m_entities.hasComponent<FighterComponent>(f.entity) ? &m_entities.getComponent<FighterComponent>(f.entity) : nullptr;
	auto tint = ska::Color{ 255, 255, 255, 255 };
	if (state != nullptr && state->statChange > 0) {
		const auto pulse = 0.5F + 0.5F * std::sin(static_cast<float>(state->statChange) / 70.F);
		const auto strength = Clamp01(static_cast<float>(state->statChange) / 300.F) * (0.45F + 0.35F * pulse);
		tint = state->statChangeUp ? Rgba(255, static_cast<int>(255.F * (1.F - strength)), static_cast<int>(255.F * (1.F - strength)))
			: Rgba(static_cast<int>(255.F * (1.F - strength)), static_cast<int>(255.F * (1.F - strength * 0.4F)), 255);
	}
	creature(canvas.renderer(), monster(f.entity), f.row, column, x, y + bob, f.scale * shrink, Byte(alpha), Byte(flash), sink, Byte(shade), tint);
	// Its status (its animation), the arrows of a change of its statistics (as on the map : BattleAuras)
	if (state != nullptr && sink == 0 && shrink > 0.9F && alpha > 128.F) {
		// The feet in its frame (Sprites/Charsets : 64 of 72 pixels), its body
		const auto feet = ska::Point<float>{ x, y + bob - 8.F * f.scale * shrink };
		const auto body = 32.F * f.scale * shrink;
		if (state->status != FighterStatus::None) {
			BattleAuras::status(canvas, state->status, feet, body, m_time, static_cast<float>(state->statusBurst) / static_cast<float>(FighterComponent::StatusBurstDuration));
		}
		if (state->statChange > 0) {
			BattleAuras::statChange(canvas, state->statChangeUp, feet, body, 1.F - static_cast<float>(state->statChange) / static_cast<float>(FighterComponent::StatChangeDuration));
		}
	}
}

void ClashArena::renderProjectile(Ui::Canvas& canvas, ska::Point<int> offset) const {
	const auto& turn = m_stage.turn;
	if (turn.step != Step::Acting || turn.attacker == 0 || turn.contact || turn.skillSprite < 0 || turn.target == 0) {
		return;
	}
	const auto t = static_cast<float>(turn.time);
	constexpr auto From = 450.F;
	const auto to = static_cast<float>(BattleTurn::HitDelay);
	if (t < From || t >= to) {
		return;
	}
	const auto a = fighter(turn.attacker);
	const auto b = fighter(turn.target);
	const auto& texture = m_skillSprite(turn.skillSprite);
	const auto frameW = static_cast<int>(texture.getWidth()) / 2;
	const auto frameH = static_cast<int>(texture.getHeight()) / 2;
	if (frameW <= 0 || frameH <= 0) {
		return;
	}
	auto& renderer = canvas.renderer();
	// A trail of ghosts behind it
	for (auto ghost = 4; ghost >= 0; ghost--) {
		const auto p = EaseIn((t - From - static_cast<float>(ghost) * 22.F) / (to - From));
		if (p <= 0.F) {
			continue;
		}
		const auto x = Lerp(a.feet.x, b.feet.x, p) + static_cast<float>(offset.x);
		const auto y = Lerp(a.feet.y - 14.F * a.scale, b.feet.y - 14.F * b.scale, p) - std::sin(p * Pi) * 40.F + static_cast<float>(offset.y);
		const auto scale = Lerp(a.scale, b.scale, p) * 0.9F;
		const auto frame = static_cast<int>(m_time / 70) % 4;
		const auto clip = ska::Rectangle{ (frame % 2) * frameW, (frame / 2) * frameH, frameW, frameH };
		auto effect = ska::RenderEffect{};
		effect.scaleX = scale;
		effect.scaleY = scale;
		effect.anchorBottom = false;
		effect.alpha = Byte(255.F * (ghost == 0 ? 1.F : 0.5F / static_cast<float>(ghost)));
		effect.flash = Byte(ghost == 0 ? 0.F : 150.F);
		renderer.setEffect(&effect);
		renderer.render(texture, static_cast<int>(x) - frameW / 2, static_cast<int>(y) - frameH / 2, &clip, static_cast<double>(m_time % 360), nullptr);
		renderer.setEffect(nullptr);
	}
}

void ClashArena::renderHit(Ui::Canvas& canvas, ska::Point<int> offset) const {
	const auto& turn = m_stage.turn;
	if (turn.step != Step::Acting || !turn.hit || turn.target == 0 || turn.item >= 0) {
		return;
	}
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto age = static_cast<float>(turn.hitAge);
	const auto target = fighter(turn.target);
	const auto cx = target.feet.x + static_cast<float>(offset.x);
	const auto cy = target.feet.y - 16.F * target.scale + static_cast<float>(offset.y);
	auto& renderer = canvas.renderer();
	// Its status hurts it : its animation (BattleAuras, stronger now) and the damage only
	if (turn.tick) {
		if (age < 1000.F && turn.damage > 0) {
			const auto pop = 1.F + 0.6F * (1.F - EaseOut(age / 140.F));
			const auto alpha = 255.F * (1.F - Clamp01((age - 650.F) / 350.F));
			Shout(canvas, "-" + std::to_string(turn.damage), 40, Rgba(140, 70, 160), Paper(), cx + 40.F, cy - 40.F * target.scale / 3.F - age * 0.06F, pop, alpha);
		}
		return;
	}
	if (turn.damage <= 0) {
		// A skill without damage : rings around the one it changes
		const auto who = fighter(turn.damage == 0 && turn.target != 0 ? turn.attacker : turn.target);
		for (auto ring = 0; ring < 3; ring++) {
			const auto r = (age - static_cast<float>(ring) * 120.F) * 0.25F;
			if (r <= 0.F || age > 900.F) {
				continue;
			}
			for (auto i = 0; i < 40; i++) {
				const auto angle = static_cast<float>(i) * 2.F * Pi / 40.F;
				canvas.fill(Rgba(180, 230, 255, 200.F * (1.F - age / 900.F)), ska::Rectangle{ static_cast<int>(who.feet.x + std::cos(angle) * r * who.scale / 2.F), static_cast<int>(who.feet.y - 14.F * who.scale + std::sin(angle) * r * who.scale / 4.F), 5, 5 });
			}
		}
		return;
	}
	// The sprite of a contact skill on it, the impact, the sparks, a shock ring
	if (turn.contact && turn.skillSprite >= 0 && age < 360.F) {
		const auto& texture = m_skillSprite(turn.skillSprite);
		const auto frameW = static_cast<int>(texture.getWidth()) / 2;
		const auto frameH = static_cast<int>(texture.getHeight()) / 2;
		if (frameW > 0 && frameH > 0) {
			const auto frame = std::min(3, static_cast<int>(age / 90.F));
			const auto clip = ska::Rectangle{ (frame % 2) * frameW, (frame / 2) * frameH, frameW, frameH };
			auto effect = ska::RenderEffect{};
			effect.scaleX = target.scale * 1.4F;
			effect.scaleY = target.scale * 1.4F;
			effect.anchorBottom = false;
			effect.alpha = Byte(255.F * (1.F - age / 360.F));
			renderer.setEffect(&effect);
			renderer.render(texture, static_cast<int>(cx) - frameW / 2, static_cast<int>(cy) - frameH / 2, &clip, 0., nullptr);
			renderer.setEffect(nullptr);
		}
	}
	if (age < 320.F) {
		auto effect = ska::RenderEffect{};
		const auto scale = target.scale * (0.9F + age / 260.F);
		effect.scaleX = scale;
		effect.scaleY = scale;
		effect.anchorBottom = false;
		effect.alpha = Byte(255.F * (1.F - age / 320.F));
		renderer.setEffect(&effect);
		renderer.render(m_impact, static_cast<int>(cx) - static_cast<int>(m_impact.getWidth()) / 2, static_cast<int>(cy) - static_cast<int>(m_impact.getHeight()) / 2, nullptr, static_cast<double>(turn.attacker * 47 % 360), nullptr);
		renderer.setEffect(nullptr);
	}
	if (age < 650.F) {
		for (auto i = 0; i < 22; i++) {
			const auto angle = Hash(i, static_cast<int>(turn.target), 80) * 2.F * Pi;
			const auto speed = (0.3F + Hash(i, 81) * 0.7F) * target.scale / 3.F;
			const auto x = cx + std::cos(angle) * speed * age;
			const auto y = cy + std::sin(angle) * speed * age + 0.0012F * age * age;
			const auto size = static_cast<int>(9.F * (1.F - age / 650.F)) + 1;
			canvas.fill(i % 3 == 0 ? Rgba(255, 255, 255) : Rgba(255, 210, 60), ska::Rectangle{ static_cast<int>(x), static_cast<int>(y), size, size });
		}
		const auto radius = age * 0.5F * target.scale / 3.F;
		for (auto i = 0; i < 48; i++) {
			const auto angle = static_cast<float>(i) * 2.F * Pi / 48.F;
			canvas.fill(Rgba(255, 250, 220, 220.F * (1.F - age / 650.F)), ska::Rectangle{ static_cast<int>(cx + std::cos(angle) * radius), static_cast<int>(cy + std::sin(angle) * radius * 0.6F), 4, 4 });
		}
	}
	// The damage pops, rises
	if (age < 1000.F) {
		const auto pop = 1.F + 0.9F * (1.F - EaseOut(age / 140.F));
		const auto alpha = 255.F * (1.F - Clamp01((age - 650.F) / 350.F));
		Shout(canvas, "-" + std::to_string(turn.damage), 46, Seal(), Paper(), cx + 40.F, cy - 40.F * target.scale / 3.F - age * 0.06F, pop, alpha);
	}
	// The hits in a row of the chromis of the player
	if (turn.combo >= 2 && turn.attacker == turn.player && age < 1100.F) {
		const auto pop = 1.F + 1.2F * (1.F - EaseOutBack(age / 220.F));
		const auto alpha = 255.F * (1.F - Clamp01((age - 850.F) / 250.F));
		Shout(canvas, m_worldState.getBattleRules().clashWord("hits", turn.combo), 44, Ochre(), Sumi(), w * 0.14F, h * 0.36F, pop, alpha);
		canvas.text(m_worldState.getBattleRules().clashWord("combo"), Style(20, Paper(), 2, Sumi(), 1.F, alpha), static_cast<int>(w * 0.14F), static_cast<int>(h * 0.36F) + 26, Ui::Align::Center);
	}
	// The screen flashes
	canvas.fill(Rgba(255, 255, 255, 170.F * (1.F - Clamp01(age / 90.F))), ska::Rectangle{ 0, 0, screen.x, screen.y });
}

void ClashArena::renderScene(Ui::Canvas& canvas, float build, float scatter) const {
	const auto& turn = m_stage.turn;
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto offset = shake();
	const auto v = view();
	// The night under it while it is built, the world again when it breaks
	const auto shown = scatter < 0.F ? 1.F : 1.F - Clamp01((scatter - 260.F) / 600.F);
	canvas.fill(Sumi(255.F * shown), ska::Rectangle{ 0, 0, screen.x, screen.y });
	renderSky(canvas, Clamp01(build / 260.F) * shown, offset);
	// Under the ground, its rows across the whole screen (beyond the blocks : the horizon), then its tiles
	auto& renderer = canvas.renderer();
	for (const auto& row : m_rows) {
		const auto p = Clamp01((build - row.delay) / 300.F);
		const auto alpha = p * shown;
		if (alpha <= 0.F) {
			continue;
		}
		const auto far = row.forward >= static_cast<float>(FarRow) ? v.horizon : project(v, row.forward + 0.5F, 0.F, 0.F).y;
		const auto near = project(v, row.forward - 0.5F, 0.F, 0.F).y;
		tile(renderer, row.sheet, row.clip, w / 2.F + static_cast<float>(offset.x), (far + near) / 2.F + static_cast<float>(offset.y), w + 80.F, near - far + 1.F, 0., Byte(255.F * alpha), row.shade);
	}
	renderPieces(canvas, m_ground, build, scatter, offset, -1e9F, 1e9F);
	// The haze of the horizon
	const auto haze = Clamp01(build / 500.F) * shown;
	for (auto i = 0; i < 14; i++) {
		const auto y = static_cast<int>(v.horizon) + offset.y + i * static_cast<int>(h * 0.01F);
		canvas.fill(Wash(turn.backdrop.skyHorizon, 0.55F * (1.F - static_cast<float>(i) / 14.F) * haze), ska::Rectangle{ 0, y, screen.x, static_cast<int>(h * 0.01F) + 1 });
	}
	const auto player = fighter(turn.player);
	const auto opponent = fighter(turn.opponent);
	const auto platformAlpha = scatter < 0.F ? 1.F : 1.F - Clamp01(scatter / 400.F);
	const auto ox = static_cast<float>(offset.x);
	const auto oy = static_cast<float>(offset.y);
	// The objects in front of the camera first (the two chromis are never hidden : the fight is seen), the chromis, then the
	// objects beside the camera
	renderPieces(canvas, m_standing, build, scatter, offset, 0.F, 1e9F);
	renderPlatform(canvas, ska::Point<float>{ opponent.feet.x + ox, opponent.feet.y + oy }, opponent.scale * 34.F, opponent.scale * 8.F, Clamp01((build - 720.F) / 140.F), platformAlpha);
	renderFighter(canvas, opponent, build, scatter, offset);
	renderPlatform(canvas, ska::Point<float>{ player.feet.x + ox, player.feet.y + oy }, player.scale * 34.F, player.scale * 8.F, Clamp01((build - 560.F) / 140.F), platformAlpha);
	renderFighter(canvas, player, build, scatter, offset);
	renderPieces(canvas, m_standing, build, scatter, offset, -1e9F, 0.F);
	renderProjectile(canvas, offset);
	renderHit(canvas, offset);
	renderItem(canvas, offset);
}

void ClashArena::renderItem(Ui::Canvas& canvas, ska::Point<int> offset) const {
	const auto& turn = m_stage.turn;
	if (turn.step != Step::Acting || turn.item < 0) {
		return;
	}
	const auto screen = screenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto t = static_cast<float>(turn.time);
	const auto ox = static_cast<float>(offset.x);
	const auto oy = static_cast<float>(offset.y);
	auto& renderer = canvas.renderer();
	if (!turn.vessel) {
		// A healing item : green sparkles rise around the chromis of the player, its hit points
		if (!turn.hit || turn.healed <= 0) {
			return;
		}
		const auto age = static_cast<float>(turn.hitAge);
		const auto who = fighter(turn.attacker);
		for (auto i = 0; i < 26; i++) {
			const auto phase = std::fmod(age / 900.F + Hash(i, 90), 1.F);
			const auto x = who.feet.x + ox + (Hash(i, 91) - 0.5F) * who.scale * 34.F;
			const auto y = who.feet.y + oy - phase * who.scale * 40.F;
			const auto size = static_cast<int>(4.F + 4.F * (1.F - phase));
			canvas.fill(i % 3 == 0 ? Rgba(255, 255, 255, 230.F * (1.F - phase)) : Rgba(120, 255, 150, 230.F * (1.F - phase)), ska::Rectangle{ static_cast<int>(x), static_cast<int>(y), size, size });
		}
		const auto alpha = 255.F * (1.F - Clamp01((age - 700.F) / 300.F));
		Shout(canvas, "+" + std::to_string(turn.healed) + " PV", 44, Rgba(60, 140, 80), Paper(), who.feet.x + ox + 60.F, who.feet.y + oy - who.scale * 30.F - age * 0.05F, 1.F + 0.8F * (1.F - EaseOut(age / 140.F)), alpha);
		return;
	}
	// The vessel of the capture style (CaptureStyle) : thrown from behind the camera (painted on the opponent), it swallows the
	// opponent in its light, drops, shakes, then it is caught or bursts open
	const auto& style = CaptureStyle::Get();
	if (!m_vesselLoaded) {
		m_vesselLoaded = true;
		m_vesselTexture = ska::Texture{ CaptureStyle::Vessel };
		m_burstTexture = ska::Texture{ CaptureStyle::Burst };
	}
	const auto target = fighter(turn.target);
	const auto frameSize = static_cast<int>(m_vesselTexture.getHeight());
	if (frameSize <= 0) {
		return;
	}
	const auto scale = target.scale * style.scale;
	const auto centre = ska::Point<float>{ target.feet.x + ox, target.feet.y + oy - target.scale * 16.F };
	const auto ground = target.feet.y + oy - static_cast<float>(frameSize) * scale * 0.5F;
	const auto flight = static_cast<float>(BattleTurn::VesselFlight);
	const auto into = static_cast<float>(BattleTurn::VesselIn);
	const auto drop = static_cast<float>(BattleTurn::VesselDrop);
	const auto end = static_cast<float>(turn.vesselEnd());
	auto x = centre.x;
	auto y = centre.y;
	// (Painted : its last frame, the ring closed ; thrown : the first, the vessel shut)
	auto frame = style.travel ? 0 : style.frames - 1;
	auto angle = 0.0;
	auto shade = 255.F;
	auto flash = 0.F;
	if (t < flight && !style.travel) {
		// Painted on the opponent, its frames once
		frame = std::min(style.frames - 1, static_cast<int>(t / flight * static_cast<float>(style.frames)));
	} else if (t < flight) {
		// Its arc, spinning, a trail
		const auto p = t / flight;
		const auto from = ska::Point<float>{ w * 0.08F, h * 1.05F };
		x = Lerp(from.x, centre.x, p);
		y = Lerp(from.y, centre.y, p) - std::sin(p * Pi) * h * 0.35F;
		frame = static_cast<int>(t / 45.F) % style.frames;
		angle = static_cast<double>(t * 1.4F);
		for (auto ghost = 1; ghost <= 4; ghost++) {
			const auto q = std::max(0.F, p - 0.05F * static_cast<float>(ghost));
			canvas.fill(Rgba(255, 255, 255, 120.F / static_cast<float>(ghost)), ska::Rectangle{ static_cast<int>(Lerp(from.x, centre.x, q) - std::sin(q * Pi) * 0.F) - 4, static_cast<int>(Lerp(from.y, centre.y, q) - std::sin(q * Pi) * h * 0.35F) - 4, 8, 8 });
		}
	} else if (t < into) {
		// It opens, the light : rays from it
		const auto p = (t - flight) / (into - flight);
		for (auto i = 0; i < 12; i++) {
			const auto a = static_cast<float>(i) * 2.F * Pi / 12.F + p;
			Line(canvas, Rgba(255, 240, 200, 200.F * (1.F - p)), centre.x, centre.y, centre.x + std::cos(a) * target.scale * 40.F * p, centre.y + std::sin(a) * target.scale * 40.F * p, 3);
		}
		flash = 200.F * (1.F - p);
	} else if (t < drop) {
		// It drops on the platform, it bounces
		const auto p = (t - into) / (drop - into);
		y = Lerp(centre.y, ground, Bounce(p));
	} else if (t < end) {
		y = ground;
		const auto inShake = std::fmod(t - drop, static_cast<float>(BattleTurn::ShakeTime));
		const auto shake = static_cast<int>((t - drop) / static_cast<float>(BattleTurn::ShakeTime));
		if (shake < turn.shakes && inShake > 150.F && inShake < 550.F) {
			const auto p = (inShake - 150.F) / 400.F;
			angle = static_cast<double>(std::sin(p * 2.F * Pi) * 28.F * (1.F - p * 0.3F));
			x += std::sin(p * 2.F * Pi) * target.scale * 3.F;
		}
	} else {
		y = ground;
		const auto since = t - end;
		if (turn.caught) {
			// Click : it stays, darker, stars
			shade = 170.F;
			flash = 255.F * (1.F - Clamp01(since / 150.F));
			for (auto i = 0; i < 3; i++) {
				const auto a = -Pi / 2.F + (static_cast<float>(i) - 1.F) * 0.7F;
				const auto r = target.scale * (10.F + since * 0.05F);
				const auto alpha = 255.F * (1.F - Clamp01((since - 500.F) / 400.F));
				Shout(canvas, "*", 34, Ochre(), Sumi(), x + std::cos(a) * r, y + std::sin(a) * r, 1.F, alpha);
			}
			const auto pop = 1.F + 2.F * (1.F - EaseOutBack(since / 220.F));
			Shout(canvas, m_worldState.getBattleRules().clashWord("gotcha"), 80, Ochre(), Sumi(), w / 2.F, h * 0.3F, pop, 255.F * (1.F - Clamp01((since - 1300.F) / 300.F)));
		} else {
			// It bursts open
			const auto p = Clamp01(since / 350.F);
			if (p < 1.F && m_burstTexture.getWidth() > 0) {
				auto effect = ska::RenderEffect{};
				effect.scaleX = scale * (0.6F + p);
				effect.scaleY = scale * (0.6F + p);
				effect.anchorBottom = false;
				effect.alpha = Byte(255.F * (1.F - p));
				renderer.setEffect(&effect);
				renderer.render(m_burstTexture, static_cast<int>(x) - static_cast<int>(m_burstTexture.getWidth()) / 2, static_cast<int>(y) - static_cast<int>(m_burstTexture.getHeight()) / 2, nullptr, 0., nullptr);
				renderer.setEffect(nullptr);
			}
			return;
		}
	}
	const auto clip = ska::Rectangle{ frame * frameSize, 0, frameSize, frameSize };
	auto effect = ska::RenderEffect{};
	effect.scaleX = scale;
	effect.scaleY = scale;
	effect.anchorBottom = false;
	effect.red = Byte(shade);
	effect.green = Byte(shade);
	effect.blue = Byte(shade);
	effect.flash = Byte(flash);
	renderer.setEffect(&effect);
	renderer.render(m_vesselTexture, static_cast<int>(x) - frameSize / 2, static_cast<int>(y) - frameSize / 2, &clip, angle, nullptr);
	renderer.setEffect(nullptr);
}
