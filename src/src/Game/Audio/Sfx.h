#pragma once
#include <string>

// A sound of Sounds/ by its name (<name>.wav, else <name>.ogg : tools/assets/sfx.py), played once over the music ; read at its
// first time, kept. A file missing : nothing
namespace Sfx {
	void play(const std::string& name, float gain = 1.F);
}
