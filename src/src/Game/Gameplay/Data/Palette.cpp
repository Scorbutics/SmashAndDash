#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include "Palette.h"

namespace {
	std::string Trim(const std::string& text) {
		const auto first = text.find_first_not_of(" \t\r");
		return first == std::string::npos ? std::string{} : text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
	}
}

void Ui::Palette::read(std::istream& file) {
	auto section = std::string{};
	auto raw = std::string{};
	while (std::getline(file, raw)) {
		const auto line = Trim(raw);
		if (line.empty() || line[0] == ';') {
			continue;
		}
		if (line[0] == '[') {
			section = line;
			continue;
		}
		const auto equal = line.find('=');
		if (equal == std::string::npos || (section != "[Color]" && section != "[Panel]")) {
			throw std::runtime_error("theme : \"" + line + "\" is not a line of [Color] or [Panel]");
		}
		const auto name = Trim(line.substr(0, equal));
		const auto value = Trim(line.substr(equal + 1));
		if (const auto space = section == "[Panel]" ? value.find(' ') : std::string::npos; space != std::string::npos) {
			m_corners[name] = std::atoi(value.c_str() + space);
		}
		const auto added = section == "[Color]" ? m_colors.emplace(name, ParseColor(value)).second : m_panels.emplace(name, value.substr(0, value.find(' '))).second;
		if (!added) {
			throw std::runtime_error("theme : \"" + name + "\" is there twice");
		}
	}
}

const Ui::Color4& Ui::Palette::color(const std::string& name) const {
	const auto found = m_colors.find(name);
	if (found == m_colors.end()) {
		throw std::runtime_error("no colour \"" + name + "\" in the theme (Data/Ui/theme.ini)");
	}
	return found->second;
}

const std::string& Ui::Palette::panel(const std::string& name) const {
	const auto found = m_panels.find(name);
	if (found == m_panels.end()) {
		throw std::runtime_error("no panel \"" + name + "\" in the theme (Data/Ui/theme.ini)");
	}
	return found->second;
}

int Ui::Palette::corner(const std::string& name) const {
	const auto found = m_corners.find(name);
	return found == m_corners.end() ? 0 : found->second;
}

Ui::Color4 Ui::Palette::parse(const std::string& text) const {
	if (!text.empty() && text[0] == '#') {
		return ParseColor(text);
	}
	const auto slash = text.find('/');
	auto found = color(text.substr(0, slash));
	if (slash != std::string::npos) {
		const auto percents = text.substr(slash + 1);
		if (percents.empty() || percents.size() > 3 || percents.find_first_not_of("0123456789") != std::string::npos) {
			throw std::runtime_error("\"" + text + "\" : the opacity of a colour is in percents (ink/90)");
		}
		found.a = static_cast<unsigned char>(found.a * std::min(100, std::stoi(percents)) / 100);
	}
	return found;
}

const Ui::Palette& Ui::GamePalette() {
	static const auto palette = []() {
		auto file = std::ifstream{ "./Data/Ui/theme.ini" };
		if (!file) {
			throw std::runtime_error("the theme of the interface is missing (Data/Ui/theme.ini)");
		}
		auto read = Palette{};
		read.read(file);
		return read;
	}();
	return palette;
}
