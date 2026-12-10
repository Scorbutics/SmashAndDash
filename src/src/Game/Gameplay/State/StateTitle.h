#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Base/IO/Readers/IniReader.h"
#include "Core/State/StateBase.h"
#include "../../Graphic/GUI/Canvas.h"
#include "Core/Data/Events/InputKeyEvent.h"
#include "Core/Data/Events/InputMouseEvent.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Data/Events/GameEvent.h"
#include "Core/Point.h"
#include "Base/Patterns/SubObserver.h"
#include "Graphic/Texture.h"
#include "../CreatureGameEventDispatcher.h"

namespace chunks {
	class WorldGeneration;
}

// The title screen : continue a save (the most recent first) or start a new game ; the loading screen of a world being
// generated (away from the game : a thread, the world worker on the web ; the progress is drawn). Then the game plays the save
// (start). A save can be removed (Backspace on it, or its button), once confirmed. Keys : up / down (W S, the arrows),
// Return or Space, Escape or Backspace to go back ; the mouse.
class StateTitle :
	public ska::StateBase,
	public ska::SubObserver<ska::InputKeyEvent>,
	public ska::SubObserver<ska::InputMouseEvent>,
	public ska::SubObserver<ska::GameEvent> {
public:
	// direct : a save to play at once (generated first when its world is to generate), else the menu
	StateTitle(CreatureGameEventDispatcher& ged, std::function<void(const std::string&)> start, const std::string& direct = "");
	~StateTitle() override;

protected:
	void onGraphicUpdate(unsigned int ellapsedTime, ska::DrawableContainer& drawables) override;

private:
	struct Entry {
		std::string label;
		std::string detail;
		std::string save; // empty : a new game
		std::string missing; // the packs it needs that are not in play : not played
	};
	enum class Mode { Menu, Confirm, Loading, Started, Failed };

	bool onKey(ska::InputKeyEvent& event);
	bool onMouse(ska::InputMouseEvent& event);
	bool onGameEvent(ska::GameEvent& event);
	void choose(const Entry& entry);
	// A text of the title (Data/Ui/title.ini)
	std::string text(const std::string& key) const;
	void listEntries();
	// The removal of a save : asked, then answered (0 : kept, 1 : removed)
	void askRemoval(const std::string& save);
	void answerRemoval(bool remove);
	void play(const std::string& save);
	ska::Rectangle entryBox(std::size_t index) const;
	ska::Rectangle removeBox(std::size_t index) const;
	ska::Rectangle confirmBox(std::size_t index) const;

	void render(Ui::Canvas& canvas) const;
	void renderBackground(Ui::Canvas& canvas) const;
	void renderMenu(Ui::Canvas& canvas) const;
	void renderConfirm(Ui::Canvas& canvas) const;
	void renderLoading(Ui::Canvas& canvas) const;

	std::function<void(const std::string&)> m_start;
	Mode m_mode = Mode::Menu;
	std::vector<Entry> m_entries;
	Ui::ChoiceList m_choices;
	Ui::ChoiceList m_confirm;
	std::string m_removed; // the save whose removal is asked
	std::string m_notice;  // why a save could not be removed, which packs a save chosen was played with
	std::string m_warned;  // the save whose packs not in play were told (chosen again : played)
	bool m_lastBack = true;
	unsigned int m_askedAt = 0;

	std::string m_save;
	long long m_seed = 0;
	// The world being generated (a thread, the world worker on the web : the screen goes on being drawn)
	std::unique_ptr<chunks::WorldGeneration> m_writer;
	int m_framesShown = 0;
	std::string m_error;

	ska::Point<int> m_screen{ 1120, 640 };
	unsigned int m_time = 0;
	// The pictures of the title (Menu/title, tools/assets/title3d.sh) : the backdrop, the clouds that drift, the hero
	ska::Texture m_backdrop;
	ska::Texture m_clouds;
	ska::Texture m_hero;
	Ui::Layer m_layer;
	ska::IniReader m_texts;
};
