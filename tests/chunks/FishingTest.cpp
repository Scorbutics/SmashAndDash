#include <doctest.h>
#include "Game/Gameplay/World/Fishing.h"

namespace {
	// Steps of 16 ms until the phase changes (at most "limit" ms)
	unsigned int Until(fishing::Line& line, fishing::Phase phase, unsigned int limit = 20000) {
		auto spent = 0u;
		while (line.phase() != phase && spent < limit) {
			line.update(16, false, false);
			spent += 16;
		}
		return spent;
	}

	fishing::Plan Bites(unsigned int at = 3000) {
		auto plan = fishing::Plan{};
		plan.species = 129;
		plan.nibbles = { 1000, 2000 };
		plan.bite = at;
		plan.window = 700;
		return plan;
	}
}

TEST_CASE("[Fishing] the cast : the rod back, swung, the float flies in an arc and lands with a ring ; the keys wait meanwhile") {
	auto line = fishing::Line{ Bites() };
	CHECK(line.pose() == fishing::Pose::WindUp);
	CHECK(line.flight() == 0.F);
	line.update(200, true, true);
	CHECK(line.phase() == fishing::Phase::Cast);
	line.update(300, false, false);
	CHECK(line.pose() == fishing::Pose::Cast);
	CHECK(line.flight() > 0.F);
	CHECK(line.height() > 0.F);
	CHECK(Until(line, fishing::Phase::Wait) <= fishing::CastTime);
	CHECK(line.flight() == 1.F);
	CHECK(line.height() == 0.F);
	REQUIRE(line.splashes().size() == 1);
	CHECK(line.splashes()[0].strength == 1.F);
}

TEST_CASE("[Fishing] nibbles dip the float ; the bite pulls it under with a '!' ; struck in time, the Pokemon leaps out") {
	auto line = fishing::Line{ Bites() };
	Until(line, fishing::Phase::Wait);
	CHECK(line.dip() < 0.2F);
	CHECK(line.mark() < 0);
	auto deepest = 0.F;
	// (A ring for each nibble)
	auto rings = 0;
	auto last = line.splashes().back().at;
	while (line.age() < 2400) {
		line.update(16, false, false);
		deepest = std::max(deepest, line.dip());
		if (!line.splashes().empty() && line.splashes().back().at != last) {
			rings++;
			last = line.splashes().back().at;
			CHECK(line.splashes().back().strength < 0.5F);
		}
	}
	CHECK(deepest > 0.3F);
	CHECK(deepest < 0.6F);
	CHECK(rings == 2);
	Until(line, fishing::Phase::Bite);
	line.update(100, false, false);
	CHECK(line.dip() > 0.6F);
	CHECK(line.mark() >= 0);
	CHECK(line.pose() == fishing::Pose::Bite);
	line.update(16, true, false);
	CHECK(line.phase() == fishing::Phase::Leap);
	CHECK(line.outcome() == fishing::Outcome::Hooked);
	CHECK(line.pose() == fishing::Pose::Strike);
	CHECK(line.leap() < 0.F);
	line.update(fishing::LeapOut + 400, false, false);
	CHECK(line.leap() > 0.F);
	CHECK(line.leapHeight() > 0.F);
	CHECK(Until(line, fishing::Phase::Done) <= fishing::LeapTime);
	CHECK(line.outcome() == fishing::Outcome::Hooked);
}

TEST_CASE("[Fishing] too early, too late, nothing, given up : the line reeled in") {
	SUBCASE("struck before the bite (a nibble)") {
		auto line = fishing::Line{ Bites() };
		Until(line, fishing::Phase::Wait);
		line.update(1000, false, false);
		line.update(16, true, false);
		CHECK(line.phase() == fishing::Phase::Reel);
		CHECK(line.outcome() == fishing::Outcome::Early);
		CHECK(line.pose() == fishing::Pose::Reel);
		line.update(fishing::ReelTime / 2, false, false);
		CHECK(line.flight() < 1.F);
		CHECK(Until(line, fishing::Phase::Done) <= fishing::ReelTime);
		CHECK(line.outcome() == fishing::Outcome::Early);
	}
	SUBCASE("the moment lost") {
		auto line = fishing::Line{ Bites() };
		Until(line, fishing::Phase::Bite);
		const auto waited = Until(line, fishing::Phase::Reel);
		CHECK(waited >= 680);
		CHECK(waited <= 720);
		CHECK(line.outcome() == fishing::Outcome::Late);
	}
	SUBCASE("nothing bites") {
		auto plan = fishing::Plan{};
		plan.bite = 5000;
		auto line = fishing::Line{ plan };
		Until(line, fishing::Phase::Wait);
		CHECK(Until(line, fishing::Phase::Reel) >= 4980);
		CHECK(line.outcome() == fishing::Outcome::Nothing);
	}
	SUBCASE("the back key") {
		auto line = fishing::Line{ Bites() };
		Until(line, fishing::Phase::Wait);
		line.update(16, false, true);
		CHECK(line.outcome() == fishing::Outcome::Cancel);
		Until(line, fishing::Phase::Done);
		CHECK(line.done());
	}
}

TEST_CASE("[Fishing] the same plan, the same line, whatever the steps") {
	auto a = fishing::Line{ Bites(2600) };
	auto b = fishing::Line{ Bites(2600) };
	for (auto t = 0; t < 400; t++) {
		a.update(10, false, false);
	}
	for (auto t = 0; t < 100; t++) {
		b.update(40, false, false);
	}
	CHECK(a.phase() == b.phase());
	CHECK(a.age() == b.age());
	CHECK(a.splashes().size() == b.splashes().size());
}
