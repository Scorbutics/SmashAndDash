#pragma once
#include <memory>
#include <string>
#include "Audio/Music.h"
#include "Core/ECS/System.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "../../PokemonGameEventDispatcher.h"
#include "../BattleComponent.h"
#include "../BattleStage.h"
#include "../FighterComponent.h"

class BattleRules;
class WorldState;

// The clashes of the real time battle (BattleStage::turn), a cross-over of the first games and the fighting games. Rare :
// one a fight at most. The attacks of the Pokemon of the player and its opponent that meet raise a tension, its top is a clash ; a
// strong one (a grade) has its clash at half its hit points (Data/Battle/clash.miniska decides). The battle stops : the impact, the camera dives on them,
// the map around breaks, a screen "VS", a battleground rebuilt with its tiles, its own music (drawn by ClashArena). The turn
// itself is a script, Data/Battle/turn.miniska : the chain of three skills, who acts first, the bag, the statuses and the
// interface. An opening (a dodge at the last moment) has no screen : a moment of slow motion, its opponent stunned. It gives orders (game.clash : act, hurt, use an item, knock out), played here : the animations, the sounds, the
// hits. The script over (or failed), the turn ends.
class ClashSystem :
	public ska::System<ska::RequiredComponent<FighterComponent, BattleComponent, ska::PositionComponent, ska::HitboxComponent>, ska::PossibleComponent<>> {
public:
	static constexpr auto ScriptFile = "./Data/Battle/turn.miniska";

	ClashSystem(ska::EntityManager& em, PokemonGameEventDispatcher& ged, WorldState& worldState, BattleStage& stage, unsigned int blockSize);
	ClashSystem(const ClashSystem&) = delete;
	ClashSystem& operator=(const ClashSystem&) = delete;
	~ClashSystem() override = default;

	// The battle is left during a clash : it ends (the interface, the music of the map again). Not in the destructor : when
	// the game quits, what it uses (the map, the state of the battle) is destroyed before the systems
	void leave();

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	bool standing(ska::EntityId entity) const;
	ska::Point<float> center(ska::EntityId entity) const;
	// The skill it is attacking with (its startup, its lunge), -1 : none
	int attacking(ska::EntityId entity) const;
	// A clash or an opening starts now
	void watch();
	void start(ska::EntityId opponent, int opponentSkill);
	void open(ska::EntityId enemy);
	void step(BattleTurn::Step step);
	// The steps before the rounds : their sounds on time
	void intro(unsigned int before, unsigned int now);
	// The entity of a side of the turn (0 the player, 1 the opponent)
	ska::EntityId side(int side) const;
	// An order of the script starts, goes on
	void take();
	void play(unsigned int before);
	// The action before is not shown any more
	void clear();
	void act();
	void hit();
	void useItem();
	void playItem(unsigned int before);
	void hurt();
	void wear();
	// The strongest skill that hits (a clash asked by a script)
	int strongest(ska::EntityId entity) const;
	std::string name(ska::EntityId entity) const;
	void end();
	// The music of the clash, the music of the map again
	void music(bool clash);
	// The buttons of the map (they would stay over the battleground)
	void interface(bool hidden);

	ska::EntityManager& m_entities;
	PokemonGameEventDispatcher& m_ged;
	WorldState& m_worldState;
	BattleRules& m_rules;
	BattleStage& m_stage;
	float m_blockSize;
	ska::Music m_music;
	bool m_musicPlayed = false;
	// Battle time, the end of the last turn
	unsigned long m_time = 0;
	unsigned long m_lastTurn = 0;
	bool m_hadTurn = false;
	// The tension of the fight (100 : a clash at the next meeting), its clash was played ; the turning point of a strong one
	int m_tension = 0;
	bool m_clashed = false;
	int m_turningGrade = 0;
	int m_turning = 0;
	unsigned int m_turns = 0;
	// What was seen last frame : the dash of the Pokemon of the player, two attacks at once
	bool m_dashing = false;
	bool m_bothAttacking = false;
	// The script of the turn is over
	std::shared_ptr<bool> m_over;
};
