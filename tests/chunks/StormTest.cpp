#include <doctest.h>
#include <cmath>
#include "Game/Gameplay/World/Chunks/Painted.h"
#include "Game/Gameplay/World/Chunks/StormDrain.h"
#include "Game/Gameplay/World/Chunks/StormPath.h"
#include "Game/Gameplay/World/Generation/Infinite.h"

using chunks::StormPath;

TEST_CASE("[Storm] it is announced, crosses, dies away") {
	const auto storm = StormPath::Towards(10000.F, 9900.F, 3.F, 4.F, 500000);
	// Out of its reach when it is announced, its edge there 2 minutes after
	CHECK(StormPath::Ring(storm.distance(10000.F, 9900.F, 500000)) == 0);
	CHECK(storm.distance(10000.F, 9900.F, 500000 + StormPath::Warning) == doctest::Approx(StormPath::Edge));
	auto heart = false;
	for (auto t = 500000LL; storm.alive(t); t += 1000) {
		heart = heart || StormPath::Ring(storm.distance(10000.F, 9900.F, t)) == 3;
	}
	CHECK(heart);
	const auto last = 500000 + StormPath::Warning + StormPath::Crossing;
	CHECK(storm.alive(last - 1));
	CHECK(!storm.alive(last));
	CHECK(storm.strength(last - 1) < 0.01F);
	CHECK(StormPath::Ring(storm.distance(10000.F, 9900.F, last - 1)) == 0);
	// Called : at once
	const auto called = StormPath::Towards(10000.F, 9900.F, 1.F, 0.F, 500000, 0);
	CHECK(called.distance(10000.F, 9900.F, 500000) == doctest::Approx(StormPath::Edge));
}

TEST_CASE("[Storm] the nearer its heart, the less is seen") {
	CHECK(StormPath::Sight(0.F) == 3.F);
	CHECK(StormPath::Sight(15.F) == 6.F);
	CHECK(StormPath::Sight(25.F) == 10.F);
	CHECK(StormPath::Fog(0.F) == 1.F);
	CHECK(StormPath::Fog(40.F) == 0.F);
	for (auto d = 0.F; d < 40.F; d += 0.5F) {
		CHECK(StormPath::Sight(d) <= StormPath::Sight(d + 0.5F));
		CHECK(std::abs(StormPath::Sight(d) - StormPath::Sight(d + 0.5F)) < 1.F);
	}
}

TEST_CASE("[Painted] the colours are taken, given back") {
	auto world = chunks::Painted{};
	world.paint(100, 100, 8.F);
	world.update(5000);
	const auto before = world.blocks();
	const auto cell = world.wash(100, 100);
	CHECK(cell == std::make_pair(50, 50));
	CHECK(!world.painted(100, 100));
	CHECK(world.blocks() == before - 4);
	// (Little by little)
	CHECK(world.at(101.F, 101.F) == doctest::Approx(1.F));
	world.update(chunks::Painted::FadeTime);
	CHECK(world.at(101.F, 101.F) == 0.F);
	CHECK(world.still());
	CHECK(world.paintAll(100, 100, 1, 1) == 1);
	CHECK(world.blocks() == before);
}

// The lab : whole storms over the real roads and villages of a world, without the game
TEST_CASE("[Storm] what is taken, spared, given back, whole storms") {
	using chunks::StormDrain;
	auto plan = worldgen::Infinite{ 7 };
	for (auto seed = 1U; seed <= 8; seed++) {
		auto random = std::minstd_rand{ seed };
		auto world = chunks::Painted{};
		const auto px = 10621.F + static_cast<float>(seed * 37), py = 9900.F;
		world.paintAll(static_cast<int>(px) - 100, static_cast<int>(py) - 100, 200, 200);
		const auto before = world.blocks();
		const auto safe = [&](const int x, const int y) { return plan.onRoad(x, y) || std::hypot(static_cast<float>(x) - px - 10.F, static_cast<float>(y) - py) < 12.F; };
		auto drain = StormDrain{};
		const auto path = StormPath::Towards(px, py, 1.F, 0.4F, 0);
		for (auto t = 0LL; path.alive(t); t += 50) {
			if (path.distance(px, py, t) < StormPath::Edge + 10.F) {
				drain.take(world, { px, py }, path.center(t), safe, random);
			}
		}
		CHECK(drain.held().size() > 1000);
		for (const auto& [cx, cy] : drain.held()) {
			for (auto k = 0; k < 4; k++) {
				const auto x = cx * 2 + k % 2, y = cy * 2 + k / 2;
				CHECK(!safe(x, y));
				CHECK(!world.painted(x, y));
			}
			CHECK(std::hypot(static_cast<float>(cx) * 2.F + 1.F - px, static_cast<float>(cy) * 2.F + 1.F - py) >= StormDrain::Near);
		}
		CHECK(world.blocks() == before - 4 * static_cast<int>(drain.held().size()));
		// Its heart beaten : the nearest first, all of it, in a few seconds
		drain.release({ px, py });
		drain.rush(world, 300);
		CHECK(world.painted(static_cast<int>(px) + 4, static_cast<int>(py)));
		CHECK(drain.releasing());
		for (auto k = 0; k < 6; k++) {
			drain.rush(world, 1000);
		}
		CHECK(!drain.releasing());
		CHECK(world.blocks() == before);
	}
}

TEST_CASE("[Storm] a region never loses more than its share") {
	using chunks::StormDrain;
	auto random = std::minstd_rand{ 5 };
	auto world = chunks::Painted{};
	world.paintAll(10560, 9600, 320, 320);
	auto drain = StormDrain{};
	for (auto k = 0; k < 60000; k++) {
		// (A storm that would go everywhere)
		const auto x = 10560.F + static_cast<float>((k * 7) % 320), y = 9600.F + static_cast<float>((k * 3) % 320);
		drain.take(world, { x, y }, { x, y }, [](int, int) { return false; }, random);
	}
	CHECK(drain.taken(10600, 9700) == StormDrain::MostCells);
	CHECK(world.percent(10560, 9600, 320, 320) == 80);
}

TEST_CASE("[Storm] under it the trainer walks, slower and slower towards its heart") {
	using chunks::StormPath;
	CHECK(StormPath::Runs(StormPath::Edge + 1.F));
	CHECK_FALSE(StormPath::Runs(StormPath::Edge - 1.F));
	CHECK(StormPath::WalkPace(StormPath::Edge + 5.F) == doctest::Approx(1.F));
	CHECK(StormPath::WalkPace(StormPath::Edge) == doctest::Approx(1.F));
	CHECK(StormPath::WalkPace(0.F) == doctest::Approx(StormPath::WalkSlowest));
	auto last = 1.F;
	for (auto d = StormPath::Edge; d >= 0.F; d -= 2.F) {
		const auto pace = StormPath::WalkPace(d);
		CHECK(pace <= last);
		last = pace;
	}
	CHECK(StormPath::WalkPace(StormPath::Heart) < StormPath::WalkPace(StormPath::Middle));
}
