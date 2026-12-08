#pragma once
#include "../OfFighters.h"
#include "Base/Patterns/SubObserver.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/Inputs/InputToggle.h"
#include "Core/ECS/System.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Core/ECS/Basics/Physic/ForceComponent.h"
#include "Core/ECS/Basics/Physic/MovementComponent.h"
#include "Core/ECS/Basics/Graphic/AnimationComponent.h"
#include "Core/ECS/Basics/Input/InputComponent.h"
#include "Graphic/GraphicComponent.h"
#include "../BattleComponent.h"
#include "../BattleStage.h"
#include "../FighterComponent.h"
#include "../../CreatureGameEventDispatcher.h"

class WorldState;

// The fighters of a battle, each logic update, as in a fighting game : they walk at a constant speed and stop at once
// (no sliding, no running) : the player with the direction keys, the AI as its script decided (BattleStage intent :
// approach, retreat, sidestep). They cannot move during an attack (startup, lunge, recovery) nor when stunned ; a hit
// pushes them back. They face each other. Everything stops during a hit stop. The AI stays in the arena.
// Their drawing shows what happens : white flash and blinking when hit, preparation and lunge of an attack, K.O.
class FighterSystem :
	public OfFighters<ska::System<
		ska::RequiredComponent<ska::PositionComponent, ska::HitboxComponent, ska::ForceComponent, ska::AnimationComponent, ska::GraphicComponent, BattleComponent, FighterComponent>,
		ska::PossibleComponent<ska::InputComponent, ska::MovementComponent>>>,
	public ska::SubObserver<ska::InputKeyEvent> {
public:
	FighterSystem(ska::EntityManager& em, CreatureGameEventDispatcher& ged, WorldState& ws, BattleStage& stage);
	FighterSystem(const FighterSystem&) = delete;
	FighterSystem& operator=(const FighterSystem&) = delete;
	~FighterSystem() override = default;

	static constexpr unsigned int FlashDuration = 150;
	static constexpr unsigned int ReleaseDuration = 140;
	// The afterimages of the dashes of a skill : one every (milliseconds)
	static constexpr unsigned int GhostPeriod = 35;

	// The attack its opponent prepares spreads around or in front of it : it dodges away from it, not aside
	bool spreading(ska::EntityId opponent);

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	bool onKeyInputEvent(ska::InputKeyEvent& event);
	ska::Point<float> keysDirection() const;
	void control(ska::EntityId entity, FighterComponent& fighter, unsigned int ellapsedTime);
	// The steps of control
	void tickTimers(ska::EntityId entity, FighterComponent& fighter, unsigned int delta, unsigned int ellapsedTime);
	ska::Point<float> keepOutOfWalls(ska::EntityId entity, FighterComponent& fighter);
	void watchFleeing(FighterComponent& fighter, ska::Point<float> position, ska::Point<float> keys, bool canMove, unsigned int ellapsedTime);
	ska::Point<float> chooseMove(FighterComponent& fighter, ska::Point<float> position, ska::Point<float> toOpponent, ska::Point<float> keys, bool canMove, unsigned int delta);
	void dodge(ska::EntityId entity, FighterComponent& fighter, ska::Point<float> toOpponent, bool canMove, float scale, ska::Point<float>& velocity);
	void dashSkill(ska::EntityId entity, FighterComponent& fighter, ska::Point<float> position, ska::Point<float> toOpponent, float scale, unsigned int delta, ska::Point<float>& velocity);
	void pushBack(FighterComponent& fighter, float scale, unsigned int delta, ska::Point<float>& velocity);
	void turn(ska::EntityId entity, FighterComponent& fighter, ska::Point<float> move, ska::Point<float> toOpponent);
	void setVelocity(ska::EntityId entity, ska::Point<float> velocity);
	void face(ska::EntityId entity, ska::Point<float> direction);
	void draw(ska::EntityId entity, FighterComponent& fighter);
	// The changes of its statistics and its status over time
	void updateEffects(ska::EntityId entity, FighterComponent& fighter, unsigned int delta);

	ska::EntityManager& m_entities;
	WorldState& m_worldState;
	BattleStage& m_stage;
	// The direction keys held (several input contexts send their keys : any of them since the last update)
	ska::InputToggleContainer m_toggles;
	ska::InputToggleContainer m_receivedToggles;
	bool m_received = false;
	bool m_dodgeKey = false;
	unsigned int m_time = 0;
	// The walk power of the chromis of the player (its InputComponent) : the keys move it through this system in a
	// battle, its power is given back at the end
	float m_playerPower = -1.F;
};
