#include <doctest.h>
#include "Game/Audio/AmbienceRules.h"

// The loops of the places (Audio/AmbienceRules.h) : what is heard where, and the music of the place outdoors

using namespace ambience;

TEST_CASE("[Ambience] the outdoors : the wind, the birds and the insects by the season") {
	auto around = Around{};
	around.outdoors = true;
	around.season = 0;
	auto gains = Gains(around);
	CHECK(gains[Wind] > 0.F);
	CHECK(gains[Birds] > 0.F);
	CHECK(gains[Night] == 0.F);
	CHECK(gains[Cave] == 0.F);
	CHECK(gains[Rain] == 0.F);
	around.season = 2;
	gains = Gains(around);
	CHECK(gains[Birds] == 0.F);
	CHECK(gains[Night] > 0.F);
	// (The winter : more wind, no bird, no insect)
	around.season = 3;
	const auto winter = Gains(around);
	CHECK(winter[Wind] > gains[Wind]);
	CHECK(winter[Birds] == 0.F);
	CHECK(winter[Night] == 0.F);
}

TEST_CASE("[Ambience] the waves near the water, none on the ice of the winter") {
	auto around = Around{};
	around.outdoors = true;
	around.season = 1;
	CHECK(Gains(around)[Waves] == 0.F);
	around.water = 0.1F;
	const auto some = Gains(around)[Waves];
	around.water = 0.6F;
	CHECK(Gains(around)[Waves] > some);
	CHECK(Gains(around)[Waves] <= 1.F);
	around.season = 3;
	CHECK(Gains(around)[Waves] == 0.F);
}

TEST_CASE("[Ambience] a storm : the rain, the birds quiet, its music") {
	auto around = Around{};
	around.outdoors = true;
	around.season = 0;
	const auto calm = Gains(around);
	around.storm = 1.F;
	const auto storm = Gains(around);
	CHECK(storm[Rain] > 0.F);
	CHECK(storm[Birds] == 0.F);
	CHECK(storm[Wind] > calm[Wind]);
	CHECK(Music(around) == "storm");
	// (A battle under it : the rain stays, the rest lower)
	around.battle = true;
	const auto fight = Gains(around);
	CHECK(fight[Rain] == storm[Rain]);
	CHECK(fight[Wind] < storm[Wind]);
}

TEST_CASE("[Ambience] a lit brazier is heard near it only") {
	auto around = Around{};
	around.outdoors = true;
	around.fire = 2.F;
	CHECK(Gains(around)[Fire] > 0.F);
	around.fire = FireHeard + 1.F;
	CHECK(Gains(around)[Fire] == 0.F);
}

TEST_CASE("[Ambience] the dungeons : the air of the caves, the fires, as their factions say (Data/World/factions), nothing of the outdoors") {
	auto around = Around{};
	around.dungeon = "glace";
	auto gains = Gains(around);
	CHECK(gains[Cave] > 0.F);
	CHECK(gains[Wind] == 0.F);
	CHECK(gains[Birds] == 0.F);
	auto some = 0;
	for (const auto& faction : borders::FactionKinds()) {
		if (!faction) {
			continue;
		}
		some++;
		around.dungeon = faction->masterpiece;
		CHECK((Gains(around)[Cave] > 0.F) == faction->stony);
		CHECK(Gains(around)[Fire] == faction->fire);
	}
	CHECK(some > 0);
	around.dungeon = "nobody";
	CHECK(Gains(around)[Cave] == 0.F);
	CHECK(Gains(around)[Fire] == 0.F);
}

TEST_CASE("[Ambience] the music of the place outdoors") {
	auto around = Around{};
	around.outdoors = true;
	CHECK(Music(around) == "");
	around.beyond = true;
	CHECK(Music(around) == "beyond");
	around.etude = true;
	CHECK(Music(around) == "etude");
	around.storm = 0.3F;
	CHECK(Music(around) == "etude");
	around.storm = 0.5F;
	CHECK(Music(around) == "storm");
}
