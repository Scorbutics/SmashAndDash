#pragma once
#include <string>
#include "Base/IO/Readers/IniReader.h"
#include "../Gameplay/Mobs/Grade.h"

// The musics of the game (Data/Music/music.ini ; SCRIPTING.md "The music") : of a place (by the name of its map), of a battle (by the grade
// of the wild chromis), the jingles (Music/Jingles/<name>.ogg, Audio.jingle). A music not named, or its file missing : the one of the world
class Musics {
public:
	Musics();
	// The music of a map : its kind, the word after "w_" (w_room_..., w_arbre_..., w_croquis ; w_253_247 : the world)
	std::string place(const std::string& map) const;
	// The music of a battle against a wild chromis of that grade ("pack" : a leader and its pack ; "" : the music goes on)
	std::string battle(Grade grade, bool pack) const;
	// A music by its name in [Music] (Audio.music ; "" : none)
	std::string named(const std::string& name) const;
	// A jingle (Music/Jingles/<name>.ogg ; "" : none)
	static std::string jingle(const std::string& name);
	// The kind of a map (place)
	static std::string kind(const std::string& map);

private:
	std::string file(const std::string& path) const;
	ska::IniReader m_data;
};
