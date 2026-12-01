#include <doctest.h>
#include <algorithm>
#include <cmath>
#include "Game/Gameplay/World/Chunks/RoofBolts.h"

using chunks::RoofBolts;

namespace {
	struct Played {
		int time = 0, hits = 0, greatHits = 0, missed = 0;
		bool done = false;
	};

	// A player of that speed (blocks a second) : it goes to the socket the great bolt comes to, plants, goes out of its ring ; it looks at
	// what falls on it "reacts" ms after it is announced (a large number : never)
	Played Play(const RoofBolts::Act act, const unsigned int seed, const float speed, const int reacts, const int until) {
		constexpr auto Step = 20;
		auto bolts = RoofBolts{};
		bolts.begin(act, seed);
		auto x = 8.5F, y = 6.75F;
		auto result = Played{};
		auto thinks = 0;
		while (result.time < until && !bolts.done()) {
			result.time += Step;
			auto tx = x, ty = y;
			const auto target = bolts.target();
			thinks = target >= 0 && !bolts.planted() ? thinks + Step : 0;
			if (target >= 0) {
				const auto [sx, sy] = RoofBolts::Sockets()[static_cast<std::size_t>(target)];
				const auto cx = static_cast<float>(sx) + 0.5F, cy = static_cast<float>(sy) + 0.75F;
				if (bolts.planted()) {
					// (Away from it, to the middle)
					const auto far = std::hypot(x - cx, y - cy);
					if (far < RoofBolts::GreatTouched + 0.3F) {
						tx = x + (8.5F - cx);
						ty = y + (5.5F - cy);
					}
				} else if (thinks > 350) {
					tx = cx;
					ty = cy;
					if (std::hypot(x - cx, y - cy) < 1.1F) {
						bolts.plant(target);
					}
				}
			}
			for (const auto& b : bolts.bolts()) {
				if (b.socket < 0 && !b.fallen && b.age > reacts && std::hypot(b.x - x, b.y - y) < RoofBolts::Touched + 0.15F && tx == x && ty == y) {
					// (Off it, the way it already goes ; from an edge, towards the middle)
					const auto side = x > 11.F ? -1.F : x < 6.F ? 1.F : x >= b.x ? 1.F : -1.F;
					tx = x + side * 2.F;
				}
			}
			const auto far = std::hypot(tx - x, ty - y);
			const auto step = speed * Step / 1000.F;
			if (far > 0.01F) {
				x += (tx - x) / far * std::min(step, far);
				y += (ty - y) / far * std::min(step, far);
			}
			const auto events = bolts.update(Step, x, y);
			result.hits += events.hit ? 1 : 0;
			result.greatHits += events.greatHit ? 1 : 0;
			result.missed += events.missed ? 1 : 0;
		}
		result.done = bolts.done();
		return result;
	}
}

TEST_CASE("The roof : the waves can be walked through") {
	auto hits = 0, still = 0;
	for (auto seed = 1U; seed <= 200U; seed++) {
		hits += Play(RoofBolts::Act::Waves, seed, 4.F, 350, 30000).hits;
		still += Play(RoofBolts::Act::Waves, seed, 0.F, 100000, 30000).hits;
	}
	// (Who looks is hardly touched, who stays is : in 30 s)
	MESSAGE("in 30 s : ", hits / 200.0, " hits, standing still ", still / 200.0);
	CHECK(hits < 400);
	CHECK(still > 1000);
}

TEST_CASE("The roof : the great bolts can be grounded, from anywhere, and left in time") {
	auto time = 0, hits = 0, great = 0, missed = 0;
	for (auto seed = 1U; seed <= 300U; seed++) {
		const auto played = Play(RoofBolts::Act::Grounding, seed, 4.F, 350, 120000);
		CHECK(played.done);
		time += played.time;
		hits += played.hits;
		great += played.greatHits;
		missed += played.missed;
	}
	MESSAGE("grounded in ", time / 300.0, " ms, hits ", hits / 300.0, ", great hits ", great / 300.0, ", missed ", missed / 300.0);
	CHECK(missed < 30);
	CHECK(great < 30);
	// Who does nothing : never over, hurt
	const auto nothing = Play(RoofBolts::Act::Grounding, 5, 0.F, 100000, 40000);
	CHECK(nothing.done == false);
	CHECK(nothing.hits > 4);
}

TEST_CASE("The roof : the same dice, the same bolts ; the rod only where the bolt comes, once") {
	CHECK(Play(RoofBolts::Act::Grounding, 9, 4.F, 350, 60000).time == Play(RoofBolts::Act::Grounding, 9, 4.F, 350, 60000).time);
	auto bolts = RoofBolts{};
	bolts.begin(RoofBolts::Act::Grounding, 3);
	CHECK(bolts.plant(0) == false);
	while (bolts.target() < 0) {
		bolts.update(20, 8.F, 6.F);
	}
	const auto target = bolts.target();
	CHECK(bolts.plant((target + 1) % 5) == false);
	CHECK(bolts.plant(target));
	CHECK(bolts.plant(target) == false);
}
