#pragma once
#include <string>

// How the trainer sends its creatures out, calls them back and captures them : its vessel (Data/Capture/style.ini, the base's :
// the brush, an ink ring painted on its target ; a pack's : its own, ex the Kanto pack's ball thrown). Its pictures and sounds are
// files of their role, a pack has its own in their place : Sprites/Capture/vessel.png (its frames side by side, square), vessel-open.png
// (open : the creature comes out, or broke free), vessel-burst.png (the light of the opening) ; Sounds/capture_throw, _in, _drop,
// _shake, _caught, _open (.wav). Plain C++ (the file read through ska::Assets).
struct CaptureStyle {
	// The vessel goes from the trainer to its target on an arc (thrown) ; false : it appears on its target, painted there in
	// "appear" ms (its frames played once), and called back it fades where the creature was
	bool travel = false;
	unsigned int appear = 600;
	// Its frames in vessel.png, each "delay" ms (thrown : looped ; painted : once)
	int frames = 1;
	unsigned int delay = 70;
	// Drawn this much bigger than its frame on the map (the clash : bigger still, by the size of its fighters)
	float scale = 1.5F;

	// The style of this game (the top pack's file ; read once)
	static const CaptureStyle& Get();
	// A style from the text of its file
	static CaptureStyle Read(const std::string& ini);

	static constexpr const char* Vessel = "./Sprites/Capture/vessel.png";
	static constexpr const char* Open = "./Sprites/Capture/vessel-open.png";
	static constexpr const char* Burst = "./Sprites/Capture/vessel-burst.png";
};
