#include <doctest.h>
#include "Game/Gameplay/Control/Endurance.h"

TEST_CASE("[Endurance] running uses the dabs up ; empty, back to walking until a whole dab is back") {
	auto e = Endurance{};
	CHECK(e.dabs() == 3);
	CHECK(e.full());
	// A dab : 5 s of running
	for (auto t = 0; t < 50; t++) {
		e.update(100, true, true);
	}
	CHECK(e.level() == doctest::Approx(2.F));
	auto ran = 0;
	while (!e.winded() && ran < 200) {
		e.update(100, true, true);
		ran++;
	}
	CHECK(ran == doctest::Approx(100).epsilon(0.02));
	CHECK(e.level() == 0.F);
	CHECK(!e.canRun());
	// (Holding the run key, winded : walking, the paint comes back all the same)
	e.update(100, true, true);
	CHECK(e.level() == 0.F);
	CHECK(!e.canRun());
	// Back : nothing for 0.6 s, then a dab in 2 s walking
	e.update(400, false, true);
	CHECK(e.level() == 0.F);
	for (auto t = 0; t < 19; t++) {
		e.update(100, false, true);
	}
	CHECK(e.level() == doctest::Approx(0.95F).epsilon(0.05));
	CHECK(e.winded());
	e.update(200, false, true);
	CHECK(!e.winded());
	CHECK(e.canRun());
	// Standing still : twice as fast
	const auto before = e.level();
	e.update(1000, false, false);
	CHECK(e.level() == doctest::Approx(before + 1.F));
}

TEST_CASE("[Endurance] a terrace takes a whole dab, refused with less ; a tint, one more dab") {
	auto e = Endurance{};
	CHECK(e.climb());
	CHECK(e.climb());
	CHECK(e.level() == doctest::Approx(1.F));
	e.update(2500, true, true);
	CHECK(e.level() == doctest::Approx(0.5F));
	CHECK(!e.climb());
	CHECK(e.refused() == Endurance::RefusedTime);
	CHECK(e.level() == doctest::Approx(0.5F));
	e.setDabs(4);
	CHECK(e.dabs() == 4);
	CHECK(e.level() == doctest::Approx(1.5F));
	e.setDabs(Endurance::MostDabs + 1);
	CHECK(e.dabs() == Endurance::MostDabs);
	e.fill();
	CHECK(e.full());
}

TEST_CASE("[Endurance] the cold of a peak : nothing comes back ; its blizzard (the Beyond) : the paint goes, standing still too") {
	auto e = Endurance{};
	CHECK(e.climb());
	e.update(5000, false, false, true);
	CHECK(e.level() == doctest::Approx(2.F));
	e.update(static_cast<unsigned int>(Endurance::DabBlizzard), false, false, true, true);
	CHECK(e.level() == doctest::Approx(1.F));
	e.update(static_cast<unsigned int>(Endurance::DabBlizzard) * 2, false, true, true, true);
	CHECK(e.level() == doctest::Approx(0.F));
	CHECK(e.winded());
	CHECK(!e.climb());
	// Down from it : back as before
	e.update(5000, false, false);
	CHECK(e.level() > 0.F);
}
