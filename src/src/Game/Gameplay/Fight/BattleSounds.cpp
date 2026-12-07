#include "Game/__internalConfig/LoggerConfig.h"
#include "BattleSounds.h"
#include <string>
#include <utility>

namespace {
	// In the order of BattleSound (the clash, the encounter, the bond : Sounds/CREDITS.txt)
	const char* Files[] = { "battle_cast.wav", "battle_hit.wav", "battle_strong_hit.wav", "battle_guard.wav", "battle_status.wav", "battle_dash.wav", "battle_ko.wav",
		"clash_impact.ogg", "clash_woosh.ogg", "clash_shatter.wav", "clash_versus.ogg", "clash_swoosh.wav", "clash_land.wav", "clash_round.wav", "clash_shine.ogg",
		"clash_attack.ogg", "clash_hit.wav", "clash_ko.ogg", "clash_cursor.wav", "clash_select.wav",
		"clash_ball_throw.wav", "clash_ball_in.wav", "clash_ball_drop.wav", "clash_ball_shake.wav", "clash_ball_caught.wav", "clash_ball_open.wav",
		"battle_encounter.wav", "bond_start.ogg", "bond_charge.ogg", "bond_perfect.ogg", "bond_release.ogg",
		"battle_stat_up.wav", "battle_stat_down.wav",
		"cast_normal.wav", "cast_fire.wav", "cast_water.wav", "cast_electric.wav", "cast_grass.wav", "cast_ice.wav", "cast_fighting.wav",
		"cast_poison.wav", "cast_ground.wav", "cast_flying.wav", "cast_psychic.wav", "cast_bug.wav", "cast_rock.wav", "cast_ghost.wav",
		"cast_dragon.wav", "cast_steel.wav", "cast_dark.wav",
		"battle_super.wav", "battle_weak.wav", "battle_dodge.wav", "battle_heal.wav", "battle_flee.wav", "battle_exp.wav",
		"status_burn.wav", "status_poison.wav", "status_sleep.wav", "status_paralysis.wav", "status_freeze.wav", "status_confusion.wav" };
	// What plays when the file of a sound is missing
	BattleSound Fallback(const BattleSound sound) {
		if (sound >= BattleSound::CastNormal && sound <= BattleSound::CastDark) {
			return BattleSound::Cast;
		}
		if (sound >= BattleSound::StatusBurn && sound <= BattleSound::StatusConfusion) {
			return BattleSound::Status;
		}
		return sound == BattleSound::Heal ? BattleSound::Status : BattleSound::Count;
	}
	const std::pair<const char*, BattleSound> Types[] = { { "Normal", BattleSound::CastNormal }, { "Feu", BattleSound::CastFire },
		{ "Eau", BattleSound::CastWater }, { "Electrique", BattleSound::CastElectric }, { "Plante", BattleSound::CastGrass },
		{ "Glace", BattleSound::CastIce }, { "Combat", BattleSound::CastFighting }, { "Poison", BattleSound::CastPoison },
		{ "Sol", BattleSound::CastGround }, { "Vol", BattleSound::CastFlying }, { "Psy", BattleSound::CastPsychic },
		{ "Insecte", BattleSound::CastBug }, { "Roche", BattleSound::CastRock }, { "Spectre", BattleSound::CastGhost },
		{ "Dragon", BattleSound::CastDragon }, { "Acier", BattleSound::CastSteel }, { "Tenebres", BattleSound::CastDark } };
	const std::pair<const char*, BattleSound> Statuses[] = { { "burn", BattleSound::StatusBurn }, { "poison", BattleSound::StatusPoison },
		{ "sleep", BattleSound::StatusSleep }, { "paralysis", BattleSound::StatusParalysis }, { "freeze", BattleSound::StatusFreeze },
		{ "confusion", BattleSound::StatusConfusion }, { "leech", BattleSound::StatusPoison }, { "bind", BattleSound::StatusParalysis } };
	static_assert(sizeof(Files) / sizeof(Files[0]) == static_cast<std::size_t>(BattleSound::Count), "a file for each sound");
}

BattleSounds::BattleSounds() {
	for (std::size_t index = 0; index < m_sounds.size(); index++) {
		m_sounds[index] = std::make_unique<ska::SDLSound>(std::string{ "./Sounds/" } + Files[index]);
	}
}

BattleSound CastSound(const std::string& type) {
	for (const auto& [name, sound] : Types) {
		if (type == name) {
			return sound;
		}
	}
	return BattleSound::Cast;
}

BattleSound StatusSound(const std::string& status) {
	for (const auto& [name, sound] : Statuses) {
		if (status == name) {
			return sound;
		}
	}
	return BattleSound::Status;
}

void BattleSounds::play(BattleSound sound, float gain) const {
	auto index = static_cast<std::size_t>(sound);
	if (index < m_sounds.size() && (m_sounds[index] == nullptr || !m_sounds[index]->loaded())) {
		index = static_cast<std::size_t>(Fallback(sound));
	}
	if (index < m_sounds.size() && m_sounds[index] != nullptr) {
		SLOG(ska::LogLevel::Debug) << "Sound " << Files[index];
		m_sounds[index]->play(gain);
	}
}
