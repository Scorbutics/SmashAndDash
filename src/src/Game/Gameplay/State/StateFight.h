#pragma once
#include <memory>

#include "Graphic/System/CameraSystem.h"
#include "Base/IO/Readers/IniReader.h"
#include "../Data/CreatureDescriptor.h"
#include "../System/VesselSystem.h"
#include "../../Physic/System/SkillEntityCollisionResponse.h"
#include "../Fight/BattleStage.h"
#include "../Fight/BattleSounds.h"
#include "../../Graphic/GUI/GUIBattle.h"
#include "../Fight/SkillFactory.h"
#include "StateFightLoading.h"
#include "Core/State/StateBase.h"
#include "Core/ECS/Basics/Input/InputComponent.h"

class WorldState;
class FightComponent;
class SkillDescriptor;
class SkillsHolderComponent;
class ClashSystem;
class BattleRules;
class BattleSystem;
class MapLooks;

namespace ska {
	class Window;
	class TaskQueue;
}

class StateFight :
	public ska::StateBase {
public:
	StateFight(CustomEntityManager& em, CreatureGameEventDispatcher& ged, WorldState& ws, ska::Point<int> fightPos, FightComponent fc);
	StateFight(const StateFight&) = delete;
	StateFight& operator=(const StateFight&) = delete;

	~StateFight() override;

	// The room between the trainer and the wild chromis when the battle starts (blocks) : the wild chromis touched jumps
	// back
	static constexpr int IntroGap = 3;

protected:
	virtual void beforeLoad(ska::State* lastScene) override;
	virtual void beforeUnload() override;
	void onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) override;

private:
	bool onGameEvent(ska::GameEvent& ge);
	// The steps of beforeLoad
	void addMapSystems();
	void setUpStage(BattleRules& rules);
	BattleSystem& addBattleSystems(BattleRules& rules, unsigned int blockSize);
	void loadFighters(BattleRules& rules, BattleSystem& battle);
	void takeControls();
	void queueIntro();

	CreatureGameEventDispatcher& m_eventDispatcher;
	CustomEntityManager& m_entityManager;
	
	WorldState& m_worldState;
	CreatureDescriptor m_descriptor;

	ska::CameraSystem* m_cameraSystem;
	// Owned by the logics of the state
	ClashSystem* m_clash = nullptr;
	// The map under the battle looks as the map (shared : as StateMap's)
	std::shared_ptr<MapLooks> m_looks;

	const int m_opponentScriptId;
	const int m_creatureScriptId;
	const int m_opponentLevel;
	const int m_creatureExperience;
	const int m_creatureHp;
	const int m_creatureTeamIndex;
	const ska::Point<int> m_creaturePosition;
	const ska::IniReader m_opponent;
	const ska::IniReader m_creature;
	const ska::EntityId m_creatureId;
	const ska::EntityId m_trainerId;
	const ska::EntityId m_opponentId;

	bool m_sceneLoaded;
	int m_loadState;

	ska::InputComponent* m_ic;
	ska::InputComponent m_input;
	// Where the capture item of the intro opened (world pixels)
	ska::Point<float> m_landing;
	// Where the trainer was as the battle began

	SkillFactory m_skillFactory;
	StateFightLoading m_loader;
	ska::Point<int> m_fightPos;
	ska::Point<int> m_screenSize;
	// State of the battle, shared by its systems and its interface
	BattleStage m_stage;
	BattleSounds m_sounds;
	// The other wild chromis of the battle (a group) : created for the battle, removed after it
	const std::vector<std::pair<int, unsigned int>> m_companionsData;
	std::vector<ska::EntityId> m_companions;
	// The lair the wild chromis guards (Levels/lair.miniska) : won, its game variable is set (it is not placed again)
	std::string m_opponentLair;
	// The members of the pack set aside during the battle (FightComponent::joined)
	std::vector<std::pair<ska::EntityId, ska::Point<float>>> m_joined;
	const bool m_canFlee;
	const bool m_trainerBattle;
	// The grade of the wild chromis (Mobs/Grade.h)
	const Grade m_opponentGrade;
	// The music of the battle played over the one of the map (back to it at the end)
	bool m_musicPushed = false;
	const std::vector<Grade> m_companionGrades;
	void createCompanions(BattleRules& rules);
	// The others of the team able to fight now ; one of them comes in at the place of the chromis of the player
	std::vector<BenchMember> bench() const;
	bool switchTo(int index);
	// The trainer does not block the fighters during the battle (its physics shape becomes a sensor)
	void trainerBlocks(bool blocks);
	// It followed the fight, through the walls : closed in where it stands, back where it was
	void freeTrainer();
	void freeWild();
	// The intro : the points of the throw of the capture item, from the trainer to the block next to the wild chromis
	std::pair<ska::Point<float>, ska::Point<float>> throwPath();
	// An entity removed after the battle : its physics body goes away first (the space keeps the bodies of the removed
	// entities, and the map is not loaded again after a battle)
	void park(ska::EntityId entity);
	// The block where the chromis of the player lands : next to the wild chromis, on the side of the trainer
	ska::Point<int> landingBlock();


};
