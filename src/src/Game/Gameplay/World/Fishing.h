#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// The rod in the water, as in the modern games (Levels/fishing.miniska : Map.fish ; the game side World/Angler, drawn by
// Graphic/GUI/FishingView ; the trainer's sheet Sprites/Charsets/1002.png, tools/assets/fishing3d.sh). Plain C++ : what the
// player sees and does, step by step, from the time given (ctest sad_chunks : tests/chunks/FishingTest.cpp)
//   the cast : the rod back over the head, swung forward ; the float flies to the water and lands, a ring around it
//   the wait : it floats, bobbing ; a nibble dips it a little, a small ring (the action key then : too early)
//   the bite : pulled under, a splash, a "!" over the trainer : a moment to press the action key
//   struck in time : the rod up, the line taut, the chromis leaps out of the water at the float and falls back in (then the battle)
//   else (too early, too late, nothing bit, given up with the back key) : the line reeled in, the float back to the rod
namespace fishing {
	// The columns of the trainer's sheet (tools/render3d/scenes/hero_fish.js POSES)
	enum class Pose { Wait = 0, WindUp = 1, Cast = 2, Strike = 3, Reel = 4, Bite = 5 };
	enum class Phase { Cast, Wait, Bite, Leap, Reel, Done };
	enum class Outcome { None, Hooked, Early, Late, Nothing, Cancel };

	// What the script chose (its dice) : the times after the float lands
	struct Plan {
		// What bites (0 : nothing ; the line is reeled in at "bite")
		int species = 0;
		std::vector<unsigned int> nibbles;
		unsigned int bite = 4000;
		// To strike, after the bite
		unsigned int window = 800;
	};

	// The rings and the splashes on the water, at the float : when (ms since the line was cast), how strong (0 .. 1)
	struct Splash {
		unsigned int at = 0;
		float strength = 1.F;
		bool drops = false;
	};

	constexpr unsigned int WindUpTime = 300;
	constexpr unsigned int CastTime = 850;
	// The float leaves the rod (the swing), lands on the water
	constexpr unsigned int FlightStart = 380;
	constexpr unsigned int NibbleTime = 280;
	// The chromis jumps out (after the strike), falls back in
	constexpr unsigned int LeapOut = 250;
	constexpr unsigned int LeapTime = 1250;
	constexpr unsigned int ReelTime = 600;
	// How long a ring is seen
	constexpr unsigned int RingLife = 1000;
	// How high the float flies, how high the chromis leaps (blocks)
	constexpr float CastArc = 1.3F;
	constexpr float LeapArc = 1.5F;

	inline const char* Name(Outcome outcome) {
		switch (outcome) {
		case Outcome::Hooked: return "hooked";
		case Outcome::Early: return "early";
		case Outcome::Late: return "late";
		case Outcome::Nothing: return "nothing";
		case Outcome::Cancel: return "cancel";
		default: return "";
		}
	}

	class Line {
	public:
		explicit Line(Plan plan) : m_plan(std::move(plan)) {}

		// "ms" played ; "strike" : the action key was pressed since the last step ; "cancel" : the back key
		void update(unsigned int ms, bool strike, bool cancel) {
			if (m_phase == Phase::Done) {
				return;
			}
			m_time += ms;
			m_age += ms;
			switch (m_phase) {
			case Phase::Cast:
				// (The keys wait until the float is on the water)
				if (m_age >= CastTime) {
					enter(Phase::Wait, m_age - CastTime);
					m_splashes.push_back({ m_time - m_age, 1.F, true });
				}
				break;
			case Phase::Wait:
				for (const auto nibble : m_plan.nibbles) {
					if (nibble < m_plan.bite && m_age >= nibble && m_age - ms < nibble) {
						m_splashes.push_back({ m_time - (m_age - nibble), 0.4F, false });
					}
				}
				if (cancel) {
					reel(Outcome::Cancel);
				} else if (strike) {
					reel(Outcome::Early);
				} else if (m_age >= m_plan.bite) {
					if (m_plan.species > 0) {
						const auto over = m_age - m_plan.bite;
						enter(Phase::Bite, over);
						m_splashes.push_back({ m_time - over, 0.8F, true });
					} else {
						reel(Outcome::Nothing);
					}
				}
				break;
			case Phase::Bite:
				if (strike) {
					m_outcome = Outcome::Hooked;
					enter(Phase::Leap, 0);
				} else if (m_age >= m_plan.window) {
					reel(Outcome::Late);
				}
				break;
			case Phase::Leap:
				if (m_age >= LeapOut && m_age - ms < LeapOut) {
					m_splashes.push_back({ m_time - (m_age - LeapOut), 1.F, true });
				}
				if (m_age >= LeapTime) {
					m_splashes.push_back({ m_time - (m_age - LeapTime), 1.F, true });
					enter(Phase::Done, 0);
				}
				break;
			case Phase::Reel:
				if (m_age >= ReelTime) {
					enter(Phase::Done, 0);
				}
				break;
			default:
				break;
			}
			// (The rings seen no more)
			m_splashes.erase(std::remove_if(m_splashes.begin(), m_splashes.end(), [this](const Splash& s) { return m_time - s.at > RingLife; }), m_splashes.end());
		}

		Phase phase() const { return m_phase; }
		// Since the phase began, since the line was cast (ms)
		unsigned int age() const { return m_age; }
		unsigned int time() const { return m_time; }
		Outcome outcome() const { return m_outcome; }
		const Plan& plan() const { return m_plan; }
		bool done() const { return m_phase == Phase::Done; }
		const std::vector<Splash>& splashes() const { return m_splashes; }

		Pose pose() const {
			switch (m_phase) {
			case Phase::Cast: return m_age < WindUpTime ? Pose::WindUp : Pose::Cast;
			case Phase::Wait: return nibbling() ? Pose::Bite : Pose::Wait;
			case Phase::Bite: return Pose::Bite;
			case Phase::Leap: return m_age < LeapOut + 350 ? Pose::Strike : Pose::Reel;
			case Phase::Reel: return Pose::Reel;
			default: return Pose::Wait;
			}
		}

		// Where the float is between the tip of the rod (0) and its place on the water (1)
		float flight() const {
			if (m_phase == Phase::Cast) {
				return m_age < FlightStart ? 0.F : std::min(1.F, static_cast<float>(m_age - FlightStart) / static_cast<float>(CastTime - FlightStart));
			}
			if (m_phase == Phase::Reel) {
				return 1.F - std::min(1.F, static_cast<float>(m_age) / static_cast<float>(ReelTime));
			}
			return m_phase == Phase::Done ? 0.F : 1.F;
		}

		// How high it is over the line between the rod and the water (blocks) : its arc in the air, skipping back on the water
		float height() const {
			const auto p = flight();
			if (m_phase == Phase::Cast && m_age >= FlightStart) {
				return CastArc * 4.F * p * (1.F - p);
			}
			if (m_phase == Phase::Reel) {
				return 0.25F * std::abs(std::sin(p * 3.1416F * 2.F));
			}
			return 0.F;
		}

		// How far under the water it is pulled : 0 floating, 1 out of sight (it bobs a little meanwhile)
		float dip() const {
			if (m_phase == Phase::Wait) {
				if (nibbling()) {
					return 0.45F * std::sin(static_cast<float>(sinceNibble()) / static_cast<float>(NibbleTime) * 3.1416F);
				}
				return 0.06F + 0.06F * std::sin(static_cast<float>(m_time) / 520.F);
			}
			if (m_phase == Phase::Bite) {
				// Pulled under at once, tugged
				return std::min(1.F, static_cast<float>(m_age) / 90.F) * (0.82F + 0.18F * std::sin(static_cast<float>(m_age) / 45.F));
			}
			return m_phase == Phase::Leap ? 1.F : 0.F;
		}

		// The line : 0 slack (it sags), 1 taut
		float tension() const {
			switch (m_phase) {
			case Phase::Cast: return 0.6F;
			case Phase::Wait: return nibbling() ? 0.5F : 0.15F;
			case Phase::Bite: return 0.9F;
			case Phase::Leap: return 1.F;
			case Phase::Reel: return 0.7F;
			default: return 0.F;
			}
		}

		// The "!" over the trainer : it bites (since, ms ; -1 : none)
		int mark() const {
			return m_phase == Phase::Bite ? static_cast<int>(m_age) : -1;
		}

		// The chromis out of the water : 0 .. 1 along its jump (-1 : not out)
		float leap() const {
			if (m_phase != Phase::Leap || m_age < LeapOut) {
				return -1.F;
			}
			return std::min(1.F, static_cast<float>(m_age - LeapOut) / static_cast<float>(LeapTime - LeapOut));
		}
		float leapHeight() const {
			const auto p = leap();
			return p < 0.F ? 0.F : LeapArc * 4.F * p * (1.F - p);
		}

		bool nibbling() const {
			return m_phase == Phase::Wait && sinceNibble() < NibbleTime;
		}

	private:
		unsigned int sinceNibble() const {
			auto since = NibbleTime;
			for (const auto nibble : m_plan.nibbles) {
				if (nibble < m_plan.bite && m_age >= nibble) {
					since = std::min(since, m_age - nibble);
				}
			}
			return since;
		}

		void enter(Phase phase, unsigned int over) {
			m_phase = phase;
			m_age = over;
		}

		void reel(Outcome outcome) {
			m_outcome = outcome;
			enter(Phase::Reel, 0);
		}

		Plan m_plan;
		Phase m_phase = Phase::Cast;
		Outcome m_outcome = Outcome::None;
		unsigned int m_age = 0;
		unsigned int m_time = 0;
		std::vector<Splash> m_splashes;
	};
}
