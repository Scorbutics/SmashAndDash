#pragma once
#include <algorithm>

// The endurance of the trainer (plain C++ : ctest -R sad_chunks), drawn as the paint on its palette (Graphic/GUI/PaletteGauge) : dabs of
// paint, 3 and one more for each season tint it knows (WorldState::updateEndurance). Running uses them up, a little at a time ; climbing a
// terrace takes a whole one (GridMovementSystem::climb), refused with less. Empty : back to walking until a whole dab is back. They come
// back once the trainer stops running, faster standing still. Full in the safe places (indoors, the villages).
class Endurance {
public:
	// The time a dab lasts running ; the pause before they come back ; a dab back walking, standing still (ms)
	static constexpr float DabRun = 5000.F;
	static constexpr unsigned int RefillDelay = 600;
	static constexpr float DabWalk = 2000.F;
	static constexpr float DabStill = 1000.F;
	static constexpr int FirstDabs = 3;
	// The blizzard of a peak of the Beyond : a dab gone in that time, whatever the trainer does (ms)
	static constexpr float DabBlizzard = 60000.F;
	// (3, a dab for each season tint known, for each canvas of a painter's camp finished, for each castle's guardian beaten : Levels/camp.miniska,
	// Levels/structure.miniska)
	static constexpr int MostDabs = 15;
	// How long a refused climb is shown (the palette shakes, the dab missing blinks)
	static constexpr unsigned int RefusedTime = 900;

	int dabs() const { return m_dabs; }
	float level() const { return m_level; }
	bool full() const { return m_level >= static_cast<float>(m_dabs); }
	// Out of breath : no run until a whole dab is back
	bool winded() const { return m_winded; }
	bool canRun() const { return !m_winded && m_level > 0.F; }
	unsigned int refused() const { return m_refused; }

	// The dabs of the palette (the tints known) ; a new one comes full
	void setDabs(int dabs) {
		dabs = std::clamp(dabs, 1, MostDabs);
		if (dabs > m_dabs) {
			m_level += static_cast<float>(dabs - m_dabs);
		}
		m_dabs = dabs;
		m_level = std::min(m_level, static_cast<float>(m_dabs));
	}

	// A step of time : running (the gait of the run), moving (walking) or standing still ; cold (a peak) : nothing comes back ; a blizzard (a
	// peak of the Beyond) : the paint goes too
	void update(unsigned int elapsed, bool running, bool moving, bool cold = false, bool blizzard = false) {
		m_refused = m_refused > elapsed ? m_refused - elapsed : 0;
		if (blizzard) {
			m_level = std::max(0.F, m_level - static_cast<float>(elapsed) / DabBlizzard);
			if (m_level <= 0.F) {
				m_winded = true;
			}
		}
		if (running && canRun()) {
			m_rest = 0;
			m_level = std::max(0.F, m_level - static_cast<float>(elapsed) / DabRun);
			if (m_level <= 0.F) {
				m_winded = true;
			}
			return;
		}
		m_rest += elapsed;
		if (m_rest < RefillDelay || cold) {
			return;
		}
		m_level = std::min(static_cast<float>(m_dabs), m_level + static_cast<float>(elapsed) / (moving ? DabWalk : DabStill));
		if (m_level >= 1.F) {
			m_winded = false;
		}
	}

	// A terrace climbed : a whole dab taken ; false, refused (less than one)
	bool climb() {
		if (m_level < 1.F) {
			m_refused = RefusedTime;
			return false;
		}
		m_level -= 1.F;
		m_rest = 0;
		return true;
	}

	// (The tools : a level at once, the dabs that came back counted from now)
	void set(float level) {
		m_level = std::clamp(level, 0.F, static_cast<float>(m_dabs));
		m_winded = m_level <= 0.F;
		m_rest = 0;
	}

	void fill() {
		m_level = static_cast<float>(m_dabs);
		m_winded = false;
	}

private:
	int m_dabs = FirstDabs;
	float m_level = static_cast<float>(FirstDabs);
	unsigned int m_rest = RefillDelay;
	unsigned int m_refused = 0;
	bool m_winded = false;
};
