#include "Game/__internalConfig/LoggerConfig.h"
#include "GUIBattle.h"
#include "../../Gameplay/Fight/BattleRules.h"
#include "Draw.h"
#include "../../Gameplay/World/WorldState.h"
#include "../../Gameplay/Mobs/Grade.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <SDL3/SDL.h>
#include "Base/IO/Readers/IniReader.h"
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/Renderer.h"
#include "Core/ECS/EntityManager.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Graphic/GraphicComponent.h"
#include "Graphic/System/CameraSystem.h"
#include "Core/Utils/SpritePath.h"
#include "Core/Utils/SkaConstants.h"
#include "../../Gameplay/Fight/BattleComponent.h"
#include "../../Gameplay/Fight/FighterComponent.h"
#include "../../Gameplay/Fight/BattleEffects.h"
#include "../../Gameplay/Fight/System/FighterSystem.h"
#include "../../Gameplay/Fight/SkillsHolderComponent.h"
#include "../../Gameplay/Fight/System/BattleSystem.h"
#include "../../Utils/IDs.h"
#include "BattleAuras.h"
#include "Canvas.h"

namespace {
	constexpr int GroundPriority = 9;
	using Ui::Upper;

	// The texts of the battle : "outlined" in black over the map, else on a panel of the theme
	Ui::TextStyle Style(unsigned int size, ska::Color color, bool outlined = true, float scale = 1.F, unsigned char alpha = 255) {
		auto style = Ui::TextStyle{};
		style.size = size;
		style.color = color;
		style.outline = outlined ? 2 : 0;
		style.outlineColor = Theme::color("ink");
		style.font = outlined ? 1 : 0;
		style.scale = scale;
		style.alpha = alpha;
		return style;
	}

}

GUIBattle::GUIBattle(ska::EntityManager& em, BattleStage& stage, const BattleSystem& battle, ska::CameraSystem& camera, WorldState& worldState) :
	m_entities(em),
	m_stage(stage),
	m_battle(battle),
	m_camera(camera),
	m_groundLayer([this](Ui::Canvas& canvas) { renderGround(canvas.renderer()); }),
	m_worldOverlayLayer([this](Ui::Canvas& canvas) { renderWorldOverlay(canvas.renderer()); }),
	m_overlayLayer([this](Ui::Canvas& canvas) { renderOverlay(canvas.renderer()); }),
	m_hud(worldState, "./Data/Ui/hud/battle.miniska"),
	m_outroCard(worldState, "./Data/Ui/hud/battle.miniska"),
	m_ringPlayer("./Sprites/Fight/ring-player.png"),
	m_ringOpponent("./Sprites/Fight/ring-opponent.png"),
	m_arrow("./Sprites/Fight/arrow-player.png"),
	m_impact("./Sprites/Fight/impact.png"),
	m_screenShader("./Shaders/battle", true),
	m_arena(em, stage, camera, worldState, [this](int id) -> const ska::Texture& { return skillSprite(id); }, m_impact) {
	m_worldState = &worldState;
	m_groundLayer.setPriority(GroundPriority);
	m_worldOverlayLayer.setPriority(WorldOverlayPriority);
	// Under the dialogs (GUI)
	m_overlayLayer.setPriority(GUI_DEFAULT_DISPLAY_PRIORITY - 1);
}

GUIBattle::~GUIBattle() {
	// The screen is not post-processed anymore (the shader is destroyed with the interface)
	if (m_renderer != nullptr) {
		m_renderer->setScreenShader(nullptr);
	}
}

void GUIBattle::updateScreenShader(ska::Renderer& renderer) const {
	const auto canvas = Ui::Canvas{ renderer };
	m_renderer = &renderer;
	// The strongest recent impact splits the colors, a K.O. turns the screen gray
	auto split = 0.F;
	for (const auto& mark : m_stage.marks()) {
		if (mark.kind == BattleMark::Kind::Impact && mark.value > 0) {
			const auto fading = std::max(0.F, 1.F - static_cast<float>(mark.age) / 220.F);
			split = std::max(split, fading * (3.F + static_cast<float>(mark.value) * 1.2F));
		}
	}
	auto gray = 0.F;
	auto vignette = 0.F;
	// (A capture : the colors stay)
	if (m_stage.phase() == BattlePhase::KnockOut && !(m_stage.winnerTeam == 0 && m_stage.captured)) {
		const auto progress = std::min(1.F, static_cast<float>(m_stage.phaseTime()) / 500.F);
		gray = 0.85F * progress;
		vignette = 0.8F * progress;
	} else if (m_stage.phase() == BattlePhase::Outro && m_stage.outro.fromKnockOut) {
		// The colors come back
		const auto progress = 1.F - std::min(1.F, static_cast<float>(m_stage.phaseTime()) / 600.F);
		gray = 0.85F * progress;
		vignette = 0.8F * progress;
	}
	if (split <= 0.F && gray <= 0.F) {
		renderer.setScreenShader(nullptr);
		return;
	}
	const auto screen = m_camera.getScreenSize();
	struct {
		float effects[4];
		float screen[4];
	} uniforms{ { gray, vignette, split, 0.F }, { static_cast<float>(screen.x), static_cast<float>(screen.y), 0.F, 0.F } };
	m_screenShader.setUniforms(uniforms);
	renderer.setScreenShader(&m_screenShader);
}

const std::string& GUIBattle::name(ska::EntityId entity) const {
	auto found = m_names.find(entity);
	if (found == m_names.end()) {
		const auto& bc = m_entities.getComponent<BattleComponent>(entity);
		const auto data = ska::IniReader{ "./Data/Monsters/" + std::to_string(bc.monster) + ".ini" };
		// A wild chromis of a grade : its grade after its name (Mobs/Grade.h)
		auto label = data.exists("Description name") ? data.get<std::string>("Description name") : std::string{ "?" };
		if (bc.grade > 0) {
			const auto& grade = m_worldState->getBattleRules().gradeName(GradeName(static_cast<Grade>(bc.grade)));
			label += grade.empty() ? "" : ", " + grade;
		}
		found = m_names.emplace(entity, std::move(label)).first;
	}
	return found->second;
}

void GUIBattle::graphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) {
	m_time += ellapsedTime;
	m_arena.update(ellapsedTime);
	// Before the fight and after its end (back to the map) : nothing
	if (m_stage.phase() == BattlePhase::Intro || m_stage.phase() == BattlePhase::Over) {
		return;
	}
	if (m_stage.phase() == BattlePhase::Outro) {
		feedOutro();
	} else if (!m_stage.turn.active()) {
		m_outroCard.clear();
		layOut();
	}
	drawables.add(m_groundLayer);
	drawables.add(m_worldOverlayLayer);
	drawables.add(m_overlayLayer);
}

const FighterComponent* GUIBattle::fighter(ska::EntityId entity) const {
	return m_entities.hasComponent<FighterComponent>(entity) ? &m_entities.getComponent<FighterComponent>(entity) : nullptr;
}

bool GUIBattle::visible(ska::EntityId fighter) const {
	return m_entities.hasComponent<ska::PositionComponent>(fighter) && m_entities.hasComponent<ska::HitboxComponent>(fighter) && m_entities.hasComponent<ska::GraphicComponent>(fighter);
}

GUIBattle::Sprite GUIBattle::sprite(ska::EntityId fighter) const {
	// As the GraphicSystem draws it
	auto& graphic = m_entities.getComponent<ska::GraphicComponent>(fighter);
	const auto& hc = m_entities.getComponent<ska::HitboxComponent>(fighter);
	const auto drawn = graphic.drawnPosition(m_entities.getComponent<ska::PositionComponent>(fighter));
	const auto& camera = m_camera.getDisplay();
	auto result = Sprite{};
	const auto origin = graphic.spriteOrigin(std::lround(drawn.x), std::lround(drawn.y), hc);
	result.position.x = origin.x - camera.x;
	result.position.y = origin.y - camera.y - static_cast<int>(std::lround(drawn.z));
	if (!graphic.animatedSprites.empty()) {
		result.width = static_cast<int>(graphic.animatedSprites[0].getWidth());
		result.height = static_cast<int>(graphic.animatedSprites[0].getHeight());
	}
	return result;
}

ska::Point<int> GUIBattle::toScreen(ska::Point<float> world) const {
	const auto& camera = m_camera.getDisplay();
	return ska::Point<int>{ static_cast<int>(world.x) - camera.x, static_cast<int>(world.y) - camera.y };
}


void GUIBattle::renderArena(ska::Renderer& renderer) const {
	const auto canvas = Ui::Canvas{ renderer };
	const auto& arena = m_stage.arena;
	const auto topLeft = toScreen(ska::Point<float>{ static_cast<float>(arena.x), static_cast<float>(arena.y) });
	const auto x = topLeft.x;
	const auto y = topLeft.y;
	const auto w = arena.w;
	const auto h = arena.h;

	// Leaving it (fleeing) : the edges turn red
	const auto* player = fighter(m_stage.player);
	const auto leaving = player != nullptr && player->outside > 0;
	const auto pulse = static_cast<int>(60.F + 60.F * std::sin(static_cast<float>(m_time) / 120.F));
	const auto edge = leaving ? Theme::color("arena.edge.leaving", static_cast<uint8_t>(140 + pulse)) : Theme::color("arena.edge");
	const auto floor = leaving ? Theme::color("arena.floor.leaving") : Theme::color("arena.floor");

	canvas.fill(floor, ska::Rectangle{ x, y, w, h });
	// Dashed edges : an overlay, not a wall
	constexpr auto dash = 18;
	constexpr auto gap = 12;
	for (auto i = 0; i < w; i += dash + gap) {
		canvas.fill(edge, ska::Rectangle{ x + i, y, std::min(dash, w - i), 2 });
		canvas.fill(edge, ska::Rectangle{ x + i, y + h - 2, std::min(dash, w - i), 2 });
	}
	for (auto i = 0; i < h; i += dash + gap) {
		canvas.fill(edge, ska::Rectangle{ x, y + i, 2, std::min(dash, h - i) });
		canvas.fill(edge, ska::Rectangle{ x + w - 2, y + i, 2, std::min(dash, h - i) });
	}
	// Corners
	constexpr auto corner = 30;
	constexpr auto thick = 4;
	canvas.fill(edge, ska::Rectangle{ x - 1, y - 1, corner, thick });
	canvas.fill(edge, ska::Rectangle{ x - 1, y - 1, thick, corner });
	canvas.fill(edge, ska::Rectangle{ x + w - corner + 1, y - 1, corner, thick });
	canvas.fill(edge, ska::Rectangle{ x + w - thick + 1, y - 1, thick, corner });
	canvas.fill(edge, ska::Rectangle{ x - 1, y + h - thick + 1, corner, thick });
	canvas.fill(edge, ska::Rectangle{ x - 1, y + h - corner + 1, thick, corner });
	canvas.fill(edge, ska::Rectangle{ x + w - corner + 1, y + h - thick + 1, corner, thick });
	canvas.fill(edge, ska::Rectangle{ x + w - thick + 1, y + h - corner + 1, thick, corner });
}

// The deck of the boat over the water of the arena : it unrolls from its middle at the start, rolls back at the end
void GUIBattle::renderDeck(ska::Renderer& renderer) const {
	if (!m_stage.deck || m_stage.arena.w <= 0) {
		return;
	}
	if (!m_deckLoaded) {
		m_deck.load("./Resources/Dungeon/arbre.png");
		m_deckLoaded = true;
		m_deckTime = m_time;
	}
	constexpr auto Size = 48;
	constexpr auto Unroll = 700.F;
	const auto over = m_stage.phase() == BattlePhase::Outro || m_stage.phase() == BattlePhase::Over;
	m_deckOpen = std::clamp(m_deckOpen + (over ? -1.F : 1.F) * static_cast<float>(m_time - m_deckTime) / Unroll, 0.F, 1.F);
	m_deckTime = m_time;
	const auto& arena = m_stage.arena;
	const auto x0 = static_cast<int>(std::floor(static_cast<float>(arena.x) / Size)), y0 = static_cast<int>(std::floor(static_cast<float>(arena.y) / Size));
	const auto x1 = (arena.x + arena.w + Size - 1) / Size, y1 = (arena.y + arena.h + Size - 1) / Size;
	const auto canvas = Ui::Canvas{ renderer };
	const auto mx = static_cast<float>(x0 + x1 - 1) / 2.F, my = static_cast<float>(y0 + y1 - 1) / 2.F;
	const auto reach = m_deckOpen * (2.F - m_deckOpen) * (std::max(mx - static_cast<float>(x0), my - static_cast<float>(y0)) + 1.F);
	const auto laid = [&](const int x, const int y) {
		return x >= x0 && x < x1 && y >= y0 && y < y1 && std::abs(static_cast<float>(x) - mx) <= reach && std::abs(static_cast<float>(y) - my) <= reach && m_worldState->waterBlock(x, y);
	};
	// (The plank floor of the giant tree, its place in its chipset)
	const auto clip = ska::Rectangle{ 6 * Size, 0, Size, Size };
	for (auto y = y0; y < y1; y++) {
		for (auto x = x0; x < x1; x++) {
			if (!laid(x, y)) {
				continue;
			}
			const auto at = toScreen(ska::Point<float>{ static_cast<float>(x * Size), static_cast<float>(y * Size) });
			renderer.render(m_deck, at.x, at.y, &clip, 0., nullptr);
			// Its rim, in ink ; its side over the water
			const auto ink = Theme::color("deck.ink");
			if (!laid(x, y - 1)) { canvas.fill(ink, ska::Rectangle{ at.x, at.y, Size, 4 }); }
			if (!laid(x - 1, y)) { canvas.fill(ink, ska::Rectangle{ at.x, at.y, 4, Size }); }
			if (!laid(x + 1, y)) { canvas.fill(ink, ska::Rectangle{ at.x + Size - 4, at.y, 4, Size }); }
			if (!laid(x, y + 1)) {
				canvas.fill(Theme::color("deck.side"), ska::Rectangle{ at.x, at.y + Size, Size, 12 });
				canvas.fill(ink, ska::Rectangle{ at.x, at.y + Size - 3, Size, 3 });
				canvas.fill(ink, ska::Rectangle{ at.x, at.y + Size + 11, Size, 3 });
			}
		}
	}
}

void GUIBattle::renderGround(ska::Renderer& renderer) const {
	renderDeck(renderer);
	const auto canvas = Ui::Canvas{ renderer };
	// The battle is over : the map again
	if (m_stage.phase() == BattlePhase::Outro) {
		return;
	}
	renderArena(renderer);
	renderTelegraphs(renderer);

	// A ring under each fighter : blue for the player, red for the opponent
	for (const auto entity : m_stage.fighters) {
		const auto* state = fighter(entity);
		if (state == nullptr || !visible(entity) || state->knockedOut || state->inVessel) {
			continue;
		}
		const auto drawn = sprite(entity);
		const auto& ring = state->player ? m_ringPlayer : m_ringOpponent;
		const auto ringX = drawn.position.x + drawn.width / 2 - static_cast<int>(ring.getWidth()) / 2;
		const auto ringY = drawn.position.y + drawn.height - static_cast<int>(ring.getHeight()) / 2 - 6;
		renderer.render(ring, ringX, ringY, nullptr);
	}
}

namespace {
	// A shape on the ground, convex : filled a row after the other, its ends of each row darker (its edge)
	template <class Inside>
	void GroundShape(const Ui::Canvas& canvas, ska::Point<int> at, int reach, const Inside& inside, const ska::Color& fill, const ska::Color& edge) {
		constexpr auto Cell = 5;
		for (auto y = -reach; y <= reach; y += Cell) {
			auto first = reach + Cell, last = -reach - Cell;
			for (auto x = -reach; x <= reach; x += Cell) {
				if (inside(static_cast<float>(x), static_cast<float>(y))) {
					first = std::min(first, x);
					last = x;
				}
			}
			if (last < first) {
				continue;
			}
			canvas.fill(fill, ska::Rectangle{ at.x + first, at.y + y, last - first + Cell, Cell });
			canvas.fill(edge, ska::Rectangle{ at.x + first, at.y + y, Cell, Cell });
			canvas.fill(edge, ska::Rectangle{ at.x + last, at.y + y, Cell, Cell });
		}
	}
}

namespace {
	// The end of a delayed attack, once it lets go (ms)
	constexpr auto Release = 180U;
}

// What an attack prepared will reach, on the ground : a cone (a hit), a line (a projectile, a dash), a circle (around it), a
// ring (itself). It fills as the attack comes ; a heavy one is painted stronger
void GUIBattle::renderTelegraphs(ska::Renderer& renderer) const {
	if (m_stage.phase() != BattlePhase::Fight || m_stage.turn.active()) {
		return;
	}
	const auto canvas = Ui::Canvas{ renderer };
	for (const auto entity : m_stage.fighters) {
		const auto* state = fighter(entity);
		// Under the ground, about to spring out (Tunnel) : the earth rising where it will come out, filling until it does
		if (state != nullptr && !state->knockedOut && state->dashAttack.style == DashStyle::Burrow && state->dashAttack.phase == DashAttack::Phase::Wait &&
			m_entities.hasComponent<ska::PositionComponent>(entity) && m_entities.hasComponent<ska::HitboxComponent>(entity)) {
			const auto& wait = state->dashAttack;
			const auto there = toScreen(ska::PositionComponent::getCenterPosition(m_entities.getComponent<ska::PositionComponent>(entity), m_entities.getComponent<ska::HitboxComponent>(entity)));
			const auto foe = state->team != 0;
			const auto fill = foe ? Theme::color("telegraph.foe") : Theme::color("telegraph.own");
			const auto edge = foe ? Theme::color("telegraph.foe.edge") : Theme::color("telegraph.own.edge");
			const auto radius = 30.F;
			const auto progress = wait.length == 0 ? 1.F : 1.F - static_cast<float>(std::min(wait.left, wait.length)) / static_cast<float>(wait.length);
			GroundShape(canvas, there, static_cast<int>(radius), [&](const float x, const float y) { return x * x + y * y <= radius * radius; }, fill, edge);
			const auto inner = std::max(1.F, radius * progress);
			GroundShape(canvas, there, static_cast<int>(inner), [&](const float x, const float y) { return x * x + y * y <= inner * inner; }, fill, fill);
			continue;
		}
		if (state == nullptr || !visible(entity) || state->knockedOut || state->windUp == 0 || state->pendingSkill < 0 || !m_entities.hasComponent<SkillsHolderComponent>(entity)) {
			continue;
		}
		const auto& skill = m_entities.getComponent<SkillsHolderComponent>(entity).skills[static_cast<std::size_t>(state->pendingSkill)];
		const auto at = toScreen(ska::PositionComponent::getCenterPosition(m_entities.getComponent<ska::PositionComponent>(entity), m_entities.getComponent<ska::HitboxComponent>(entity)));
		// A delayed one : it fills up to half, then holds (its edge beats) until it is about to go
		const auto elapsed = static_cast<float>(state->windUpDuration - std::min(state->windUp, state->windUpDuration));
		const auto holding = skill.hold > 0 && state->windUp > Release && elapsed >= static_cast<float>(skill.startup) / 2.F;
		const auto progress = state->windUpDuration == 0 ? 1.F : (skill.hold == 0 ? elapsed / static_cast<float>(state->windUpDuration) :
			(state->windUp > Release ? std::min(0.5F, elapsed / static_cast<float>(skill.startup)) : 1.F - static_cast<float>(state->windUp) / static_cast<float>(Release) / 2.F));
		const auto foe = state->team != 0;
		const auto fill = skill.heavy ? Theme::color("telegraph.heavy") : (foe ? Theme::color("telegraph.foe") : Theme::color("telegraph.own"));
		const auto beats = holding && (m_time / 90) % 2 == 0;
		const auto edge = beats ? Theme::color("telegraph.held") : (skill.heavy ? Theme::color("telegraph.heavy.edge") : (foe ? Theme::color("telegraph.foe.edge") : Theme::color("telegraph.own.edge")));
		const auto direction = state->attackDirection;
		const auto range = static_cast<float>(state->bondTime > 0 && skill.kind == SkillKind::Area ? skill.range * 3 / 2 : skill.range);
		// Falling : the spot it falls on, the opponent where it stands, in the range (BattleSystem::createSkill), and as wide as its salvo
		if (skill.kind == SkillKind::Projectile && skill.path == SkillPath::Fall && m_entities.hasComponent<ska::PositionComponent>(state->opponent) &&
			m_entities.hasComponent<ska::HitboxComponent>(state->opponent)) {
			const auto from = ska::PositionComponent::getCenterPosition(m_entities.getComponent<ska::PositionComponent>(entity), m_entities.getComponent<ska::HitboxComponent>(entity));
			auto spot = ska::PositionComponent::getCenterPosition(m_entities.getComponent<ska::PositionComponent>(state->opponent), m_entities.getComponent<ska::HitboxComponent>(state->opponent));
			const auto dx = spot.x - from.x;
			const auto dy = spot.y - from.y;
			const auto distance = std::sqrt(dx * dx + dy * dy);
			if (distance > range && distance > 0.001F) {
				spot.x = from.x + dx * range / distance;
				spot.y = from.y + dy * range / distance;
			}
			const auto there = toScreen(spot);
			const auto radius = 22.F + static_cast<float>(std::max(skill.spacing, 24) * std::max(0, skill.particleNumber - 1)) / 2.F;
			GroundShape(canvas, there, static_cast<int>(radius), [&](const float x, const float y) { return x * x + y * y <= radius * radius; }, fill, edge);
			const auto inner = std::max(1.F, radius * progress);
			GroundShape(canvas, there, static_cast<int>(inner), [&](const float x, const float y) { return x * x + y * y <= inner * inner; }, fill, fill);
			continue;
		}
		const auto draw = [&](const float part, const bool outline) {
			const auto length = std::max(1.F, range * part);
			const auto border = outline ? edge : fill;
			switch (skill.kind) {
			case SkillKind::Contact:
				// In front : less than 70 degrees from its direction (BattleSystem::contact)
				GroundShape(canvas, at, static_cast<int>(length), [&](const float x, const float y) {
					const auto distance = std::sqrt(x * x + y * y);
					return distance <= length && (distance < 12.F || (x * direction.x + y * direction.y) / distance >= 0.34F);
				}, fill, border);
				break;
			case SkillKind::Projectile:
			case SkillKind::Dash:
				GroundShape(canvas, at, static_cast<int>(length), [&](const float x, const float y) {
					const auto along = x * direction.x + y * direction.y;
					return along >= 0.F && along <= length && std::abs(y * direction.x - x * direction.y) <= 20.F;
				}, fill, border);
				break;
			case SkillKind::Area:
				GroundShape(canvas, at, static_cast<int>(length), [&](const float x, const float y) { return x * x + y * y <= length * length; }, fill, border);
				break;
			case SkillKind::Self: {
				const auto ring = 34.F * std::max(0.3F, part);
				GroundShape(canvas, at, static_cast<int>(ring), [&](const float x, const float y) { return x * x + y * y <= ring * ring; }, fill, border);
				break;
			}
			}
		};
		draw(1.F, true);
		draw(progress, false);
	}
	// The zones of an arena turned (Battle.arena) : their circle, filling until they strike
	const auto& turned = m_stage.arenaTurn;
	for (const auto& hazard : m_stage.hazards) {
		const auto at = toScreen(hazard.at);
		const auto progress = turned.warning == 0 ? 1.F : 1.F - static_cast<float>(hazard.left) / static_cast<float>(turned.warning);
		const auto radius = turned.radius;
		const auto fill = Theme::color("telegraph.heavy");
		const auto edge = hazard.left < 250 && (m_time / 70) % 2 == 0 ? Theme::color("telegraph.held") : Theme::color("telegraph.heavy.edge");
		GroundShape(canvas, at, static_cast<int>(radius), [&](const float x, const float y) { return x * x + y * y <= radius * radius; }, fill, edge);
		const auto inner = std::max(1.F, radius * progress);
		GroundShape(canvas, at, static_cast<int>(inner), [&](const float x, const float y) { return x * x + y * y <= inner * inner; }, fill, fill);
	}
}

void GUIBattle::feedFighter(const std::string& key, ska::EntityId entity) {
	const auto& state = *fighter(entity);
	const auto& bc = m_entities.getComponent<BattleComponent>(entity);
	auto& model = m_hud.model();
	// The panel shakes after a hit
	model.set(key + ".shake", state.barShake > 0 ? static_cast<float>(static_cast<int>((state.barShake / 25) % 2 == 0 ? 1 : -1) * static_cast<int>(1 + state.barShake / 80)) : 0.F);
	model.setText(key + ".name", name(entity));
	model.setText(key + ".level", m_worldState->getBattleRules().panelLevel(bc.level, state.captured, state.knockedOut));
	// A wild chromis of a species already caught (the Carnet) : the little ball beside its level, as in the official games
	model.set(key + ".caught", !state.player && m_worldState->getCarnet().stage(bc.monster) == Carnet::Stage::Caught ? 1.F : 0.F);
	const auto maxHp = static_cast<float>(std::max(1, bc.maxHp));
	const auto hp = std::max(0.F, static_cast<float>(bc.hp));
	model.set(key + ".hp", hp / maxHp);
	model.set(key + ".trail", std::max(hp, state.shownHp) / maxHp);
	model.setText(key + ".life", std::to_string(std::max(0, bc.hp)) + " / " + std::to_string(bc.maxHp));
	// Its status and the changes of its statistics
	auto tags = StatusShortName(state.status);
	if (m_statShort.empty()) {
		for (auto stat = 0; stat < StatCount; stat++) {
			m_statShort.push_back(m_worldState->getBattleRules().statShort(stat));
		}
	}
	for (std::size_t stat = 0; stat < state.stages.size(); stat++) {
		const auto stage = state.stages[stat];
		if (stage != 0) {
			tags += (tags.empty() ? "" : "  ") + m_statShort[stat] + (stage > 0 ? std::string(static_cast<std::size_t>(stage), '+') : std::string(static_cast<std::size_t>(-stage), '-'));
		}
	}
	if (state.guard > 0) {
		tags += (tags.empty() ? "" : "  ") + std::string{ "ABRI" };
	}
	model.setText(key + ".tags", tags);
	// Its souffle : each pip full, coming back, or spent
	const auto left = m_stage.dodge.pips - state.spentPips;
	for (auto pip = 0; pip < m_stage.dodge.pips; pip++) {
		const auto part = pip < left ? 1.F : (pip == left ? static_cast<float>(state.pipRefill) / static_cast<float>(m_stage.dodge.refill) : 0.F);
		model.set(key + ".pip" + std::to_string(pip), part);
		model.set(key + ".pip" + std::to_string(pip) + ".full", pip < left ? 1.F : 0.F);
	}
	// Fleeing : the time left outside of the arena
	if (state.player) {
		model.set("noflee", state.heldIn > 0 && m_stage.phase() == BattlePhase::Fight ? 1.F : 0.F);
		model.set("flee", state.outside > 0 && m_stage.phase() == BattlePhase::Fight ? std::min(1.F, static_cast<float>(state.outside) / static_cast<float>(m_stage.fleeDelay)) : 0.F);
	}
}

void GUIBattle::feedSlot(const std::string& key, float cooldown) {
	auto& model = m_hud.model();
	model.set(key + ".ready", cooldown <= 0.F ? 1.F : 0.F);
	model.set(key + ".wait", cooldown <= 0.F ? 0.F : 1.F);
	model.set(key + ".cooldown", cooldown);
}

void GUIBattle::layOut() {
	const auto text = [](const std::string& value) { return ska::NodeValue{ std::make_shared<std::string>(value) }; };
	const auto texts = [&text](const std::vector<std::string>& list) {
		auto values = std::make_shared<ska::NodeValueArrayRaw>();
		for (const auto& value : list) {
			values->push_back(text(value));
		}
		return ska::NodeValue{ ska::NodeValueArray{ std::move(values) } };
	};
	// What is shown : its signature, built again when it is not the same
	struct Side {
		ska::EntityId entity;
		bool player;
		bool left;
		int slot;
	};
	auto shown = std::vector<Side>{};
	auto signature = std::string{};
	auto slots = std::array<int, 2>{ 0, 0 };
	for (const auto entity : m_stage.fighters) {
		const auto* state = fighter(entity);
		if (state == nullptr || state->team < 0 || state->team > 1) {
			continue;
		}
		const auto slot = slots[static_cast<std::size_t>(state->team)]++;
		if (m_entities.hasComponent<BattleComponent>(entity)) {
			shown.push_back({ entity, state->player, state->team == 0, slot });
			signature += (state->player ? "p" : "f") + std::to_string(state->team) + std::to_string(slot) + " ";
		}
	}
	const auto* player = fighter(m_stage.player);
	const auto played = player != nullptr && !player->controlledByAI && m_entities.hasComponent<SkillsHolderComponent>(m_stage.player);
	auto keys = std::vector<std::string>{};
	auto names = std::vector<std::string>{};
	auto types = std::vector<std::string>{};
	if (played) {
		const auto& skills = m_entities.getComponent<SkillsHolderComponent>(m_stage.player).skills;
		for (auto index = std::size_t{ 0 }; index < skills.size(); index++) {
			if (skills[index].particleNumber > 0) {
				keys.push_back(std::to_string(index + 1));
				names.push_back(skills[index].name);
				types.push_back(skills[index].type);
				signature += keys.back() + names.back() + "\n";
			}
		}
	}
	// E (the "Obj." of the pad) uses the item, R (the "Suiv." of the pad) chooses the next one
	const auto& item = m_stage.itemSlot;
	const auto label = played && item.item >= 0 ? item.name + " x" + std::to_string(item.amount) : std::string{};
	signature += (played ? "played " : "") + label;
	// Another creature came in : its name
	if (m_serial != m_stage.playerSerial) {
		m_serial = m_stage.playerSerial;
		m_names.erase(m_stage.player);
		signature += "\n";
		m_laid.clear();
	}
	// T (the "Changer" of the pad) switches ; the choice shown
	const auto others = played && m_stage.bench && m_stage.teamIndex >= 0;
	auto choices = std::vector<std::string>{};
	if (played && m_stage.swap.picking > 0) {
		for (auto i = m_stage.swap.page * 4; i < static_cast<int>(m_stage.swap.choices.size()) && i < (m_stage.swap.page + 1) * 4; i++) {
			const auto& member = m_stage.swap.choices[static_cast<std::size_t>(i)];
			choices.push_back(m_worldState->getBattleRules().choiceName(member.name, member.hp));
			signature += choices.back();
		}
	}
	signature += (others ? "bench " : "") + std::to_string(m_stage.swap.picking > 0 ? 1 : 0);
	if (!m_hud.built() || m_hud.stale() || signature != m_laid) {
		m_laid = signature;
		m_hud.begin();
		for (auto i = std::size_t{ 0 }; i < shown.size(); i++) {
			m_hud.call("panel", { text("f" + std::to_string(i)), ska::NodeValue{ shown[i].player }, ska::NodeValue{ shown[i].left }, ska::NodeValue{ static_cast<ska::Integer>(shown[i].slot) }, ska::NodeValue{ static_cast<ska::Integer>(m_stage.dodge.pips) } });
		}
		if (played) {
			m_hud.call("skills", { texts(keys), texts(names), texts(types) });
			if (!label.empty()) {
				m_hud.call("item", { text(label), ska::NodeValue{ static_cast<ska::Integer>(keys.size()) } });
			}
		}
		if (others) {
			m_hud.call("switcher", { ska::NodeValue{ static_cast<ska::Integer>(keys.size()) } });
		}
		if (!choices.empty()) {
			m_hud.call("bench", { texts(choices), ska::NodeValue{ m_stage.swap.relay } });
		}
		m_hud.call("bond");
		m_hud.call("versus");
	}
	for (auto i = std::size_t{ 0 }; i < shown.size(); i++) {
		feedFighter("f" + std::to_string(i), shown[i].entity);
	}
	if (played) {
		for (const auto& key : keys) {
			feedSlot("s" + key, m_battle.cooldown(static_cast<unsigned int>(std::stoi(key) - 1), m_stage.player));
		}
		// (No souffle left : until a pip is back)
		feedSlot("dodge", player->spentPips >= m_stage.dodge.pips ? 1.F - static_cast<float>(player->pipRefill) / static_cast<float>(m_stage.dodge.refill) :
			static_cast<float>(player->dashCooldown) / static_cast<float>(m_stage.dodge.cooldown));
		feedSlot("item", item.cooldown);
		feedSlot("switch", static_cast<float>(m_stage.swap.cooldown) / static_cast<float>(std::max(1U, m_stage.switching.cooldown)));
	}
	auto& model = m_hud.model();
	const auto standing = player != nullptr && !player->knockedOut;
	const auto full = m_stage.bond >= BattleStage::BondFull;
	model.set("bond", static_cast<float>(m_stage.bond) / static_cast<float>(BattleStage::BondFull));
	model.set("bond.filling", standing && !full ? 1.F : 0.F);
	model.set("bond.full", standing && full ? 1.F : 0.F);
	model.set("bond.call", standing && full && !m_stage.cinematic.active && m_stage.bondCall == 0 ? 1.F : 0.F);
	model.set("bond.calling", m_stage.bondCall > 0 ? 1.F : 0.F);
	model.set("bond.duel", m_stage.bondCall > 0 && m_stage.duelOpen ? 1.F : 0.F);
	model.set("bond.silent", m_stage.bondCall > 0 && !m_stage.duelOpen ? 1.F : 0.F);
}

void GUIBattle::renderBanner(ska::Renderer& renderer) const {
	const auto canvas = Ui::Canvas{ renderer };
	const auto& banner = m_stage.banner();
	if (banner.empty()) {
		return;
	}
	const auto age = m_stage.bannerAge();
	const auto lasting = m_stage.phase() == BattlePhase::KnockOut || m_stage.phase() == BattlePhase::Over;
	if (!lasting && age > 1200 && m_stage.phase() != BattlePhase::Outro) {
		return;
	}
	// The outro : the banner of the end goes away
	if (m_stage.phase() == BattlePhase::Outro && m_stage.phaseTime() >= 300) {
		return;
	}
	// It hits the screen (big, then normal), then fades
	const auto scale = age < 160 ? 2.2F - 1.2F * static_cast<float>(age) / 160.F : 1.F;
	auto alpha = !lasting && age > 900 && m_stage.phase() != BattlePhase::Outro ? static_cast<unsigned char>(255 * (1200 - std::min(1200u, age)) / 300) : static_cast<unsigned char>(255);
	if (m_stage.phase() == BattlePhase::Outro) {
		alpha = static_cast<unsigned char>(255 * (300 - m_stage.phaseTime()) / 300);
	}
	auto& rules = m_worldState->getBattleRules();
	const auto color = banner == rules.keptBanner("ko") ? Theme::color("banner.ko") : (banner == rules.keptBanner("fled") ? Theme::color("white") : Theme::color("banner"));
	const auto screen = m_camera.getScreenSize();
	// A stroke of the brush, laid from the left, and its word
	const auto laid = age < 160 ? static_cast<float>(age) / 160.F : 1.F;
	const auto width = 620;
	const auto top = screen.y / 2 - 100;
	canvas.stretch("stroke.banner", ska::Rectangle{ screen.x / 2 - width / 2, top, static_cast<int>(static_cast<float>(width) * laid), 112 }, Theme::color("ink", 235), alpha);
	auto style = Style(58, color, false, scale, alpha);
	style.font = 1;
	canvas.text(banner, style, screen.x / 2, top + 14, Ui::Align::Center);
}

const ska::Texture& GUIBattle::skillSprite(int id) const {
	auto found = m_skillSprites.find(id);
	if (found == m_skillSprites.end()) {
		found = m_skillSprites.emplace(id, ska::Texture{ "./Sprites/Fight/" + std::to_string(id) + ".png" }).first;
	}
	return found->second;
}

void GUIBattle::renderMarks(ska::Renderer& renderer) const {
	const auto canvas = Ui::Canvas{ renderer };
	for (const auto& mark : m_stage.marks()) {
		const auto position = toScreen(mark.position);
		if (mark.kind == BattleMark::Kind::Ghost) {
			// The chromis as it is drawn, bluish and fading, where it was
			const auto entity = static_cast<ska::EntityId>(mark.value);
			if (!visible(entity)) {
				continue;
			}
			auto& graphic = m_entities.getComponent<ska::GraphicComponent>(entity);
			if (graphic.animatedSprites.empty()) {
				continue;
			}
			const auto drawn = sprite(entity);
			const auto& positionComponent = m_entities.getComponent<ska::PositionComponent>(entity);
			const auto now = toScreen(ska::PositionComponent::getCenterPosition(positionComponent, m_entities.getComponent<ska::HitboxComponent>(entity)));
			auto effect = ska::RenderEffect{};
			effect.red = 130;
			effect.green = 200;
			effect.alpha = static_cast<unsigned char>(130.F * std::max(0.F, 1.F - static_cast<float>(mark.age) / static_cast<float>(BattleStage::GhostMarkLife)));
			renderer.setEffect(&effect);
			renderer.render(graphic.animatedSprites[0], drawn.position.x + position.x - now.x, drawn.position.y + position.y - now.y, nullptr);
			renderer.setEffect(nullptr);
			continue;
		}
		if (mark.kind == BattleMark::Kind::Trail) {
			// A faded, smaller copy of the projectile (its first frame)
			const auto& sheet = skillSprite(mark.value);
			const auto frameWidth = static_cast<int>(sheet.getWidth()) / 2;
			const auto frameHeight = static_cast<int>(sheet.getHeight()) / 2;
			const auto clip = ska::Rectangle{ 0, 0, frameWidth, frameHeight };
			const auto progress = static_cast<float>(mark.age) / 180.F;
			auto effect = ska::RenderEffect{};
			effect.anchorBottom = false;
			effect.scaleX = effect.scaleY = mark.ray ? 0.85F - 0.15F * progress : 0.9F - 0.5F * progress;
			effect.alpha = static_cast<unsigned char>((mark.ray ? 210.F : 150.F) * std::max(0.F, 1.F - progress));
			renderer.setEffect(&effect);
			renderer.render(sheet, position.x - frameWidth / 2, position.y - frameHeight / 2, &clip);
			renderer.setEffect(nullptr);
			continue;
		}
		if (mark.kind == BattleMark::Kind::Slash) {
			// The sprite of the skill where it hit, its 4 frames once, a little bigger
			const auto& sheet = skillSprite(mark.value);
			const auto frameWidth = static_cast<int>(sheet.getWidth()) / 2;
			const auto frameHeight = static_cast<int>(sheet.getHeight()) / 2;
			const auto frame = static_cast<int>(std::min(3u, mark.age * 4 / 240));
			const auto clip = ska::Rectangle{ (frame % 2) * frameWidth, (frame / 2) * frameHeight, frameWidth, frameHeight };
			auto effect = ska::RenderEffect{};
			effect.anchorBottom = false;
			effect.scaleX = effect.scaleY = 2.F;
			renderer.setEffect(&effect);
			renderer.render(sheet, position.x - frameWidth / 2, position.y - frameHeight / 2, &clip);
			renderer.setEffect(nullptr);
			continue;
		}
		if (mark.kind == BattleMark::Kind::Impact) {
			const auto progress = static_cast<float>(mark.age) / 220.F;
			auto effect = ska::RenderEffect{};
			effect.anchorBottom = false;
			effect.scaleX = effect.scaleY = (0.5F + 1.1F * progress) * (0.7F + static_cast<float>(mark.value) / 20.F);
			effect.alpha = static_cast<unsigned char>(255.F * std::max(0.F, 1.F - progress));
			renderer.setEffect(&effect);
			renderer.render(m_impact, position.x - static_cast<int>(m_impact.getWidth()) / 2, position.y - static_cast<int>(m_impact.getHeight()) / 2, nullptr);
			renderer.setEffect(nullptr);
			continue;
		}
		if (mark.kind == BattleMark::Kind::Text) {
			// A word (effectiveness, status, statistics) : it rises and fades
			const auto progress = std::min(1.F, static_cast<float>(mark.age) / 1100.F);
			const auto alpha = mark.age > 800 ? static_cast<unsigned char>(255 * (1100 - std::min(1100u, mark.age)) / 300) : static_cast<unsigned char>(255);
			const auto color = mark.value == 1 ? Theme::color("mark.weak") : (mark.value == 2 ? Theme::color("mark.strong") : Theme::color("white"));
			const auto scale = mark.age < 100 ? 1.4F - 0.4F * static_cast<float>(mark.age) / 100.F : 1.F;
			canvas.text(mark.text, Style(20, color, true, scale, alpha), position.x, position.y - static_cast<int>(24.F * progress), Ui::Align::Center);
			continue;
		}
		if (mark.kind == BattleMark::Kind::Wave) {
			// An area skill : a ring growing to its range
			const auto progress = std::min(1.F, static_cast<float>(mark.age) / 350.F);
			const auto radius = static_cast<float>(mark.value) * (0.25F + 0.75F * progress);
			const auto alpha = static_cast<uint8_t>(220.F * (1.F - progress));
			const auto color = mark.onPlayer ? Theme::color("mark.wave.player", alpha) : Theme::color("mark.wave", alpha);
			renderer.setRenderDrawBlendMode(SDL_BLENDMODE_BLEND);
			constexpr auto segments = 48;
			for (auto ring = 0; ring < 3; ring++) {
				const auto r = radius - static_cast<float>(ring);
				for (auto i = 0; i < segments; i++) {
					const auto a = 6.2832F * static_cast<float>(i) / segments;
					const auto b = 6.2832F * static_cast<float>(i + 1) / segments;
					renderer.drawColorLine(color, ska::Point<int>{ position.x + static_cast<int>(std::cos(a) * r), position.y + static_cast<int>(std::sin(a) * r * 0.6F) },
						ska::Point<int>{ position.x + static_cast<int>(std::cos(b) * r), position.y + static_cast<int>(std::sin(b) * r * 0.6F) });
				}
			}
			renderer.setRenderDrawBlendMode(SDL_BLENDMODE_NONE);
			continue;
		}
		// Damage : it pops, rises and fades
		const auto progress = static_cast<float>(mark.age) / 900.F;
		const auto rise = static_cast<int>(46.F * (1.F - (1.F - progress) * (1.F - progress)));
		const auto scale = mark.age < 120 ? 1.8F - 0.8F * static_cast<float>(mark.age) / 120.F : 1.F;
		const auto alpha = mark.age > 600 ? static_cast<unsigned char>(255 * (900 - std::min(900u, mark.age)) / 300) : static_cast<unsigned char>(255);
		const auto color = mark.onPlayer ? Theme::color("mark.damage.player") : Theme::color("mark.damage");
		canvas.text(mark.value > 0 ? std::to_string(mark.value) : std::string{ "0" }, Style(mark.value >= 8 ? 34 : 28, color, true, scale, alpha), position.x, position.y - 20 - rise, Ui::Align::Center);
	}
}

void GUIBattle::renderWorldOverlay(ska::Renderer& renderer) const {
	const auto canvas = Ui::Canvas{ renderer };
	// The arrow over the chromis of the player
	if (visible(m_stage.player) && m_stage.phase() == BattlePhase::Fight) {
		const auto drawn = sprite(m_stage.player);
		const auto bob = static_cast<int>(3.F * std::sin(static_cast<float>(m_time) / 140.F));
		renderer.render(m_arrow, drawn.position.x + drawn.width / 2 - static_cast<int>(m_arrow.getWidth()) / 2, drawn.position.y - 16 + bob, nullptr);
	}
	// An enemy prepares an attack : "!" over it
	for (const auto entity : m_stage.fighters) {
		const auto* state = fighter(entity);
		if (state == nullptr || state->team == 0 || state->knockedOut || state->windUp == 0 || !visible(entity) || m_stage.phase() != BattlePhase::Fight) {
			continue;
		}
		const auto drawn = sprite(entity);
		const auto progress = state->windUpDuration == 0 ? 1.F : 1.F - static_cast<float>(state->windUp) / static_cast<float>(state->windUpDuration);
		canvas.text("!", Style(30, ska::Color{ 255, static_cast<uint8_t>(220 - 160 * progress), 60, 255 }, true, 0.8F + 0.5F * progress, 255), drawn.position.x + drawn.width / 2, drawn.position.y - 34, Ui::Align::Center);
	}
	// The status of each fighter (its animation), a change of its statistics (the arrows)
	if (m_stage.phase() != BattlePhase::Outro) {
		for (const auto entity : m_stage.fighters) {
			const auto* state = fighter(entity);
			if (state == nullptr || state->knockedOut || state->inVessel || !visible(entity)) {
				continue;
			}
			const auto drawn = sprite(entity);
			// The feet of the chromis in its frame (Sprites/Charsets : 64 of 72 pixels, tools/assets/align_feet.py), its body
			const auto feet = ska::Point<float>{ static_cast<float>(drawn.position.x) + static_cast<float>(drawn.width) / 2.F,
				static_cast<float>(drawn.position.y) + static_cast<float>(drawn.height) * 64.F / 72.F };
			const auto body = static_cast<float>(drawn.height) * 0.45F;
			if (state->status != FighterStatus::None) {
				BattleAuras::status(canvas, state->status, feet, body, m_time, static_cast<float>(state->statusBurst) / static_cast<float>(FighterComponent::StatusBurstDuration));
			}
			if (state->statChange > 0) {
				BattleAuras::statChange(canvas, state->statChangeUp, feet, body, 1.F - static_cast<float>(state->statChange) / static_cast<float>(FighterComponent::StatChangeDuration));
			}
		}
	}
	renderMarks(renderer);
}

void GUIBattle::feedOutro() {
	m_outroShown = false;
	const auto& outro = m_stage.outro;
	if (outro.experience <= 0 && outro.levelAfter == outro.levelBefore) {
		return;
	}
	const auto time = m_stage.phaseTime();
	if (time < OutroCardDelay) {
		m_experienceTick = 0;
		return;
	}
	m_outroShown = true;
	if (!m_outroCard.built() || m_outroCard.stale()) {
		m_outroCard.begin();
		m_outroCard.call("outro", { ska::NodeValue{ static_cast<ska::Integer>(outro.experience) } });
	}
	// The card slides in from the top, the bar fills (towards the next level, again for each level won)
	constexpr auto Height = 92.F;
	auto& model = m_outroCard.model();
	const auto slide = std::min(1.F, static_cast<float>(time - OutroCardDelay) / 260.F);
	model.set("y", static_cast<float>(static_cast<int>(-Height + (14.F + Height) * (1.F - (1.F - slide) * (1.F - slide)))));

	const auto fill = std::clamp(static_cast<float>(static_cast<int>(time) - static_cast<int>(OutroBarDelay)) / static_cast<float>(OutroBarDuration), 0.F, 1.F);
	const auto eased = 1.F - (1.F - fill) * (1.F - fill);
	// (It ticks while it fills)
	if (fill > 0.F && fill < 1.F && time >= m_experienceTick) {
		m_experienceTick = time + 70;
		m_stage.sound(BattleSound::Experience);
	}
	const auto before = static_cast<float>(outro.levelBefore) + outro.progressBefore;
	const auto after = static_cast<float>(outro.levelAfter) + outro.progressAfter;
	const auto value = before + (after - before) * eased;
	auto level = std::min(outro.levelAfter, static_cast<int>(std::floor(value)));
	auto ratio = value - static_cast<float>(level);
	if (level == outro.levelAfter && fill >= 1.F) {
		ratio = outro.progressAfter;
	}

	model.setText("name", outro.creature + "  N. " + std::to_string(level));
	model.set("experience", std::clamp(ratio, 0.F, 1.F));
	// A level won : it pops over the card
	model.set("level", level > outro.levelBefore ? 1.F : 0.F);
	if (level > outro.levelBefore) {
		const auto levelUpAt = OutroBarDelay + static_cast<unsigned int>(static_cast<float>(OutroBarDuration) * std::clamp((static_cast<float>(outro.levelBefore + 1) - before) / std::max(0.001F, after - before), 0.F, 1.F));
		const auto age = time > levelUpAt ? time - levelUpAt : 0u;
		const auto scale = age < 160 ? 1.8F - 0.8F * static_cast<float>(age) / 160.F : 1.F + 0.04F * std::sin(static_cast<float>(m_time) / 90.F);
		model.set("level.scale", scale);
	}
}

void GUIBattle::renderCinematic(ska::Renderer& renderer) const {
	const auto& cinematic = m_stage.cinematic;
	if (!cinematic.active) {
		return;
	}
	const auto canvas = Ui::Canvas{ renderer };
	const auto screen = m_camera.getScreenSize();
	const auto t = static_cast<float>(cinematic.time);
	const auto ease = [](float v) { v = std::clamp(v, 0.F, 1.F); return 1.F - (1.F - v) * (1.F - v); };
	// Everything comes in, then goes away once the skill went
	const auto in = ease(t / 180.F);
	const auto out = std::clamp((static_cast<float>(BondCinematic::Duration) - t) / 300.F, 0.F, 1.F);
	const auto shown = std::min(in, out);

	// The world darker, black bars
	canvas.fill(Theme::color("black", static_cast<uint8_t>(80.F * shown)), ska::Rectangle{ 0, 0, screen.x, screen.y });
	const auto bars = static_cast<int>(70.F * shown);
	canvas.fill(Theme::color("black"), ska::Rectangle{ 0, 0, screen.x, bars });
	canvas.fill(Theme::color("black"), ska::Rectangle{ 0, screen.y - bars, screen.x, bars });

	// The cut-in : a band slides in, the trainer calls the skill
	const auto bandIn = ease((t - 120.F) / 260.F);
	const auto bandOut = std::clamp((static_cast<float>(BondCinematic::Release) + 150.F - t) / 200.F, 0.F, 1.F);
	if (bandIn > 0.F && bandOut > 0.F) {
		const auto bandHeight = 120;
		const auto bandY = screen.y - bars - bandHeight - 30;
		const auto slide = static_cast<int>(static_cast<float>(screen.x) * (1.F - bandIn)) - static_cast<int>(static_cast<float>(screen.x) * (1.F - bandOut));
		const auto alpha = static_cast<uint8_t>(225.F * std::min(bandIn, bandOut));
		const auto gold = Theme::color("gold.bright", alpha);
		canvas.fill(Theme::color("bond.band", alpha), ska::Rectangle{ -slide, bandY, screen.x, bandHeight });
		canvas.fill(gold, ska::Rectangle{ -slide, bandY, screen.x, 3 });
		canvas.fill(gold, ska::Rectangle{ -slide, bandY + bandHeight - 3, screen.x, 3 });
		// The trainer, big (its sprite as the map draws it : it faces the camera)
		if (m_stage.trainer.has_value() && m_entities.hasComponent<ska::GraphicComponent>(*m_stage.trainer)) {
			const auto& graphic = m_entities.getComponent<ska::GraphicComponent>(*m_stage.trainer);
			if (!graphic.animatedSprites.empty()) {
				const auto& sprite = graphic.animatedSprites[0];
				auto effect = ska::RenderEffect{};
				effect.scaleX = 2.6F;
				effect.scaleY = 2.6F;
				effect.anchorBottom = true;
				effect.alpha = alpha;
				renderer.setEffect(&effect);
				sprite.render(renderer, 90 - slide - static_cast<int>(sprite.getWidth()) / 2, bandY + bandHeight - 6 - static_cast<int>(sprite.getHeight()), nullptr, 0., nullptr);
				renderer.setEffect(nullptr);
			}
		}
		canvas.text(cinematic.line, Style(22, Theme::color("white"), true, 1.F, alpha), 170 - slide, bandY + 18, Ui::Align::Left);
		canvas.text(Upper(cinematic.skill), Style(40, gold, true, 1.F, alpha), 170 - slide, bandY + 52, Ui::Align::Left);
	}

	// The ring closes on the chromis : F when it reaches the inner ring
	if (visible(cinematic.user) && t >= static_cast<float>(BondCinematic::RingStart) && !cinematic.released) {
		const auto drawn = sprite(cinematic.user);
		const auto zoom = m_camera.getZoom();
		const auto cx = static_cast<float>(drawn.position.x + drawn.width / 2) * zoom;
		const auto cy = static_cast<float>(drawn.position.y + drawn.height / 2) * zoom;
		const auto progress = (t - static_cast<float>(BondCinematic::RingStart)) / static_cast<float>(BondCinematic::RingClose - BondCinematic::RingStart);
		const auto inner = 42.F;
		const auto circle = [&](float radius, ska::Color color, int dot) {
			constexpr auto Dots = 56;
			for (auto i = 0; i < Dots; i++) {
				const auto angle = static_cast<float>(i) * 6.2831853F / static_cast<float>(Dots);
				canvas.fill(color, ska::Rectangle{ static_cast<int>(cx + std::cos(angle) * radius) - dot / 2, static_cast<int>(cy + std::sin(angle) * radius) - dot / 2, dot, dot });
			}
		};
		circle(inner, Theme::color("bond.ring"), 4);
		if (!cinematic.pressed) {
			const auto radius = std::max(inner * 0.5F, inner + (190.F - inner) * (1.F - progress));
			circle(radius, Theme::color("gold.bright"), 6);
		} else {
			const auto age = t - static_cast<float>(cinematic.pressedAt);
			const auto fade = static_cast<uint8_t>(255.F * std::clamp(1.F - age / 300.F, 0.F, 1.F));
			const auto color = cinematic.perfect ? Theme::color("bond.perfect", fade) : Theme::color("bond.missed", fade);
			circle(inner + age * 0.15F, color, 6);
			canvas.text(cinematic.verdict, Style(30, color, true, 1.F, fade), static_cast<int>(cx), static_cast<int>(cy - inner - 56.F), Ui::Align::Center);
		}
	}

	// The skill goes : a flash
	if (cinematic.released) {
		const auto age = t - static_cast<float>(BondCinematic::Release);
		const auto flash = std::clamp(1.F - age / 220.F, 0.F, 1.F);
		if (flash > 0.F) {
			canvas.fill(Theme::color("white", static_cast<uint8_t>(200.F * flash)), ska::Rectangle{ 0, 0, screen.x, screen.y });
		}
	}
}

void GUIBattle::renderSpeech(ska::Renderer& renderer) const {
	const auto& speech = m_stage.speech();
	if (speech.empty() || !m_stage.trainer.has_value() || !visible(*m_stage.trainer)) {
		return;
	}
	const auto canvas = Ui::Canvas{ renderer };
	// Over the head of the trainer : the world is drawn zoomed, the interface is not
	const auto drawn = sprite(*m_stage.trainer);
	const auto zoom = m_camera.getZoom();
	const auto headX = static_cast<int>(std::lround(static_cast<float>(drawn.position.x + drawn.width / 2) * zoom));
	const auto headY = static_cast<int>(std::lround(static_cast<float>(drawn.position.y) * zoom));
	// It pops in (it rises a little), it fades out
	const auto age = m_stage.speechAge();
	const auto duration = std::max(1U, m_stage.speechDuration());
	const auto in = std::min(1.F, static_cast<float>(age) / 120.F);
	const auto out = std::min(1.F, static_cast<float>(duration - std::min(age, duration)) / 250.F);
	const auto alpha = static_cast<unsigned char>(255.F * std::min(in, out));
	const auto rise = static_cast<int>(std::lround(6.F * (1.F - in)));

	constexpr auto TextSize = 18U;
	auto measure = ska::Texture{};
	measure.loadFromText(TextSize, speech, Theme::color("ink"));
	const auto textWidth = static_cast<int>(measure.getWidth());
	const auto textHeight = static_cast<int>(measure.getHeight());
	// The tail of the balloon points at the head
	constexpr auto Tail = 16;
	const auto width = std::max(60, textWidth + 28);
	const auto height = std::max(48, textHeight + 26);
	const auto screen = m_camera.getScreenSize();
	const auto x = std::clamp(headX - Tail, 4, std::max(4, screen.x - width - 4));
	const auto y = std::max(4, headY - height - 2 + rise);
	canvas.panel("scrap", ska::Rectangle{ x - 6, y - 4, width + 12, height + 2 }, 24, alpha);
	canvas.stretch("tail", ska::Rectangle{ x + 10, y + height - 10, 22, 18 }, Theme::color("white"), alpha);
	canvas.text(speech, Style(TextSize, Theme::color("ink"), false, 1.F, alpha), x + width / 2, y + (height - 6 - textHeight) / 2, Ui::Align::Center);
}

void GUIBattle::renderOverlay(ska::Renderer& renderer) const {
	auto canvas = Ui::Canvas{ renderer };
	updateScreenShader(renderer);
	// A clash : its own screens (ClashArena) instead of the interface of the battle
	if (m_stage.turn.active()) {
		m_arena.render(renderer);
		return;
	}
	if (m_stage.phase() == BattlePhase::Outro) {
		if (m_outroShown) {
			m_outroCard.render(canvas, m_time);
		}
		renderBanner(renderer);
		renderEvolution(renderer);
		return;
	}

	m_hud.render(canvas, m_time);
	renderSpeech(renderer);
	renderBanner(renderer);
	renderCinematic(renderer);
}

const ska::Texture& GUIBattle::charset(int monster) const {
	auto found = m_charsets.find(monster);
	if (found == m_charsets.end()) {
		found = m_charsets.emplace(monster, ska::Texture{ ska::SpritePath::getInstance().getPath(SPRITEBANK_CHARSET, monster) }).first;
	}
	return found->second;
}

void GUIBattle::renderEvolution(ska::Renderer& renderer) const {
	const auto& evolution = m_stage.evolution;
	if (!evolution.active) {
		return;
	}
	const auto canvas = Ui::Canvas{ renderer };
	const auto screen = m_camera.getScreenSize();
	const auto w = static_cast<float>(screen.x);
	const auto h = static_cast<float>(screen.y);
	const auto t = static_cast<float>(evolution.time);
	const auto clamp01 = [](float v) { return std::max(0.F, std::min(1.F, v)); };
	const auto byte = [](float v) { return static_cast<uint8_t>(std::max(0.F, std::min(255.F, v))); };
	const auto cx = w / 2.F;
	const auto cy = h * 0.46F;

	// The night falls on the battle ; rays of light turn around the chromis
	const auto dark = clamp01(t / 500.F);
	canvas.fill(Theme::color("night", byte(235.F * dark)), ska::Rectangle{ 0, 0, screen.x, screen.y });
	renderer.setRenderDrawBlendMode(SDL_BLENDMODE_BLEND);
	const auto charge = clamp01((t - static_cast<float>(BattleEvolution::Glow)) / 3000.F);
	for (auto ray = 0; ray < 16; ray++) {
		const auto angle = static_cast<float>(ray) * 6.2832F / 16.F + t / 2400.F;
		const auto length = h * (0.3F + 0.4F * charge);
		const auto color = Theme::color("night.ray", byte(40.F * dark + 50.F * charge));
		for (auto k = -2; k <= 2; k++) {
			const auto side = 0.012F * static_cast<float>(k);
			renderer.drawColorLine(color, ska::Point<int>{ static_cast<int>(cx), static_cast<int>(cy) },
				ska::Point<int>{ static_cast<int>(cx + std::cos(angle + side) * length), static_cast<int>(cy + std::sin(angle + side) * length) });
		}
	}
	// Sparkles : drawn towards it while it charges, thrown away when it is revealed
	const auto revealed = t >= static_cast<float>(BattleEvolution::Reveal);
	for (auto i = 0; i < 40; i++) {
		const auto seed = static_cast<float>((i * 7919) % 997) / 997.F;
		const auto angle = static_cast<float>(i) * 2.39996F;
		const auto period = 900.F + 500.F * seed;
		auto progress = std::fmod(t + seed * period, period) / period;
		auto distance = revealed ? (t - static_cast<float>(BattleEvolution::Reveal)) * (0.25F + 0.3F * seed) : h * 0.45F * (1.F - progress);
		const auto alpha = revealed ? 255.F * clamp01(1.F - (t - static_cast<float>(BattleEvolution::Reveal)) / 1300.F) : 220.F * dark * clamp01(progress * 3.F);
		const auto size = revealed ? 6 : 3 + static_cast<int>(3.F * progress);
		canvas.fill(ska::Color{ 255, 255, static_cast<uint8_t>(180 + 70 * seed), byte(alpha) }, ska::Rectangle{ static_cast<int>(cx + std::cos(angle) * distance) - size / 2, static_cast<int>(cy + std::sin(angle) * distance) - size / 2, size, size });
	}
	renderer.setRenderDrawBlendMode(SDL_BLENDMODE_NONE);

	// The chromis : facing the player (the front of its sheet), big. It turns white, the two forms alternate faster and
	// faster, a flash, the new form
	auto shown = evolution.from;
	auto flash = 0.F;
	auto scale = h / 150.F;
	if (t < static_cast<float>(BattleEvolution::Glow)) {
		flash = 0.F;
	} else if (t < static_cast<float>(BattleEvolution::Morph)) {
		flash = 255.F * clamp01((t - static_cast<float>(BattleEvolution::Glow)) / 500.F);
	} else if (t < static_cast<float>(BattleEvolution::Flash)) {
		flash = 255.F;
		// The time between two changes : 600 ms, then 60
		const auto p = (t - static_cast<float>(BattleEvolution::Morph)) / static_cast<float>(BattleEvolution::Flash - BattleEvolution::Morph);
		// The changes so far : the integral of 1 / period, period = 600 - 540 p ms (p over the time of the morph, D ms) :
		// D / 540 * ln(600 / (600 - 540 p))
		const auto morph = static_cast<float>(BattleEvolution::Flash - BattleEvolution::Morph);
		const auto changes = static_cast<int>(morph / 540.F * std::log(600.F / (600.F - 540.F * p)));
		shown = changes % 2 == 0 ? evolution.from : evolution.to;
		scale *= 1.F + 0.08F * std::sin(t / 40.F) * p;
	} else if (t < static_cast<float>(BattleEvolution::Reveal)) {
		shown = evolution.to;
		flash = 255.F;
	} else {
		shown = evolution.to;
		flash = 255.F * (1.F - clamp01((t - static_cast<float>(BattleEvolution::Reveal)) / 500.F));
	}
	const auto& texture = charset(shown);
	const auto frame = static_cast<int>(texture.getHeight()) / 8;
	if (frame > 0) {
		// The front of its sheet (row 2), its walk slowly once revealed
		const auto column = revealed ? static_cast<int>(t / 260.F) % 3 : 0;
		const auto clip = ska::Rectangle{ column * frame, 2 * frame, frame, frame };
		auto effect = ska::RenderEffect{};
		effect.scaleX = scale;
		effect.scaleY = scale;
		effect.anchorBottom = false;
		effect.flash = byte(flash);
		effect.pixelArt = true;
		effect.alpha = byte(255.F * dark);
		renderer.setEffect(&effect);
		renderer.render(texture, static_cast<int>(cx) - frame / 2, static_cast<int>(cy) - frame / 2, &clip);
		renderer.setEffect(nullptr);
	}
	// The flash fills the screen
	if (t >= static_cast<float>(BattleEvolution::Flash)) {
		const auto f = t < static_cast<float>(BattleEvolution::Reveal) ? clamp01((t - static_cast<float>(BattleEvolution::Flash)) / 250.F) :
			1.F - clamp01((t - static_cast<float>(BattleEvolution::Reveal)) / 700.F);
		canvas.fill(Theme::color("white", byte(255.F * f)), ska::Rectangle{ 0, 0, screen.x, screen.y });
	}
}
