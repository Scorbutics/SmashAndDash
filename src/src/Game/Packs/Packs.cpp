#include <cstdlib>
#include <sstream>
#include "Base/IO/Assets.h"
#include "Packs.h"

namespace {
	std::string Trimmed(const std::string& text) {
		const auto first = text.find_first_not_of(" \t\r\n");
		if (first == std::string::npos) {
			return {};
		}
		return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
	}
}

std::vector<std::string> packs::Roots(const char* asked, const std::optional<std::string>& file) {
	auto roots = std::vector<std::string>{};
	if (asked != nullptr) {
		// (";" when there is one : the paths of Windows hold ":")
		const auto text = std::string{ asked };
		const auto separator = text.find(';') != std::string::npos ? ';' : ':';
		auto in = std::istringstream{ text };
		auto root = std::string{};
		while (std::getline(in, root, separator)) {
			if (!Trimmed(root).empty()) {
				roots.push_back(Trimmed(root));
			}
		}
		return roots;
	}
	if (file) {
		auto in = std::istringstream{ *file };
		auto line = std::string{};
		while (std::getline(in, line)) {
			line = Trimmed(line.substr(0, line.find('#')));
			if (!line.empty()) {
				roots.push_back(line);
			}
		}
	}
	return roots;
}

std::vector<std::string> packs::Use() {
	auto roots = Roots(std::getenv("SAD_PACKS"), ska::Assets::read("packs.txt"));
	ska::Assets::layer(roots);
	return roots;
}
