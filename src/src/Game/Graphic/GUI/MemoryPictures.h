#pragma once
#include <map>
#include <string>
#include <utility>
#include "../../Gameplay/World/Generation/Png.h"

// Pictures made by the game for the screens of the scripts, never written to a file (Map.journey : the carnet de route). A kind keeps its
// last picture only ; its name changes with each one ("memory:<kind>:<n>"), the screens draw it as an image (Screen.image : ScreenPainter).
namespace Ui {
	class MemoryPictures {
	public:
		static constexpr auto Prefix = "memory:";

		static std::string put(const std::string& kind, worldgen::RgbImage image) {
			auto& entry = store()[kind];
			entry.first++;
			entry.second = std::move(image);
			return Prefix + kind + ":" + std::to_string(entry.first);
		}

		// The picture of a name, nullptr : not a memory picture, or not the last of its kind
		static const worldgen::RgbImage* get(const std::string& name) {
			const auto kind = kindOf(name);
			const auto found = store().find(kind);
			if (kind.empty() || found == store().end() || name != Prefix + kind + ":" + std::to_string(found->second.first)) {
				return nullptr;
			}
			return &found->second.second;
		}

		// "" : not a memory picture
		static std::string kindOf(const std::string& name) {
			const auto prefix = std::string{ Prefix };
			const auto colon = name.rfind(':');
			if (name.compare(0, prefix.size(), prefix) != 0 || colon == std::string::npos || colon < prefix.size()) {
				return "";
			}
			return name.substr(prefix.size(), colon - prefix.size());
		}

	private:
		static std::map<std::string, std::pair<unsigned int, worldgen::RgbImage>>& store() {
			static auto pictures = std::map<std::string, std::pair<unsigned int, worldgen::RgbImage>>{};
			return pictures;
		}
	};
}
