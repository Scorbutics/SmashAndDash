#include <algorithm>
#include <cstdlib>
#include <sstream>
#include "Base/IO/Assets.h"
#include "Packs.h"
#include "Served.h"

namespace {
	std::string Trimmed(const std::string& text) {
		const auto first = text.find_first_not_of(" \t\r\n");
		if (first == std::string::npos) {
			return {};
		}
		return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
	}

	// "1-151,160" : 1 to 151, 160 (a part that is not a number nor two : left out)
	std::vector<packs::Range> Ranges(const std::string& text) {
		auto ranges = std::vector<packs::Range>{};
		auto in = std::istringstream{ text };
		for (auto part = std::string{}; std::getline(in, part, ',');) {
			part = Trimmed(part);
			const auto dash = part.find('-', 1);
			try {
				const auto first = std::stoi(part.substr(0, dash));
				const auto last = dash == std::string::npos ? first : std::stoi(part.substr(dash + 1));
				if (last >= first) {
					ranges.push_back({ first, last });
				}
			} catch (const std::exception&) {
			}
		}
		return ranges;
	}

	bool Overlap(const std::vector<packs::Range>& a, const std::vector<packs::Range>& b, packs::Range& both) {
		for (const auto& x : a) {
			for (const auto& y : b) {
				if (x.first <= y.last && y.first <= x.last) {
					both = { std::max(x.first, y.first), std::min(x.last, y.last) };
					return true;
				}
			}
		}
		return false;
	}

	std::string Text(const packs::Range& range) {
		return range.first == range.last ? std::to_string(range.first) : std::to_string(range.first) + "-" + std::to_string(range.last);
	}

	std::vector<std::pair<std::string, std::string>>& Lexicon() {
		static auto lexicon = std::vector<std::pair<std::string, std::string>>{};
		return lexicon;
	}

	std::vector<packs::Pack>& Played() {
		static auto played = std::vector<packs::Pack>{};
		return played;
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

namespace {
	std::string FolderName(std::string root) {
		while (!root.empty() && (root.back() == '/' || root.back() == '\\')) {
			root.pop_back();
		}
		return root.substr(root.find_last_of("/\\") + 1);
	}
}

std::vector<std::string> packs::Laid(const std::vector<std::string>& builtin, const std::vector<std::string>& chosen) {
	const auto left = [&chosen](const std::string& root) {
		return std::any_of(chosen.begin(), chosen.end(), [&root](const std::string& c) { return c.size() > 1 && c[0] == '-' && c.substr(1) == FolderName(root); });
	};
	auto laid = std::vector<std::string>{};
	for (const auto& root : builtin) {
		if (!left(root)) {
			laid.push_back(root);
		}
	}
	for (const auto& root : chosen) {
		if (root.empty() || root[0] == '-') {
			continue;
		}
		if (std::none_of(builtin.begin(), builtin.end(), [&root](const std::string& b) { return FolderName(b) == FolderName(root); })) {
			laid.push_back(root);
		}
	}
	return laid;
}

packs::Pack packs::Read(const std::string& root, const std::optional<std::string>& ini) {
	auto pack = Pack{};
	pack.root = root;
	auto name = root;
	while (!name.empty() && (name.back() == '/' || name.back() == '\\')) {
		name.pop_back();
	}
	pack.id = name.substr(name.find_last_of("/\\") + 1);
	if (!ini) {
		return pack;
	}
	auto in = std::istringstream{ *ini };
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
		if (section != "Pack" || equal == std::string::npos) {
			continue;
		}
		const auto key = Trimmed(line.substr(0, equal));
		const auto value = Trimmed(line.substr(equal + 1));
		if (key == "id" && !value.empty()) {
			pack.id = value;
		} else if (key == "species") {
			pack.species = Ranges(value);
		} else if (key == "items") {
			pack.items = Ranges(value);
		} else if (key == "sprites") {
			pack.sprites = Ranges(value);
		} else if (key == "requires") {
			auto ids = std::istringstream{ value };
			for (auto id = std::string{}; std::getline(ids, id, ',');) {
				if (!Trimmed(id).empty()) {
					pack.required.push_back(Trimmed(id));
				}
			}
		} else if (key == "roster") {
			pack.exclusive = value == "exclusive";
		} else if (key == "packs") {
			auto roots = std::istringstream{ value };
			for (auto root = std::string{}; std::getline(roots, root, ',');) {
				if (!Trimmed(root).empty()) {
					pack.builtin.push_back(Trimmed(root));
				}
			}
		}
	}
	return pack;
}

std::vector<std::string> packs::Conflicts(const std::vector<Pack>& packs) {
	auto conflicts = std::vector<std::string>{};
	for (auto a = std::size_t{ 0 }; a < packs.size(); a++) {
		for (auto b = a + 1; b < packs.size(); b++) {
			auto both = Range{};
			if (packs[a].id == packs[b].id) {
				conflicts.push_back("two packs are \"" + packs[a].id + "\" (" + packs[a].root + ", " + packs[b].root + ")");
			}
			if (Overlap(packs[a].species, packs[b].species, both)) {
				conflicts.push_back("the species " + Text(both) + " are both " + packs[a].id + "'s and " + packs[b].id + "'s");
			}
			if (Overlap(packs[a].items, packs[b].items, both)) {
				conflicts.push_back("the items " + Text(both) + " are both " + packs[a].id + "'s and " + packs[b].id + "'s");
			}
			if (Overlap(packs[a].sprites, packs[b].sprites, both)) {
				conflicts.push_back("the pictures of skills " + Text(both) + " are both " + packs[a].id + "'s and " + packs[b].id + "'s");
			}
		}
	}
	return conflicts;
}

std::vector<std::string> packs::Unmet(const std::vector<Pack>& below, const Pack& pack) {
	auto unmet = std::vector<std::string>{};
	for (const auto& id : pack.required) {
		if (std::none_of(below.begin(), below.end(), [&id](const Pack& p) { return p.id == id; })) {
			unmet.push_back(id);
		}
	}
	return unmet;
}

std::vector<std::pair<std::string, std::string>> packs::Over(std::vector<std::pair<std::string, std::string>> below, const std::vector<std::pair<std::string, std::string>>& top) {
	for (const auto& word : top) {
		const auto there = std::find_if(below.begin(), below.end(), [&word](const auto& w) { return w.first == word.first; });
		if (there != below.end()) {
			there->second = word.second;
		} else {
			below.push_back(word);
		}
	}
	return below;
}

std::string packs::OwnerOf(const std::vector<Pack>& packs, const int species) {
	for (const auto& pack : packs) {
		for (const auto& range : pack.species) {
			if (species >= range.first && species <= range.last) {
				return pack.id;
			}
		}
	}
	return {};
}

std::vector<packs::Pack> packs::Use(std::vector<std::string>& errors) {
	// (Read before the packs are laid : the base's own files)
	ska::Assets::layer({});
	auto played = std::vector<Pack>{ Read("", ska::Assets::read("Data/Packs/base.ini")) };
	played.front().id = played.front().id.empty() ? "base" : played.front().id;
	for (const auto& root : Laid(played.front().builtin, Roots(std::getenv("SAD_PACKS"), ska::Assets::read("packs.txt")))) {
		auto pack = Read(root, ska::Assets::read(root + "/pack.ini"));
		const auto unmet = Unmet(played, pack);
		if (!unmet.empty()) {
			errors.push_back("the pack " + root + " is left out : it needs the pack " + unmet.front() + " under it");
			continue;
		}
		played.push_back(pack);
		const auto conflicts = Conflicts(played);
		if (!conflicts.empty()) {
			played.pop_back();
			errors.push_back("the pack " + root + " is left out : " + conflicts.front());
		}
	}
	auto merged = std::vector<std::string>{};
	auto in = ska::Assets::stream("Data/Packs/merge.txt");
	for (auto line = std::string{}; std::getline(in, line);) {
		line = Trimmed(line.substr(0, line.find('#')));
		if (!line.empty()) {
			merged.push_back(line);
		}
	}
	auto layers = std::vector<ska::Assets::Layer>{};
	for (auto k = std::size_t{ 1 }; k < played.size(); k++) {
		layers.push_back({ played[k].root, played[k].exclusive });
	}
	ska::Assets::layer(std::move(layers));
	ska::Assets::merge(std::move(merged));
	// The words of the packs, filled into the scripts and the data as they are read
	ska::Assets::filter(nullptr);
	Lexicon() = {};
	for (const auto& version : ska::Assets::readAll("Data/Ui/lexicon.ini")) {
		Lexicon() = Over(Lexicon(), Words(version));
	}
	ska::Assets::filter([](const std::string& path, std::string& content) {
		// (A file the game makes from others : Served.h)
		if (const auto* served = ServedFor(path)) {
			content = *served;
		}
		const auto dot = path.find_last_of('.');
		const auto extension = dot == std::string::npos ? std::string{} : path.substr(dot);
		if ((extension == ".miniska" || extension == ".ini" || extension == ".txt") && content.find('{') != std::string::npos) {
			content = Fill(content, Lexicon());
		}
	});
	Played() = played;
	return played;
}

const std::vector<packs::Pack>& packs::InPlay() {
	return Played();
}

std::string packs::Fill(const std::string& text, const std::vector<std::pair<std::string, std::string>>& words) {
	auto out = std::string{};
	out.reserve(text.size());
	auto at = std::size_t{ 0 };
	while (at < text.size()) {
		const auto open = text.find('{', at);
		if (open == std::string::npos) {
			break;
		}
		const auto close = text.find('}', open + 1);
		out.append(text, at, open - at);
		const auto key = close == std::string::npos || close - open > 32 ? std::string{} : text.substr(open + 1, close - open - 1);
		const auto word = std::find_if(words.begin(), words.end(), [&key](const auto& w) { return w.first == key; });
		if (word != words.end()) {
			out += word->second;
			at = close + 1;
		} else {
			out += '{';
			at = open + 1;
		}
	}
	out.append(text, std::min(at, text.size()), std::string::npos);
	return out;
}

std::vector<std::pair<std::string, std::string>> packs::Words(const std::optional<std::string>& lexicon) {
	auto words = std::vector<std::pair<std::string, std::string>>{};
	if (!lexicon) {
		return words;
	}
	auto in = std::istringstream{ *lexicon };
	auto section = std::string{};
	for (auto line = std::string{}; std::getline(in, line);) {
		line = Trimmed(line);
		if (line.empty() || line[0] == ';' || line[0] == '#') {
			continue;
		}
		if (line[0] == '[') {
			section = Trimmed(line.substr(1, line.find(']') - 1));
			continue;
		}
		const auto equal = line.find('=');
		if (section == "Words" && equal != std::string::npos && !Trimmed(line.substr(0, equal)).empty()) {
			words.emplace_back(Trimmed(line.substr(0, equal)), Trimmed(line.substr(equal + 1)));
		}
	}
	return words;
}

std::string packs::Word(const std::string& key) {
	const auto& words = Lexicon();
	const auto word = std::find_if(words.begin(), words.end(), [&key](const auto& w) { return w.first == key; });
	return word == words.end() ? key : word->second;
}

namespace {
	std::vector<std::string> Ids(const std::string& recorded) {
		auto ids = std::vector<std::string>{};
		auto in = std::istringstream{ recorded };
		for (auto id = std::string{}; std::getline(in, id, ',');) {
			id = Trimmed(id);
			if (!id.empty() && std::find(ids.begin(), ids.end(), id) == ids.end()) {
				ids.push_back(id);
			}
		}
		return ids;
	}
}

std::string packs::Record(const std::vector<Pack>& inPlay, const std::string& before) {
	auto ids = Ids(before);
	for (auto k = std::size_t{ 1 }; k < inPlay.size(); k++) {
		if (std::find(ids.begin(), ids.end(), inPlay[k].id) == ids.end()) {
			ids.push_back(inPlay[k].id);
		}
	}
	auto text = std::string{};
	for (const auto& id : ids) {
		text += (text.empty() ? "" : ",") + id;
	}
	return text;
}

std::vector<std::string> packs::Missing(const std::string& recorded, const std::vector<Pack>& inPlay) {
	auto missing = std::vector<std::string>{};
	for (const auto& id : Ids(recorded)) {
		if (std::none_of(inPlay.begin(), inPlay.end(), [&id](const Pack& pack) { return pack.id == id; })) {
			missing.push_back(id);
		}
	}
	return missing;
}
