#pragma once

// The texts of the interface bigger : an upright phone (the page of the web : the game is drawn small there), or SAD_LARGE_TEXT=1.
// The scripts ask it to lay out their screens (game.screen large).
namespace Ui {
	bool LargeText();
	// The size a text of the interface is drawn at
	unsigned int TextSize(unsigned int size);
	// The page shows the buttons of its pad that apply (shell.html : the same numbers)
	enum class Pad { Map = 0, Battle = 1, Menu = 2 };
	void TellPad(Pad pad);
	// The pad of a touch screen lies over the picture (a phone held sideways ; SAD_PAD_OVER=1 natively) : its corners at the bottom are its
	bool PadOverPicture();
}
