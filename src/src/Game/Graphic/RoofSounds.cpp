#include "Game/__internalConfig/LoggerConfig.h"
#include "RoofSounds.h"
#include "../Gameplay/World/Roof.h"
#include "../Gameplay/World/WorldState.h"

RoofSounds::RoofSounds(WorldState& worldState) :
	m_worldState(worldState) {
}

void RoofSounds::play(const std::string& name, const float gain) {
	auto& sound = m_sounds[name];
	if (sound == nullptr) {
		sound = std::make_unique<ska::SDLSound>("./Sounds/" + name);
	}
	sound->play(gain);
}

void RoofSounds::refresh() {
	const auto& roof = m_worldState.roofView();
	using I = Roof::Intro;
	const auto intro = roof.intro();
	// (A moment gone by since the last time)
	const auto passed = [this, intro](const float moment) { return m_intro >= 0.F && m_intro < moment && intro >= moment; };
	for (auto k = 0; k < 5; k++) {
		if (passed(I::Strokes + static_cast<float>(k) * I::Stroke)) {
			play("clash_shine.ogg", 0.5F + 0.1F * static_cast<float>(k));
		}
	}
	if (passed(I::Threads)) {
		play("bond_start.ogg", 0.8F);
	}
	if (passed(I::Shadow)) {
		play("clash_woosh.ogg", 0.5F);
	}
	if (passed(I::Shadow + 1250.F)) {
		play("clash_woosh.ogg", 0.8F);
		play("bond_charge.ogg", 0.8F);
	}
	if (passed(I::Flash)) {
		play("storm_thunder.wav", 1.F);
		play("bond_release.ogg", 0.9F);
	}
	if (passed(I::Name)) {
		play("clash_versus.ogg", 0.7F);
	}
	m_intro = intro;
	// The bolts ; the great one announced, the rod in its socket
	const auto& bolts = roof.bolts();
	const auto lit = bolts.light() > 0.5F;
	if (lit && !m_lit) {
		play("storm_thunder.wav", bolts.act() == chunks::RoofBolts::Act::Grounding && m_target >= 0 && bolts.target() < 0 ? 1.F : 0.45F);
	}
	m_lit = lit;
	if (bolts.target() >= 0 && m_target < 0) {
		play("bond_charge.ogg", 0.7F);
	}
	m_target = bolts.target();
	if (bolts.planted() && !m_planted) {
		play("clash_shine.ogg", 0.9F);
	}
	m_planted = bolts.planted();
	if (roof.bursting() >= 0.F && m_burst < 0.F) {
		play("bond_release.ogg", 1.F);
		play("bond_perfect.ogg", 0.8F);
	}
	m_burst = roof.bursting();
}
