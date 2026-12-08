#include "CaptureStyle.h"
#include <algorithm>
#include <sstream>
#include "Base/IO/Assets.h"

namespace {
	std::string Trimmed(const std::string& text) {
		const auto first = text.find_first_not_of(" \t\r\n");
		return first == std::string::npos ? std::string{} : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
	}
}

CaptureStyle CaptureStyle::Read(const std::string& ini) {
	auto style = CaptureStyle{};
	auto in = std::istringstream{ ini };
	auto section = std::string{};
	for (auto line = std::string{}; std::getline(in, line);) {
		line = Trimmed(line.substr(0, line.find(';')));
		if (line.empty() || line[0] == '#') {
			continue;
		}
		if (line[0] == '[') {
			section = Trimmed(line.substr(1, line.find(']') - 1));
			continue;
		}
		const auto equal = line.find('=');
		if (section != "Vessel" || equal == std::string::npos) {
			continue;
		}
		const auto key = Trimmed(line.substr(0, equal));
		const auto value = Trimmed(line.substr(equal + 1));
		try {
			if (key == "travel") {
				style.travel = value == "1" || value == "true";
			} else if (key == "appear") {
				style.appear = static_cast<unsigned int>(std::max(1, std::stoi(value)));
			} else if (key == "frames") {
				style.frames = std::max(1, std::stoi(value));
			} else if (key == "delay") {
				style.delay = static_cast<unsigned int>(std::max(1, std::stoi(value)));
			} else if (key == "scale") {
				style.scale = std::max(0.1F, std::stof(value));
			}
		} catch (const std::exception&) {
		}
	}
	return style;
}

const CaptureStyle& CaptureStyle::Get() {
	static const auto style = Read(ska::Assets::read("Data/Capture/style.ini").value_or(std::string{}));
	return style;
}
