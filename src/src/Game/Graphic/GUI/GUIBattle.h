#pragma once
#include <array>
#include <map>
#include <string>
#include <vector>
#include "Canvas.h"
#include "ScreenOverlay.h"
#include "ClashArena.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "Graphic/Texture.h"
#include "Graphic/Shader.h"
#include "../../Gameplay/Fight/BattleStage.h"

class BattleSystem;
class WorldState;
class FighterComponent;

namespace ska {
	class CameraSystem;
	class EntityManager;
	class DrawableContainer;
	class Renderer;
}

// Interface of a battle, as a fighting game : the bars of the two fighters at the top of the screen (the player on the
// left, the wild chromis on the right), the skills of the player at the bottom, the big announces ("COMBAT !", "K.O. !").
// In the map : the arena (an overlay : the player can leave it to flee), a ring under each fighter (blue : the player,
// red : the opponent), an arrow over the chromis of the player, the damage and the impacts of the hits.
class GUIBattle {
public:
	GUIBattle(ska::EntityManager& em, BattleStage& stage, const BattleSystem& battle, ska::CameraSystem& camera, WorldState& worldState);
	GUIBattle(const GUIBattle&) = delete;
	GUIBattle& operator=(const GUIBattle&) = delete;
	~GUIBattle();

	void graphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables);

	void renderTelegraphs(ska::Renderer& renderer) const;
	void renderGround(ska::Renderer& renderer) const;
	// Over the world, zoomed with it : the damage, the impacts, the arrow over the chromis of the player
	void renderWorldOverlay(ska::Renderer& renderer) const;
	void renderOverlay(ska::Renderer& renderer) const;

private:
	struct Sprite {
		ska::Point<int> position;
		int width = 0;
		int height = 0;
	};

	bool visible(ska::EntityId fighter) const;
	// The drawn sprite of a fighter on the screen
	Sprite sprite(ska::EntityId fighter) const;
	ska::Point<int> toScreen(ska::Point<float> world) const;

	void renderDeck(ska::Renderer& renderer) const;
	WorldState* m_worldState = nullptr;
	// The short names of the statistics (Data/Battle/texts.miniska statShort), asked once
	std::vector<std::string> m_statShort;
	mutable ska::Texture m_deck;
	mutable bool m_deckLoaded = false;
	mutable float m_deckOpen = 0.F;
	mutable unsigned int m_deckTime = 0;
	void renderArena(ska::Renderer& renderer) const;
	// The pieces of the interface (Data/Ui/hud/battle.miniska), laid out again when who fights, the skills or the item change,
	// and their values of this frame
	void layOut();
	void feedFighter(const std::string& key, ska::EntityId entity);
	void feedSlot(const std::string& key, float cooldown);
	void feedOutro();
	ScreenOverlay m_hud;
	ScreenOverlay m_outroCard;
	std::string m_laid;
	unsigned int m_serial = 0;
	bool m_outroShown = false;
	const std::string& name(ska::EntityId entity) const;
	// The sprite of a skill (Sprites/Fight/<id>.png : 2 x 2 frames), loaded at its first use
	const ska::Texture& skillSprite(int id) const;
	// The state of a fighter, nullptr when it does not fight (anymore)
	const FighterComponent* fighter(ska::EntityId entity) const;
	void renderBanner(ska::Renderer& renderer) const;
	// What the trainer says : a speech balloon over it (BattleStage::speech)
	void renderSpeech(ska::Renderer& renderer) const;
	// The cinematic of the skill the bond unleashes
	void renderCinematic(ska::Renderer& renderer) const;
	// The evolution of a chromis of the team over the battle (BattleStage::evolution)
	void renderEvolution(ska::Renderer& renderer) const;
	const ska::Texture& charset(int monster) const;
	static constexpr unsigned int OutroCardDelay = 350;
	static constexpr unsigned int OutroBarDelay = 750;
	static constexpr unsigned int OutroBarDuration = 1100;
	void renderMarks(ska::Renderer& renderer) const;
	void updateScreenShader(ska::Renderer& renderer) const;

	ska::EntityManager& m_entities;
	BattleStage& m_stage;
	// The next tick of the bar of the experience filling (the time of the phase, ms)
	unsigned int m_experienceTick = 0;
	const BattleSystem& m_battle;
	ska::CameraSystem& m_camera;
	Ui::Layer m_groundLayer;
	Ui::Layer m_worldOverlayLayer;
	Ui::Layer m_overlayLayer;
	// The names of the fighters (loaded at their first drawing)
	mutable std::map<ska::EntityId, std::string> m_names;
	ska::Texture m_ringPlayer;
	ska::Texture m_ringOpponent;
	ska::Texture m_arrow;
	ska::Texture m_impact;
	// The sprites of the contact skills (Sprites/Fight/<id>.png : 2 x 2 frames), loaded when used
	mutable std::map<int, ska::Texture> m_skillSprites;
	mutable std::map<int, ska::Texture> m_charsets;
	// Post-processing of the battle (Shaders/battle) : the colors split on the hits, gray and vignette on a K.O.
	mutable ska::Shader m_screenShader;
	mutable ska::Renderer* m_renderer = nullptr;
	// A clash (BattleStage::turn) : its battleground
	ClashArena m_arena;
	unsigned int m_time = 0;
};
