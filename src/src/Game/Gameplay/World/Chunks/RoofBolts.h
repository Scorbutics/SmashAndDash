#pragma once
#include <random>
#include <utility>
#include <vector>

// The lightning on the roof of a tower (plain C++, World/Roof runs it, ctest -R sad_chunks) : the two first acts of the fight of its master.
// Waves : bolts where the player stands or beside. Grounding : fewer of them, and the great bolts of the master, one at a time, each on one of
// the sockets of the roof : the rod planted there in time, it falls in it. Three of them : the master is down. In blocks, in ms
namespace chunks {
	class RoofBolts {
	public:
		enum class Act { None, Waves, Grounding };
		static constexpr int Announced = 1000, Light = 450, Gone = 900;
		// A great one : longer to come, wider ; between two of them
		static constexpr int GreatAnnounced = 4200, Between = 2200;
		static constexpr float Touched = 0.9F, GreatTouched = 1.9F;
		// Between two bolts, by act ; the player hurt, none for a while
		static constexpr int Pace[] = { 0, 1500, 2400 };
		static constexpr int Safe = 1500;
		static constexpr int Needed = 3;
		// (Blocks of the map of the roof, World/Dungeon/Floors Roof)
		static const std::vector<std::pair<int, int>>& Sockets();

		struct Bolt {
			float x = 0.F, y = 0.F;
			int age = 0;
			int announced = Announced;
			bool fallen = false;
			// The socket of a great one, -1 : an ordinary one
			int socket = -1;
		};
		// What happened in an update
		struct Events {
			bool fell = false, hit = false, greatHit = false, grounded = false, missed = false;
		};

		void begin(Act act, unsigned int seed);
		void stop() { begin(Act::None, 0); }
		Events update(int ellapsed, float x, float y);
		// The rod, planted in the socket : false : nothing comes down there (or it is already)
		bool plant(int socket);

		Act act() const { return m_act; }
		bool done() const { return m_act == Act::Grounding && m_grounded >= Needed; }
		int grounded() const { return m_grounded; }
		// The socket the great bolt comes to, -1 : none ; the rod is in it ; its place in the sky (0 .. 1 : it charges)
		int target() const;
		bool planted() const { return m_planted; }
		float charge() const;
		const std::vector<Bolt>& bolts() const { return m_bolts; }
		float light() const;

	private:
		float random() { return static_cast<float>(m_random() % 10000U) / 10000.F; }

		Act m_act = Act::None;
		std::vector<Bolt> m_bolts;
		std::minstd_rand m_random;
		int m_next = 0, m_great = 0, m_hurt = Safe, m_grounded = 0, m_last = -1;
		bool m_planted = false;
	};
}
