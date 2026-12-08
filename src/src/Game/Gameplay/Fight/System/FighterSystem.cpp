#include "Game/__internalConfig/LoggerConfig.h"
#include "FighterSystem.h"
#include <algorithm>
#include "Core/Utils/TimeUtils.h"
#include <cmath>
#include "Core/Inputs/InputContextManager.h"
#include "Core/Utils/RectangleUtils.h"
#include "Physic/Space.h"
#include "Physic/Body.h"
#include "Physic/Vect.h"
#include "../../World/WorldState.h"
#include "../SkillsHolderComponent.h"
#include "../BattleRules.h"
#include "../BattleEffects.h"
#include "../SkillDescriptor.h"
#include "../../CustomEntityManager.h"

namespace {
	ska::Point<float> Normalized(ska::Point<float> vector) {
		const auto length = std::sqrt(vector.x * vector.x + vector.y * vector.y);
		return length < 0.001F ? ska::Point<float>{} : ska::Point<float>{ vector.x / length, vector.y / length };
	}

	unsigned int Decrease(unsigned int value, unsigned int amount) {
		return value > amount ? value - amount : 0;
	}

	float Ease(float progress) {
		return 1.F - (1.F - progress) * (1.F - progress);
	}
}

FighterSystem::FighterSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, WorldState& ws, BattleStage& stage) :
	OfFighters(em),
	SubObserver<ska::InputKeyEvent>(std::bind(&FighterSystem::onKeyInputEvent, this, std::placeholders::_1), ged),
	m_entities(em),
	m_worldState(ws),
	m_stage(stage) {
}

bool FighterSystem::spreading(ska::EntityId opponent) {
	if (!m_entities.hasComponent<FighterComponent>(opponent) || !m_entities.hasComponent<SkillsHolderComponent>(opponent)) {
		return false;
	}
	const auto pending = m_entities.getComponent<FighterComponent>(opponent).pendingSkill;
	if (pending < 0) {
		return false;
	}
	const auto kind = m_entities.getComponent<SkillsHolderComponent>(opponent).skills[static_cast<std::size_t>(pending)].kind;
	return kind == SkillKind::Area || kind == SkillKind::Contact;
}

bool FighterSystem::onKeyInputEvent(ska::InputKeyEvent& event) {
	m_receivedToggles |= event.icm.getToggles();
	m_received = true;
	// The dodge (the jump key)
	// (Not the key of a choice of the trainer : BondSystem, SwitchSystem)
	if (event.icm.getActions()[ska::Jump] && !m_stage.choosing()) {
		m_dodgeKey = true;
	}
	return true;
}

ska::Point<float> FighterSystem::keysDirection() const {
	auto direction = ska::Point<float>{};
	if (m_toggles[ska::MoveUp]) direction.y -= 1.F;
	if (m_toggles[ska::MoveDown]) direction.y += 1.F;
	if (m_toggles[ska::MoveLeft]) direction.x -= 1.F;
	if (m_toggles[ska::MoveRight]) direction.x += 1.F;
	return Normalized(direction);
}

void FighterSystem::setVelocity(ska::EntityId entity, ska::Point<float> velocity) {
	// The physics bodies take the velocity at once (no acceleration, no sliding) : the control body too (its force)
	auto& force = m_componentAccessor.get<ska::ForceComponent>(entity);
	force.x = velocity.x / 10.F;
	force.y = velocity.y / 10.F;
	if (m_entities.hasComponent<ska::cp::HitboxComponent>(entity)) {
		const auto& body = m_entities.getComponent<ska::cp::HitboxComponent>(entity);
		auto& space = m_worldState.getSpace();
		const auto vector = ska::cp::Vect{ velocity.x, velocity.y };
		space.getBody(body.bodyIndex).setVelocity(vector);
		space.getBody(body.controlBodyIndex).setVelocity(vector);
	}
}

void FighterSystem::face(ska::EntityId entity, ska::Point<float> direction) {
	auto& animation = m_componentAccessor.get<ska::AnimationComponent>(entity);
	animation.state = ska::RectangleUtils::getDirectionFromPos(ska::Point<int>{}, ska::Point<int>{ static_cast<int>(direction.x * 100.F), static_cast<int>(direction.y * 100.F) });
}

void FighterSystem::tickTimers(ska::EntityId entity, FighterComponent& fighter, unsigned int delta, unsigned int ellapsedTime) {
	fighter.stun = Decrease(fighter.stun, delta);
	fighter.flinchGuard = Decrease(fighter.flinchGuard, delta);
	fighter.bondTime = Decrease(fighter.bondTime, delta);
	fighter.armored = fighter.armored && fighter.bondTime > 0;
	fighter.release = Decrease(fighter.release, delta);
	fighter.flash = Decrease(fighter.flash, ellapsedTime);
	fighter.guard = Decrease(fighter.guard, delta);
	fighter.riposte = Decrease(fighter.riposte, delta);
	fighter.endure = Decrease(fighter.endure, delta);
	fighter.mist = Decrease(fighter.mist, delta);
	fighter.safeguard = Decrease(fighter.safeguard, delta);
	if (fighter.dashAge < FighterComponent::NoDash) {
		fighter.dashAge += delta;
	}
	const auto dashed = fighter.dash > 0;
	fighter.dashRecovery = Decrease(fighter.dashRecovery, delta);
	fighter.dash = Decrease(fighter.dash, delta);
	if (dashed && fighter.dash == 0) {
		fighter.dashRecovery = m_stage.dodge.recovery;
	}
	// Its souffle comes back, a pip at a time
	if (fighter.spentPips > 0) {
		fighter.pipRefill += delta;
		if (fighter.pipRefill >= m_stage.dodge.refill) {
			fighter.pipRefill = 0;
			fighter.spentPips--;
		}
	}
	fighter.invulnerable = Decrease(fighter.invulnerable, delta);
	fighter.dashCooldown = Decrease(fighter.dashCooldown, delta);
	updateEffects(entity, fighter, delta);
}

// Its middle, out of the walls it was pushed into
ska::Point<float> FighterSystem::keepOutOfWalls(ska::EntityId entity, FighterComponent& fighter) {
	auto position = center(entity);

	// Never inside a wall : only the outline of a wall stops the bodies, a fast push (a hit, a dash) can cross it
	const auto& world = m_worldState.getWorld();
	const auto& positionComponent = m_componentAccessor.get<ska::PositionComponent>(entity);
	// Its center in a solid part of a tile (the walls are the solid cells of the tiles : Tile::mask)
	const auto inWall = position.x >= 0.F && position.y >= 0.F && world.getCollisionProfile().solidAt(1, static_cast<int>(position.x), static_cast<int>(position.y));
	if (inWall) {
		if (fighter.hasLastFree) {
			CustomEntityManager::place(m_entities, m_worldState.getSpace(), entity, fighter.lastFree);
			fighter.knockback = {};
			fighter.dash = 0;
			// A dash of a skill stops there
			if (fighter.dashAttack.moving()) {
				fighter.dashAttack.left = 0;
			}
			position = center(entity);
		}
	} else {
		fighter.lastFree = ska::Point<float>{ static_cast<float>(positionComponent.x), static_cast<float>(positionComponent.y) };
		fighter.hasLastFree = true;
	}
	return position;
}

void FighterSystem::watchFleeing(FighterComponent& fighter, ska::Point<float> position, ska::Point<float> keys, bool canMove, unsigned int ellapsedTime) {
	const auto fighting = m_stage.phase() == BattlePhase::Fight;
	const auto& arena = m_stage.arena;
	const auto inside = position.x >= arena.x && position.x <= arena.x + arena.w && position.y >= arena.y && position.y <= arena.y + arena.h;
	const auto walking = canMove && (keys.x != 0.F || keys.y != 0.F);
	// Leaving the arena : the player flees a wild chromis. Walking out (a key held), not pushed out by a hit
	if (fighter.player && !fighter.controlledByAI && m_stage.canFlee) {
		fighter.outside = inside || !fighting ? 0 : (walking ? fighter.outside + ellapsedTime : fighter.outside);
	}
	// (No fleeing : walking out against its edge, it is told)
	fighter.heldIn = fighter.heldIn > ellapsedTime ? fighter.heldIn - ellapsedTime : 0;
	if (fighter.player && !fighter.controlledByAI && !m_stage.canFlee && fighting && walking) {
		constexpr auto Edge = 40.F;
		const auto out = (keys.x < 0.F && position.x < arena.x + Edge) || (keys.x > 0.F && position.x > arena.x + arena.w - Edge) ||
			(keys.y < 0.F && position.y < arena.y + Edge) || (keys.y > 0.F && position.y > arena.y + arena.h - Edge);
		if (out) {
			if (fighter.heldIn == 0) {
				SLOG(ska::LogLevel::Info) << "Battle : the player cannot flee this one";
			}
			fighter.heldIn = 1200;
		}
	}
}

// The way it walks : the keys or its intent, around what holds it, back into the arena
ska::Point<float> FighterSystem::chooseMove(FighterComponent& fighter, ska::Point<float> position, ska::Point<float> toOpponent, ska::Point<float> keys, bool canMove, unsigned int delta) {
	const auto fighting = m_stage.phase() == BattlePhase::Fight;
	const auto& arena = m_stage.arena;
	const auto inside = position.x >= arena.x && position.x <= arena.x + arena.w && position.y >= arena.y && position.y <= arena.y + arena.h;
	const auto walking = canMove && (keys.x != 0.F || keys.y != 0.F);
	auto move = ska::Point<float>{};
	if (canMove) {
		if (!fighter.controlledByAI) {
			// The keys move the chromis of the player ; a wild chromis without its AI (SAD_BATTLE_PASSIVE) stays
			move = fighter.player ? keysDirection() : ska::Point<float>{};
		} else {
			switch (fighter.intent) {
			case FighterIntent::Approach: move = toOpponent; break;
			case FighterIntent::Retreat: move = ska::Point<float>{ -toOpponent.x, -toOpponent.y }; break;
			// Around the opponent, slowly closer
			case FighterIntent::SidestepLeft: move = Normalized(ska::Point<float>{ -toOpponent.y + toOpponent.x * 0.2F, toOpponent.x + toOpponent.y * 0.2F }); break;
			case FighterIntent::SidestepRight: move = Normalized(ska::Point<float>{ toOpponent.y + toOpponent.x * 0.2F, -toOpponent.x + toOpponent.y * 0.2F }); break;
			default: break;
			}
		}
	}

	// The AI does not get there (a tree, a wall between them) : it goes aside a moment, then on the other side, longer each time (no dice : a
	// replay stays the same)
	if (canMove && fighter.controlledByAI) {
		constexpr auto Stuck = 450U, First = 350U, Longer = 220U;
		constexpr auto Moved = 14.F;
		if (fighter.detour > 0) {
			fighter.detour = Decrease(fighter.detour, delta);
			const auto side = fighter.detours % 2 == 0 ? 1.F : -1.F;
			move = Normalized(ska::Point<float>{ -toOpponent.y * side - toOpponent.x * 0.25F, toOpponent.x * side - toOpponent.y * 0.25F });
			fighter.held = 0;
			fighter.heldAt = position;
		} else if (fighter.intent != FighterIntent::Approach || std::hypot(position.x - fighter.heldAt.x, position.y - fighter.heldAt.y) > Moved) {
			fighter.held = 0;
			fighter.heldAt = position;
		} else {
			fighter.held += delta;
			if (fighter.held >= Stuck) {
				fighter.detours++;
				fighter.detour = First + Longer * static_cast<unsigned int>(std::min(fighter.detours, 8));
				fighter.held = 0;
			}
		}
	}

	// The AI (and a player that cannot flee) stays in the arena : near an edge, it goes back inside. A player pushed out
	// of it (by a hit) that does not walk goes back inside too
	if (fighting && (fighter.controlledByAI || !m_stage.canFlee || (!inside && !walking))) {
		const auto margin = 36.F;
		auto inward = ska::Point<float>{};
		if (position.x < arena.x + margin) inward.x = 1.F;
		if (position.x > arena.x + arena.w - margin) inward.x = -1.F;
		if (position.y < arena.y + margin) inward.y = 1.F;
		if (position.y > arena.y + arena.h - margin) inward.y = -1.F;
		if ((inward.x != 0.F || inward.y != 0.F) && (canMove || !inside)) {
			move = Normalized(ska::Point<float>{ move.x + inward.x * 1.5F, move.y + inward.y * 1.5F });
		}
	}
	return move;
}

void FighterSystem::dodge(ska::EntityId entity, FighterComponent& fighter, ska::Point<float> toOpponent, bool canMove, float scale, ska::Point<float>& velocity) {
	// The dodge : a short dash (the keys, or away from the opponent ; the AI goes aside, away from what spreads around)
	const auto wantsDodge = fighter.controlledByAI ? fighter.dodgeRequested : (fighter.player && m_dodgeKey);
	if (fighter.player && !fighter.controlledByAI) {
		m_dodgeKey = false;
	}
	fighter.dodgeRequested = false;
	if (wantsDodge && canMove && fighter.dashCooldown == 0 && fighter.spentPips < m_stage.dodge.pips) {
		auto direction = fighter.controlledByAI ? ska::Point<float>{} : keysDirection();
		if (direction.x == 0.F && direction.y == 0.F) {
			const auto side = (entity % 2 == 0) ? 1.F : -1.F;
			direction = fighter.controlledByAI && !spreading(fighter.opponent) ? Normalized(ska::Point<float>{ -toOpponent.y * side - toOpponent.x * 0.3F, toOpponent.x * side - toOpponent.y * 0.3F }) : ska::Point<float>{ -toOpponent.x, -toOpponent.y };
		}
		// Where it was : what it would have been hit by there, it got out of
		const auto& from = m_componentAccessor.get<ska::PositionComponent>(entity);
		fighter.dashFrom = ska::Point<float>{ static_cast<float>(from.x), static_cast<float>(from.y) };
		fighter.dashAge = 0;
		fighter.slipped = false;
		fighter.dashDirection = direction;
		fighter.dash = m_stage.dodge.duration;
		fighter.invulnerable = m_stage.dodge.invulnerable;
		fighter.dashCooldown = m_stage.dodge.cooldown;
		fighter.spentPips++;
		m_stage.sound(BattleSound::Dash);
		SLOG(ska::LogLevel::Debug) << "Battle : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " dodges";
	}
	if (fighter.dash > 0) {
		const auto dashSpeed = static_cast<float>(m_stage.dodge.distance) * 1000.F / static_cast<float>(m_stage.dodge.duration);
		velocity = ska::Point<float>{ fighter.dashDirection.x * dashSpeed * scale, fighter.dashDirection.y * dashSpeed * scale };
	}
}

void FighterSystem::dashSkill(ska::EntityId entity, FighterComponent& fighter, ska::Point<float> position, ska::Point<float> toOpponent, float scale, unsigned int delta, ska::Point<float>& velocity) {
	// The dashes of a skill : aimed by the keys, else beside the opponent to place itself, at it to strike
	auto& attack = fighter.dashAttack;
	if (attack.aim) {
		attack.aim = false;
		auto direction = fighter.player && !fighter.controlledByAI ? keysDirection() : ska::Point<float>{};
		if (direction.x == 0.F && direction.y == 0.F) {
			const auto radians = attack.phase == DashAttack::Phase::Strike ? 0.F : static_cast<float>(attack.angle) * 3.14159265F / 180.F;
			const auto cosine = std::cos(radians);
			const auto sine = std::sin(radians);
			direction = ska::Point<float>{ toOpponent.x * cosine - toOpponent.y * sine, toOpponent.x * sine + toOpponent.y * cosine };
		}
		attack.direction = direction;
		fighter.attackDirection = direction;
	}
	if (attack.active()) {
		velocity = attack.moving() ? ska::Point<float>{ attack.direction.x * attack.speed * scale, attack.direction.y * attack.speed * scale } : ska::Point<float>{};
		attack.ghost = Decrease(attack.ghost, delta);
		if (attack.moving() && attack.ghost == 0 && delta > 0) {
			attack.ghost = GhostPeriod;
			auto mark = BattleMark{};
			mark.kind = BattleMark::Kind::Ghost;
			mark.position = position;
			mark.value = static_cast<int>(entity);
			// Under the ground : the earth it raises, no afterimage
			if (attack.style == DashStyle::Burrow && attack.phase == DashAttack::Phase::Move) {
				mark.kind = BattleMark::Kind::Trail;
				mark.position = center(entity);
				mark.value = BurrowDustSprite;
			}
			m_stage.mark(mark);
		}
	}
}

void FighterSystem::pushBack(FighterComponent& fighter, float scale, unsigned int delta, ska::Point<float>& velocity) {
	// Pushed back after a hit : the push slows down quickly
	if (std::abs(fighter.knockback.x) > 1.F || std::abs(fighter.knockback.y) > 1.F) {
		velocity.x += fighter.knockback.x * scale;
		velocity.y += fighter.knockback.y * scale;
		const auto decay = std::pow(0.8F, static_cast<float>(delta) / 20.F);
		fighter.knockback.x *= decay;
		fighter.knockback.y *= decay;
	} else {
		fighter.knockback = {};
	}
}

void FighterSystem::turn(ska::EntityId entity, FighterComponent& fighter, ska::Point<float> move, ska::Point<float> toOpponent) {
	// It faces its opponent : always during an attack (the direction it committed to), else when it does not walk
	if (m_stage.phase() == BattlePhase::Fight) {
		if (fighter.windUp > 0 || fighter.lunge > 0 || fighter.recovery > 0 || fighter.dashAttack.moving()) {
			face(entity, fighter.attackDirection);
		} else if (fighter.dashAttack.active() || (move.x == 0.F && move.y == 0.F)) {
			face(entity, toOpponent);
		}
	}
}

void FighterSystem::control(ska::EntityId entity, FighterComponent& fighter, unsigned int ellapsedTime) {
	const auto delta = m_stage.delta();
	tickTimers(entity, fighter, delta, ellapsedTime);

	const auto fighting = m_stage.phase() == BattlePhase::Fight;
	const auto canMove = fighting && !m_stage.frozen() && !fighter.busy();

	// The keys move the chromis of the player through this system (the InputSystem does not move it)
	auto* input = m_componentPossibleAccessor.get<ska::InputComponent>(entity);
	if (fighter.player && input != nullptr) {
		if (m_playerPower < 0.F) {
			m_playerPower = input->movePower;
		}
		input->movePower = 0.F;
	}

	if (m_stage.frozen()) {
		setVelocity(entity, {});
		return;
	}

	const auto position = keepOutOfWalls(entity, fighter);
	const auto toOpponent = Normalized(center(fighter.opponent) - position);
	// (The keys of the player, when it is played by them)
	const auto keys = fighter.player && !fighter.controlledByAI ? keysDirection() : ska::Point<float>{};
	watchFleeing(fighter, position, keys, canMove, ellapsedTime);
	const auto move = chooseMove(fighter, position, toOpponent, keys, canMove, delta);

	// The battle time can be slower (slow motion) ; the speed changes with its statistics, a paralysis slows it down
	const auto scale = ellapsedTime == 0 ? 0.F : static_cast<float>(delta) / static_cast<float>(ellapsedTime);
	const auto slowed = fighter.statusSpeed == 100 ? 1.F : static_cast<float>(fighter.statusSpeed) / 100.F;
	const auto walk = static_cast<float>(m_worldState.getBattleRules().walkSpeed(m_componentAccessor.get<BattleComponent>(entity).speed));
	const auto speed = walk * fighter.stageMultipliers[StatSpeed] * slowed * scale;
	auto velocity = ska::Point<float>{ move.x * speed, move.y * speed };

	dodge(entity, fighter, toOpponent, canMove, scale, velocity);
	dashSkill(entity, fighter, position, toOpponent, scale, delta, velocity);
	pushBack(fighter, scale, delta, velocity);
	setVelocity(entity, velocity);
	turn(entity, fighter, move, toOpponent);
}

void FighterSystem::draw(ska::EntityId entity, FighterComponent& fighter) {
	auto& effect = m_componentAccessor.get<ska::GraphicComponent>(entity).effect;
	effect = ska::RenderEffect{};

	// Recalled in its capture item : it turns red, flashes and shrinks into the light, then it is gone
	if (fighter.recall >= 0) {
		const auto progress = std::min(1.F, static_cast<float>(fighter.recall) / static_cast<float>(FighterComponent::RecallDuration));
		if (progress >= 1.F || fighter.knockedOut) {
			effect.alpha = 0;
			return;
		}
		effect.green = effect.blue = static_cast<unsigned char>(255.F * (1.F - 0.75F * std::min(1.F, progress * 3.F)));
		effect.flash = static_cast<unsigned char>(200.F * std::min(1.F, progress * 2.F));
		const auto shrink = progress < 0.35F ? 1.F : 1.F - (progress - 0.35F) / 0.65F;
		effect.scaleX = std::max(0.05F, shrink * (1.F - 0.3F * progress));
		effect.scaleY = std::max(0.05F, shrink);
		return;
	}

	// Out of its capture item : it grows out of the light, white, a little too big, then settles
	if (fighter.appear < FighterComponent::AppearDuration) {
		const auto progress = static_cast<float>(fighter.appear) / static_cast<float>(FighterComponent::AppearDuration);
		const auto grow = progress < 0.7F ? 0.15F + 1.0F * progress / 0.7F : 1.15F - 0.15F * (progress - 0.7F) / 0.3F;
		effect.scaleX = effect.scaleY = grow;
		effect.flash = static_cast<unsigned char>(255.F * std::max(0.F, 1.F - progress * 1.3F));
		return;
	}

	// K.O. : a flash, then it sinks and disappears
	if (fighter.knockedOut) {
		const auto time = fighter.knockedOutTime;
		if (time < 300) {
			effect.flash = static_cast<unsigned char>((time / 60) % 2 == 0 ? 255 : 120);
			return;
		}
		const auto progress = std::min(1.F, static_cast<float>(time - 300) / 1300.F);
		effect.alpha = static_cast<unsigned char>(255.F * (1.F - progress));
		effect.scaleX = 1.F + 0.25F * progress;
		effect.scaleY = 1.F - 0.7F * progress;
		effect.green = static_cast<unsigned char>(255.F * (1.F - 0.5F * progress));
		effect.blue = static_cast<unsigned char>(255.F * (1.F - 0.5F * progress));
		return;
	}

	// Its status colors it
	switch (fighter.status) {
	case FighterStatus::Poison: effect.red = 205; effect.green = 140; effect.blue = 255; break;
	case FighterStatus::Burn: effect.red = 255; effect.green = 165; effect.blue = 120; break;
	case FighterStatus::Paralysis: if ((m_time / 120) % 3 == 0) { effect.blue = 90; } break;
	case FighterStatus::Sleep: effect.red = 150; effect.green = 150; effect.blue = 210; break;
	case FighterStatus::Leech: effect.red = 170; effect.green = 255; effect.blue = 150; break;
	case FighterStatus::Freeze: effect.red = 150; effect.green = 215; effect.blue = 255; effect.flash = 60; break;
	case FighterStatus::Confusion: if ((m_time / 160) % 4 == 0) { effect.red = 230; effect.green = 170; } break;
	case FighterStatus::Bind: effect.red = 225; effect.green = 200; effect.blue = 170; break;
	default: break;
	}
	// A statistic just changed : it pulses red (up) or blue (down), as in the first games
	if (fighter.statChange > 0) {
		const auto pulse = 0.5F + 0.5F * std::sin(static_cast<float>(fighter.statChange) / 70.F);
		const auto strength = std::min(1.F, static_cast<float>(fighter.statChange) / 300.F) * (0.45F + 0.35F * pulse);
		const auto keep = static_cast<unsigned char>(255.F * (1.F - strength));
		if (fighter.statChangeUp) {
			effect.green = std::min(effect.green, keep);
			effect.blue = std::min(effect.blue, keep);
		} else {
			effect.red = std::min(effect.red, keep);
			effect.green = std::min(effect.green, static_cast<unsigned char>(255.F * (1.F - strength * 0.4F)));
		}
	}
	if (fighter.guard > 0) {
		// Protected : a blue glow
		effect.red = 160;
		effect.green = 210;
		effect.flash = static_cast<unsigned char>(90 + 60 * ((m_time / 90) % 2));
	}
	if (fighter.flash > 0) {
		effect.flash = static_cast<unsigned char>(255 * fighter.flash / FlashDuration);
	} else if (fighter.stun > 0 && (fighter.stun / 60) % 2 == 0) {
		// Stunned : it blinks
		effect.alpha = 70;
	}
	if (fighter.dash > 0) {
		// Dashing : light, stretched
		effect.alpha = 150;
		effect.scaleX = 1.F + 0.15F * std::abs(fighter.dashDirection.x);
		effect.scaleY = 1.F + 0.15F * std::abs(fighter.dashDirection.y);
	}

	const auto& attack = fighter.dashAttack;
	if (attack.style == DashStyle::Burrow && (attack.phase == DashAttack::Phase::Move || attack.phase == DashAttack::Phase::Wait)) {
		// Under the ground : not seen
		effect.alpha = 0;
	} else if (attack.moving()) {
		const auto progress = attack.length == 0 ? 1.F : 1.F - static_cast<float>(attack.left) / static_cast<float>(attack.length);
		// A dash of a skill : stretched along it ; a jump : in an arc ; a spin : it turns ; out of the ground : it springs up
		effect.scaleX = 1.F + 0.25F * std::abs(attack.direction.x);
		effect.scaleY = 1.F + 0.25F * std::abs(attack.direction.y);
		if (attack.style == DashStyle::Leap) {
			effect.offsetY -= static_cast<int>(std::sin(progress * 3.14159265F) * 40.F);
		} else if (attack.style == DashStyle::Roll) {
			effect.scaleX = std::max(0.15F, std::abs(std::cos(progress * 3.14159265F * 3.F)));
			effect.scaleY = 0.9F;
		} else if (attack.style == DashStyle::Burrow) {
			effect.offsetY -= static_cast<int>(std::sin(progress * 3.14159265F) * 24.F);
		}
	}

	const auto& direction = fighter.attackDirection;
	if (fighter.windUp > 0 && fighter.windUpDuration > 0) {
		// The startup : it crouches and steps back a little (a contact skill takes its run-up)
		const auto progress = Ease(1.F - static_cast<float>(fighter.windUp) / static_cast<float>(fighter.windUpDuration));
		effect.scaleX = 1.F + 0.18F * progress;
		effect.scaleY = 1.F - 0.15F * progress;
		const auto back = (fighter.contactAttack ? 10.F : 4.F) * progress;
		effect.offsetX = static_cast<int>(-direction.x * back);
		effect.offsetY = static_cast<int>(-direction.y * back);
	} else if (fighter.lunge > 0) {
		// The headbutt : it lunges forward, stretched
		// (Several hits : a lunge each)
		const auto progress = 1.F - static_cast<float>((fighter.lunge - 1) % 140 + 1) / 140.F;
		const auto forward = 30.F * std::sin(std::min(1.F, progress * 1.6F) * 1.5708F);
		effect.offsetX = static_cast<int>(direction.x * forward);
		effect.offsetY = static_cast<int>(direction.y * forward);
		effect.scaleX = 1.F - 0.1F * std::abs(direction.y) + 0.12F * std::abs(direction.x);
		effect.scaleY = 1.F + 0.14F * std::abs(direction.y) - 0.06F * std::abs(direction.x);
	} else if (fighter.recovery > 0 && fighter.recoveryDuration > 0 && fighter.contactAttack) {
		// The recovery : it comes back where it stands
		const auto progress = static_cast<float>(fighter.recovery) / static_cast<float>(fighter.recoveryDuration);
		const auto forward = 30.F * Ease(progress);
		effect.offsetX = static_cast<int>(direction.x * forward);
		effect.offsetY = static_cast<int>(direction.y * forward);
	} else if (fighter.release > 0) {
		// A projectile goes : stretched
		const auto progress = static_cast<float>(fighter.release) / static_cast<float>(ReleaseDuration);
		effect.scaleX = 1.F - 0.12F * progress;
		effect.scaleY = 1.F + 0.16F * progress;
	}
	// Over the water : it hovers
	if (fighter.hovers) {
		effect.offsetY -= 12 + static_cast<int>(std::lround(3.F * std::sin(static_cast<float>(ska::TimeUtils::getTicks()) / 220.F)));
	}
}

void FighterSystem::updateEffects(ska::EntityId entity, FighterComponent& fighter, unsigned int delta) {
	// The changes of its statistics end
	for (std::size_t stat = 0; stat < fighter.stages.size(); stat++) {
		if (fighter.stageTime[stat] > 0) {
			fighter.stageTime[stat] = Decrease(fighter.stageTime[stat], delta);
			if (fighter.stageTime[stat] == 0) {
				fighter.stages[stat] = 0;
				fighter.stageMultipliers[stat] = 1.F;
			}
		}
	}
	// Rooted (Racines) : a little healed every period (rules.miniska rootHeal)
	if (fighter.root > 0 && delta > 0) {
		fighter.root = Decrease(fighter.root, delta);
		fighter.rootTick = Decrease(fighter.rootTick, delta);
		auto& bc = m_componentAccessor.get<BattleComponent>(entity);
		if (fighter.rootTick == 0 && bc.hp > 0 && !fighter.knockedOut) {
			fighter.rootTick = FighterComponent::RootPeriod;
			const auto gain = std::min(m_worldState.getBattleRules().rootHeal(bc.maxHp), bc.maxHp - bc.hp);
			if (gain > 0) {
				bc.hp += gain;
				SLOG(ska::LogLevel::Debug) << "Battle : " << (fighter.player ? "the chromis of the player" : "a wild chromis") << " rooted heals " << gain << ", " << bc.hp << " / " << bc.maxHp;
				MarkText(m_entities, m_stage, entity, m_worldState.getBattleRules().mark("heal", gain), 0);
			}
		}
	}
	if (fighter.status == FighterStatus::None) {
		return;
	}
	// Its status hurts it over time (the rules of its status, asked when it landed : poison, burn, leech heals the one
	// who gave it)
	const auto hurts = fighter.statusTickPeriod > 0 && fighter.statusDamage > 0;
	if (hurts && delta > 0) {
		fighter.statusTick = Decrease(fighter.statusTick, delta);
		if (fighter.statusTick == 0) {
			fighter.statusTick = fighter.statusTickPeriod;
			auto& bc = m_componentAccessor.get<BattleComponent>(entity);
			const auto damage = fighter.statusDamage;
			bc.hp -= damage;
			auto mark = BattleMark{};
			mark.kind = BattleMark::Kind::Damage;
			mark.position = center(entity);
			mark.value = damage;
			mark.onPlayer = fighter.player;
			m_stage.mark(mark);
			fighter.hpDelay = 300;
			fighter.statusBurst = std::max(fighter.statusBurst, FighterComponent::StatusBurstDuration / 2);
			if (fighter.statusLeech && m_entities.hasComponent<BattleComponent>(fighter.statusSource)) {
				auto& source = m_entities.getComponent<BattleComponent>(fighter.statusSource);
				if (source.hp > 0) {
					source.hp = std::min(source.maxHp, source.hp + damage);
				}
			}
		}
	}
	fighter.statusTime = Decrease(fighter.statusTime, delta);
	if (fighter.statusTime == 0) {
		fighter.clearStatus();
	}
}

void FighterSystem::refresh(unsigned int ellapsedTime) {
	m_time += ellapsedTime;
	if (m_received) {
		m_toggles = m_receivedToggles;
		m_receivedToggles.reset();
		m_received = false;
	}

	const auto& processed = getEntities();
	// The battle is over : the keys move the chromis again (its input goes back to the trainer)
	if (m_stage.phase() == BattlePhase::Over && m_playerPower >= 0.F) {
		auto* input = m_componentPossibleAccessor.get<ska::InputComponent>(m_stage.player);
		if (input != nullptr) {
			input->movePower = m_playerPower;
		}
	}
	for (const auto entity : processed) {
		auto& fighter = m_componentAccessor.get<FighterComponent>(entity);
		// Without an opponent (gone) it does not move, but it is still drawn : its animations go on (coming out of a
		// capture item, going in it), else its drawing would stay as it was (ex : a few pixels, shrunk in a capture item)
		const auto hasOpponent = processed.find(fighter.opponent) != processed.end();
		// Coming out of its capture item, going back in it : real time (the hit stops do not hold them)
		if (fighter.appear < FighterComponent::AppearDuration) {
			fighter.appear = std::min(FighterComponent::AppearDuration, fighter.appear + ellapsedTime);
		}
		// The animations of a change of statistics, of a status : real time (shown during a clash too)
		fighter.statChange = Decrease(fighter.statChange, ellapsedTime);
		fighter.statusBurst = Decrease(fighter.statusBurst, ellapsedTime);
		if (fighter.recall >= 0 && fighter.recall < FighterComponent::RecallDuration) {
			fighter.recall = std::min(FighterComponent::RecallDuration, fighter.recall + static_cast<int>(ellapsedTime));
		}
		if (fighter.knockedOut) {
			// It does not fight anymore : it stops where it is, and sinks (draw)
			fighter.knockedOutTime += ellapsedTime;
			if (m_stage.phase() != BattlePhase::Over) {
				setVelocity(entity, {});
			}
		} else if (m_stage.phase() == BattlePhase::Outro) {
			// The battle is over : everybody stands still
			setVelocity(entity, {});
		} else if (hasOpponent && m_stage.phase() != BattlePhase::Intro && m_stage.phase() != BattlePhase::Over) {
			control(entity, fighter, ellapsedTime);
		}
		draw(entity, fighter);
	}
}
