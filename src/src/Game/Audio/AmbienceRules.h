#pragma once
#include "../Gameplay/World/Borders/Lands.h"
#include <algorithm>
#include <array>
#include <string>

// What the loops of the places are heard at (Audio/Ambience : Sounds/Ambient/<name>.ogg), from what is around the player : plain
// C++ (ctest -R sad_chunks)
namespace ambience {
	enum Loop { Wind = 0, Birds, Night, Waves, Rain, Fire, Cave, Count };

	struct Around {
		bool outdoors = false;
		bool battle = false;
		// The kind of the dungeon the player is in ("" : none)
		std::string dungeon;
		int season = -1;
		// The Beyond, a peak ; the Beyond ; an Etude (a crossing between two lands)
		bool wild = false;
		bool beyond = false;
		bool etude = false;
		// Blocks of water among those around (0 .. 1), the storm (0 far .. 1 its heart), the nearest lit brazier (blocks)
		float water = 0.F;
		float storm = 0.F;
		float fire = 1e6F;
	};

	// How far a fire is heard (blocks)
	constexpr auto FireHeard = 9.F;

	// The dungeons of stone (a cave's air) : the ice cave, the frozen lake, the haunted cave, a faction's that says it (Data/World/factions
	// stony=) ; the others are woods, workshops
	inline bool Stony(const std::string& kind) {
		const auto* faction = borders::FactionOfKind(kind);
		return kind == "glace" || kind == "lac" || kind == "hantee" || (faction != nullptr && faction->stony);
	}

	// Each loop (0 .. 1) : the wind outdoors (stronger in the winter, the Beyond and the peaks, a storm), the birds of the spring and
	// the summer, the insects of the summer and the autumn (both quiet as a storm comes), the waves near the water (none in the
	// winter : ice), the rain of a storm, a lit brazier near, the air of a cave and the fires in the dungeons that have them (Data/World/factions) ; a
	// battle : all lower but the rain
	inline std::array<float, Count> Gains(const Around& around) {
		auto gains = std::array<float, Count>{};
		if (!around.dungeon.empty()) {
			gains[Cave] = Stony(around.dungeon) ? 0.6F : 0.F;
			const auto* faction = borders::FactionOfKind(around.dungeon);
			gains[Fire] = faction != nullptr ? faction->fire : 0.F;
		}
		if (around.outdoors) {
			const auto calm = 1.F - around.storm;
			gains[Wind] = std::clamp((around.season == 3 ? 0.55F : 0.3F) + (around.wild ? 0.3F : 0.F) + 0.3F * around.storm, 0.F, 1.F);
			gains[Birds] = (around.season == 0 || around.season == 1) && !around.wild ? 0.45F * calm : 0.F;
			gains[Night] = (around.season == 1 || around.season == 2) && !around.wild ? 0.3F * calm : 0.F;
			gains[Waves] = around.season == 3 ? 0.F : std::min(1.F, around.water * 2.5F) * 0.7F;
			gains[Rain] = around.storm * 0.9F;
			gains[Fire] = std::max(gains[Fire], around.fire < FireHeard ? 0.7F * (1.F - around.fire / FireHeard) : 0.F);
		}
		if (around.battle) {
			for (auto index = 0; index < Count; index++) {
				if (index != Rain) {
					gains[static_cast<std::size_t>(index)] *= 0.4F;
				}
			}
		}
		return gains;
	}

	// The music of the place outdoors, by its name in Data/Music/music.ini ("" : the world's) : a storm near, an Etude, the Beyond
	inline std::string Music(const Around& around) {
		if (around.storm >= 0.45F) {
			return "storm";
		}
		if (around.etude) {
			return "etude";
		}
		return around.beyond ? "beyond" : "";
	}
}
