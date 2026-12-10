#pragma once
#include <map>
#include <string>

// Files the game makes from others, read in place of theirs (ex : Data/World/lands.miniska, gathered from the files of the lands,
// World/Hooks/ScriptHooks GatheredLands) : served by the filter of the packs (Packs.cpp Use) whatever path names them ("./Data/...",
// the absolute path of a "wd:" import). Set before the threads that read start. Header only : who serves needs nothing else.
namespace packs {
	inline std::map<std::string, std::string>& Served() {
		static auto served = std::map<std::string, std::string>{};
		return served;
	}

	// "path" relative to the folder of the game ; an empty text : none any more
	inline void Serve(const std::string& path, std::string text) {
		if (text.empty()) {
			Served().erase(path);
		} else {
			Served()[path] = std::move(text);
		}
	}

	// What is served for a path as read (none : nullptr)
	inline const std::string* ServedFor(const std::string& path) {
		for (const auto& [relative, text] : Served()) {
			if (path == relative || (path.size() > relative.size() && path.compare(path.size() - relative.size(), relative.size(), relative) == 0
				&& path[path.size() - relative.size() - 1] == '/')) {
				return &text;
			}
		}
		return nullptr;
	}
}
