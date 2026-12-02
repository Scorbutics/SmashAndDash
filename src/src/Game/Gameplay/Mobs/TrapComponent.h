#pragma once
#include <algorithm>
#include <cmath>
#include "Core/ECS/Component.h"
#include "Core/Point.h"

// A trap of a room (Levels/trap.miniska ; TrapSystem) : on its block, in turns (asleep, about to spring, out), or gliding
// between two blocks, always out. A drawing : nothing blocks. Its times come from its own age (ms) : pure functions, what it
// will be is known (Gameplay/Dev/Walker waits for it as a player does)
struct TrapComponent {
	enum class State { Asleep = 0, Soon = 1, Out = 2 };
	// The blocks it glides between (the same one : it stays there)
	ska::Point<int> from, to;
	// Staying : a turn, out at its end during "out" ms, announced "soon" ms before. Gliding : a way and back
	unsigned int period = 2400;
	unsigned int out = 800;
	unsigned int soon = 600;
	unsigned int age = 0;
	// A pit in the dark (Levels/puzzles/flash) : always there, seen during "soon" ms of each turn only
	bool hidden = false;
	// Who it touches is put back on safe ground, and hurt (Levels/trap.miniska) ; false : only put back (a gap of bare paper : Levels/croquis)
	bool hurts = true;

	bool glides() const { return from.x != to.x || from.y != to.y; }

	State stateIn(unsigned int later) const {
		if (hidden) {
			return State::Out;
		}
		if (glides()) {
			return State::Out;
		}
		const auto t = (age + later) % period;
		return t >= period - out ? State::Out : t + soon >= period - out ? State::Soon : State::Asleep;
	}

	// How it is drawn
	State shownIn(unsigned int later) const {
		return !hidden ? stateIn(later) : (age + later) % period + soon >= period ? State::Soon : State::Asleep;
	}

	// In blocks
	ska::Point<float> positionIn(unsigned int later) const {
		const auto t = static_cast<float>((age + later) % period) / static_cast<float>(period);
		// (Slower at both ends)
		const auto k = 0.5F - 0.5F * std::cos(t * 2.F * 3.14159265F);
		return { static_cast<float>(from.x) + static_cast<float>(to.x - from.x) * (glides() ? k : 0.F), static_cast<float>(from.y) + static_cast<float>(to.y - from.y) * (glides() ? k : 0.F) };
	}

	// It hurts who stands there (in blocks)
	bool touches(ska::Point<float> who, unsigned int later) const {
		const auto Reach = hidden ? 0.4F : 0.58F;
		const auto at = positionIn(later);
		return stateIn(later) == State::Out && std::abs(who.x - at.x) < Reach && std::abs(who.y - at.y) < Reach;
	}
	// A drawing of the floor (a slab of the charge) : it never springs
	bool harmless() const { return !hidden && !glides() && out == 0; }
	// It can be there, sooner or later
	bool covers(ska::Point<int> block) const {
		return !harmless() && block.x >= std::min(from.x, to.x) && block.x <= std::max(from.x, to.x) && block.y >= std::min(from.y, to.y) && block.y <= std::max(from.y, to.y);
	}
};

SKA_DECLARE_COMPONENT(TrapComponent);
