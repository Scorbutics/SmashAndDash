#pragma once
#include <optional>
#include <string>
#include <vector>
#include "Core/ECS/ECSDefines.h"
#include "Dungeon/Ghosts.h"

class WorldState;

// A room of the haunted cave played (World/Dungeon/Ghosts : the rule ; SCRIPTING.md "The Etudes") : its ghosts (characters, Sprites/Charsets
// pnj1057 awake, pnj1058 painted) and its pencilled outlines (drawings of the floor, pnj1059), placed by Map.haunt ; each frame, where the
// trainer stands and faces, and the ghosts not seen step toward it (a block each Step ms). What happens is told to Levels/cave.miniska :
// painted <k>, cleared, touched (the script puts the trainer back at the door : the restless ghosts are back where they started).
// Elsewhere (another map), in a battle, while a message holds the trainer : nothing moves.
class Haunt {
public:
	static constexpr unsigned int Step = 460;
	// After a touch, the ghosts wait this long (the trainer is put back meanwhile)
	static constexpr unsigned int Grace = 900;
	static constexpr int Awake = 1057, Asleep = 1058, Outline = 1059;
	static constexpr const char* Script = "./Levels/cave.miniska";

	explicit Haunt(WorldState& worldState) : m_worldState(worldState) {}
	// The room of that seed, its first block at (x0, y0) of the map ; "outlines" : drawn (shown) or not (hidden : not yet the autumn).
	// The ghosts already painted ("painted" : one bit each) stay so ; come in by its top door ("top") or its bottom one
	void start(std::uint32_t seed, int count, int x0, int y0, bool outlines, int painted, bool top);
	void stop() { m_room.reset(); m_plan.clear(); }
	// The tools : the room played from its door by its shortest way (ghosts::Solve), an action each half a Step, the trainer's steps forced
	// (the real ghosts, the real events and script) ; false : no room, no way
	bool solve();
	void update(unsigned int ellapsedTime);
	// The tools : the room and where all is (ghosts::Draw), "" : none
	std::string draw() const;
	bool active() const { return m_room.has_value(); }
	// Where its ghosts are drawn (pixels of the map : the top left of their block) and which are painted : their colours in the sketch
	// (Graphic/PaperLook : a stain around a restless one, its block in colours for a painted one)
	struct Shown {
		float x = 0.F, y = 0.F;
		bool painted = false;
	};
	std::vector<Shown> shown() const;

private:
	ghosts::Block trainer() const;
	ghosts::Block facing() const;
	std::string name(std::size_t k) const;
	void tell(const std::vector<std::string>& arguments);
	void touched();
	void show(std::size_t k);
	void follow(const ghosts::State& before, ghosts::Event event);
	void autoplay(unsigned int ellapsedTime);

	WorldState& m_worldState;
	std::optional<ghosts::Room> m_room;
	ghosts::State m_state;
	std::string m_map;
	int m_x0 = 0, m_y0 = 0;
	unsigned int m_clock = 0, m_grace = 0;
	std::vector<ghosts::Action> m_plan;
	std::size_t m_next = 0;
};
