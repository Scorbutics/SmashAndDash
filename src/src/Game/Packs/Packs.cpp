#include <algorithm>
#include <cstdlib>
#include <random>
#include <string_view>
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

namespace {
	// (Use : every pack installed ; the packs apart of the world played : UseWorld)
	std::vector<packs::Pack>& All() {
		static auto all = std::vector<packs::Pack>{};
		return all;
	}

	std::vector<std::string>& AwayIds() {
		static auto away = std::vector<std::string>{};
		return away;
	}

	// The keys of the lands of a folder (its Data/World/lands/<key>.miniska ; "" : the base's), the packs not laid yet
	std::vector<std::string> LandFiles(const std::string& root) {
		constexpr auto Extension = std::string_view{ ".miniska" };
		auto keys = std::vector<std::string>{};
		for (const auto& name : ska::Assets::list(root.empty() ? std::string{ "Data/World/lands" } : root + "/Data/World/lands")) {
			if (name.size() > Extension.size() && name.compare(name.size() - Extension.size(), Extension.size(), Extension) == 0) {
				keys.push_back(name.substr(0, name.size() - Extension.size()));
			}
		}
		return keys;
	}

	bool In(const std::vector<packs::Range>& ranges, const int id) {
		return std::any_of(ranges.begin(), ranges.end(), [id](const packs::Range& range) { return id >= range.first && id <= range.last; });
	}

	// (A name "<id>.<ext>" or "<id>_<more>" : the id it starts with, -1 : none)
	int IdOf(const std::string& name) {
		auto end = std::size_t{ 0 };
		while (end < name.size() && name[end] >= '0' && name[end] <= '9') {
			end++;
		}
		if (end == 0 || end > 9 || end == name.size() || (name[end] != '.' && name[end] != '_')) {
			return -1;
		}
		return std::stoi(name.substr(0, end));
	}

	// (A list of names, not laid yet : the folder of a pack itself)
	std::vector<std::string> Names(const std::string& root, const std::string& folder) {
		return ska::Assets::list(root + "/" + folder);
	}

	// What a chromis of a pack is made of, as the files of the game : its species (in its ids), their pictures, their cries, their pages
	// of the Carnet ; the skills it adds and their pictures (in its ids). What a pack apart of the world still lays (Lay)
	std::vector<std::string> Content(const packs::Pack& pack) {
		auto files = std::vector<std::string>{};
		auto species = std::vector<int>{};
		for (const auto& name : Names(pack.root, "Data/Monsters")) {
			if (const auto id = IdOf(name); id >= 0 && In(pack.species, id) && name == std::to_string(id) + ".ini") {
				species.push_back(id);
				files.push_back("Data/Monsters/" + name);
			}
		}
		for (const auto* folder : { "Sprites/Charsets", "Sounds/Cries", "Menu/carnet" }) {
			for (const auto& name : Names(pack.root, folder)) {
				if (const auto id = IdOf(name); id >= 0 && std::find(species.begin(), species.end(), id) != species.end()) {
					files.push_back(std::string{ folder } + "/" + name);
				}
			}
		}
		// (Its skills : the keys the base has not ; their pictures, in its ids)
		for (const auto& name : Names(pack.root, "Data/Skills")) {
			if (!ska::Assets::exists("Data/Skills/" + name)) {
				files.push_back("Data/Skills/" + name);
			}
		}
		for (const auto& name : Names(pack.root, "Sprites/Fight")) {
			if (const auto id = IdOf(name); id >= 0 && In(pack.sprites, id)) {
				files.push_back("Sprites/Fight/" + name);
			}
		}
		return files;
	}

	// These packs (the base first) laid over the files, the lists they add to and the words of their lexicons with them ; those "aside"
	// (packs installed, apart of the world played) for what their chromis are made of only (Content), in their place among the others
	void Lay(const std::vector<packs::Pack>& played, const std::vector<packs::Pack>& aside = {}) {
		ska::Assets::filter(nullptr);
		ska::Assets::layer({});
		auto merged = std::vector<std::string>{};
		auto in = ska::Assets::stream("Data/Packs/merge.txt");
		for (auto line = std::string{}; std::getline(in, line);) {
			line = Trimmed(line.substr(0, line.find('#')));
			if (!line.empty()) {
				merged.push_back(line);
			}
		}
		auto layers = std::vector<ska::Assets::Layer>{};
		const auto& order = All().empty() ? played : All();
		for (auto k = std::size_t{ 1 }; k < order.size(); k++) {
			const auto& pack = order[k];
			const auto has = [&pack](const std::vector<packs::Pack>& in) {
				return std::any_of(in.begin(), in.end(), [&pack](const packs::Pack& p) { return p.id == pack.id; });
			};
			if (has(played)) {
				layers.push_back({ pack.root, pack.exclusive });
			} else if (has(aside)) {
				// (Nothing is laid yet : its own files as given, the base's)
				auto only = Content(pack);
				if (!only.empty()) {
					layers.push_back({ pack.root, false, std::move(only) });
				}
			}
		}
		ska::Assets::layer(std::move(layers));
		ska::Assets::merge(std::move(merged));
		// The words of the packs, filled into the scripts and the data as they are read
		Lexicon() = {};
		for (const auto& version : ska::Assets::readAll("Data/Ui/lexicon.ini")) {
			Lexicon() = packs::Over(Lexicon(), packs::Words(version));
		}
		ska::Assets::filter([](const std::string& path, std::string& content) {
			// (A file the game makes from others : Served.h)
			if (const auto* served = packs::ServedFor(path)) {
				content = *served;
			}
			const auto dot = path.find_last_of('.');
			const auto extension = dot == std::string::npos ? std::string{} : path.substr(dot);
			if ((extension == ".miniska" || extension == ".ini" || extension == ".txt") && content.find('{') != std::string::npos) {
				content = packs::Fill(content, Lexicon());
			}
		});
		Played() = played;
	}
}

std::vector<packs::Pack> packs::Use(std::vector<std::string>& errors) {
	// (Read before the packs are laid : the base's own files)
	ska::Assets::filter(nullptr);
	ska::Assets::layer({});
	auto played = std::vector<Pack>{ Read("", ska::Assets::read("Data/Packs/base.ini")) };
	played.front().id = played.front().id.empty() ? "base" : played.front().id;
	played.front().lands = LandFiles("");
	for (const auto& root : Laid(played.front().builtin, Roots(std::getenv("SAD_PACKS"), ska::Assets::read("packs.txt")))) {
		auto pack = Read(root, ska::Assets::read(root + "/pack.ini"));
		pack.lands = LandFiles(root);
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
	All() = played;
	AwayIds() = {};
	Lay(played);
	return played;
}

void packs::UseWorld(const std::vector<std::string>& apart, std::vector<std::string>& errors) {
	if (apart == AwayIds() || All().empty()) {
		return;
	}
	auto played = std::vector<Pack>{ All().front() };
	auto aside = std::vector<Pack>{};
	for (auto k = std::size_t{ 1 }; k < All().size(); k++) {
		const auto& pack = All()[k];
		if (std::find(apart.begin(), apart.end(), pack.id) != apart.end()) {
			aside.push_back(pack);
			continue;
		}
		// (One that reuses a pack apart : apart too)
		const auto unmet = Unmet(played, pack);
		if (!unmet.empty()) {
			errors.push_back("the pack " + pack.root + " is left out of this world : it needs the pack " + unmet.front() + " under it");
			aside.push_back(pack);
			continue;
		}
		played.push_back(pack);
	}
	AwayIds() = apart;
	// (Its chromis are still known : those of a page crossed from a world it was in, the Tomes)
	Lay(played, aside);
}

const std::vector<std::string>& packs::Away() {
	return AwayIds();
}

const std::vector<packs::Pack>& packs::Installed() {
	return All();
}

std::vector<std::string> packs::LandPacks(const std::vector<Pack>& packs) {
	auto seen = std::vector<std::string>{};
	auto ids = std::vector<std::string>{};
	for (auto k = std::size_t{ 0 }; k < packs.size(); k++) {
		const auto& pack = packs[k];
		const auto brings = std::any_of(pack.lands.begin(), pack.lands.end(), [&seen](const std::string& key) {
			return std::find(seen.begin(), seen.end(), key) == seen.end();
		});
		if (k > 0 && brings) {
			ids.push_back(pack.id);
		}
		seen.insert(seen.end(), pack.lands.begin(), pack.lands.end());
	}
	return ids;
}

std::vector<std::string> packs::Pick(const std::vector<Pack>& installed, const std::int64_t seed, const int count, const std::vector<std::vector<std::string>>& recent) {
	const auto lands = LandPacks(installed);
	if (count <= 0 || static_cast<std::size_t>(count) >= lands.size()) {
		return lands;
	}
	const auto isLand = [&lands](const std::string& id) { return std::find(lands.begin(), lands.end(), id) != lands.end(); };
	// (A land pack and the land packs it requires, all of them)
	const auto with = [&](const std::string& id) {
		auto all = std::vector<std::string>{ id };
		for (auto i = std::size_t{ 0 }; i < all.size(); i++) {
			const auto pack = std::find_if(installed.begin(), installed.end(), [&](const Pack& p) { return p.id == all[i]; });
			for (const auto& needed : pack == installed.end() ? std::vector<std::string>{} : pack->required) {
				if (isLand(needed) && std::find(all.begin(), all.end(), needed) == all.end()) {
					all.push_back(needed);
				}
			}
		}
		return all;
	};
	// (Its own shuffle over the numbers of mt19937_64, which the standard fixes : std::shuffle may differ from a library to another)
	auto order = lands;
	auto random = std::mt19937_64{ static_cast<std::uint64_t>(seed) ^ 0x70e57a6e5ull };
	for (auto i = order.size() - 1; i > 0; i--) {
		std::swap(order[i], order[static_cast<std::size_t>(random() % (i + 1))]);
	}
	// (Played lately : after the others, the latest last ; the shuffle kept between those alike)
	const auto lately = [&recent](const std::string& id) {
		for (auto t = std::size_t{ 0 }; t < recent.size(); t++) {
			if (std::find(recent[t].begin(), recent[t].end(), id) != recent[t].end()) {
				return static_cast<int>(recent.size() - t);
			}
		}
		return 0;
	};
	std::stable_sort(order.begin(), order.end(), [&lately](const std::string& a, const std::string& b) { return lately(a) < lately(b); });
	auto picked = std::vector<std::string>{};
	for (const auto& id : order) {
		auto added = std::vector<std::string>{};
		for (const auto& needed : with(id)) {
			if (std::find(picked.begin(), picked.end(), needed) == picked.end()) {
				added.push_back(needed);
			}
		}
		if (picked.size() + added.size() <= static_cast<std::size_t>(count)) {
			picked.insert(picked.end(), added.begin(), added.end());
		}
	}
	auto out = std::vector<std::string>{};
	for (const auto& id : lands) {
		if (std::find(picked.begin(), picked.end(), id) != picked.end()) {
			out.push_back(id);
		}
	}
	return out;
}

std::string packs::Chosen(const std::vector<Pack>& installed, const std::vector<std::string>& picked) {
	const auto lands = LandPacks(installed);
	auto text = std::string{};
	for (auto k = std::size_t{ 1 }; k < installed.size(); k++) {
		const auto& id = installed[k].id;
		const auto land = std::find(lands.begin(), lands.end(), id) != lands.end();
		if (!land || std::find(picked.begin(), picked.end(), id) != picked.end()) {
			text += (text.empty() ? "" : ",") + id;
		}
	}
	return text;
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

std::vector<std::string> packs::Apart(const std::vector<Pack>& installed, const std::string& recorded) {
	const auto ids = Ids(recorded);
	auto apart = std::vector<std::string>{};
	if (ids.empty()) {
		return apart;
	}
	for (const auto& id : LandPacks(installed)) {
		if (std::find(ids.begin(), ids.end(), id) == ids.end()) {
			apart.push_back(id);
		}
	}
	return apart;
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
