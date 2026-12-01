#pragma once

// The texts of the interface bigger : an upright phone (the page of the web : the game is drawn small there), or SAD_LARGE_TEXT=1.
// The scripts ask it to lay out their screens (game.screen large).
namespace Ui {
	bool LargeText();
	// The size a text of the interface is drawn at
	unsigned int TextSize(unsigned int size);
	// The page hides what a menu does not need (the buttons of the skills of its pad)
	void TellMenu(bool open);
}
