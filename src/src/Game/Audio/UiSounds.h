#pragma once

// The sounds of the interface (Sounds/<file> : tools/assets/audio.py, sfx.py), played over the music : the focus that moves, a
// choice made, back, a tab (the edges of a screen), a dialog that opens and its next page, a choice refused. The files are read at
// the first sound ; a file missing : nothing
enum class UiSound { Cursor, Select, Back, Tab, Open, Page, Refuse, Count };

namespace UiSounds {
	void play(UiSound sound, float gain = 1.F);
}
