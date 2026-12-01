#pragma once
#include <string>
#include <vector>
#include "Runtime/Value/NodeValue.h"
#include "ScreenPainter.h"
#include "../../Gameplay/Data/ScreenModel.h"

class WorldState;

// A piece of the interface over the map or a battle (a banner, a message, the panels of the fighters) : a script lays it out
// (Data/Ui/hud : its functions are called when what it shows changes, they add the nodes with game.screen), the game gives its
// values (model().set), draws and moves it each frame. A script that fails is logged once : the piece is not drawn.
class ScreenOverlay {
public:
	ScreenOverlay(WorldState& worldState, std::string file);
	ScreenOverlay(const ScreenOverlay&) = delete;
	ScreenOverlay& operator=(const ScreenOverlay&) = delete;

	// Emptied, to be laid out again for the size of the screen
	void begin();
	// Calls a function of the script, its nodes are added to the piece : false when it failed
	bool call(const std::string& function, std::vector<ska::NodeValue> arguments = {});
	// What a function of the script answers (a number), without nodes
	int ask(const std::string& function, std::vector<ska::NodeValue> arguments, int fallback);
	void clear() { m_model.close(); }

	bool built() const { return m_model.active(); }
	// The size of the screen is not the one it was laid out for
	bool stale() const;
	Ui::ScreenModel& model() { return m_model; }
	ska::Rectangle item(const std::string& key) const;
	void render(Ui::Canvas& canvas, unsigned int time, unsigned char alpha = 255, int dx = 0, int dy = 0) const;

private:
	WorldState& m_worldState;
	std::string m_file;
	Ui::ScreenModel m_model;
	Ui::ScreenPainter m_painter;
	bool m_failed = false;
};
