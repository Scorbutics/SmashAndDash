#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>
#include <filesystem>
#include <fstream>
#include <map>
#include "Base/IO/Assets.h"
#include "Packs/Packs.h"
#include "Gameplay/Data/SaveRenames.h"
#include "Gameplay/Data/SaveAway.h"
#include <cstdlib>
#include <vector>

// The files read through ska::Assets (skabase Base/IO/Assets.h) : the folder by default, another reader when the platform needs one
// (an Android app : Core/SDLAssets.h)

namespace {
	// A folder of its own, written for the test
	std::filesystem::path Folder() {
		const auto folder = std::filesystem::temp_directory_path() / "sad_assets_test";
		std::filesystem::remove_all(folder);
		std::filesystem::create_directories(folder / "sub");
		std::ofstream{ folder / "b.txt" } << "second";
		std::ofstream{ folder / "a.ini", std::ios::binary } << std::string{ "[A]\nx=1\n\0bytes", 14 };
		return folder;
	}

	// A package that is not a folder (as an Android app's)
	class Package : public ska::Assets::Reader {
	public:
		std::optional<std::string> read(const std::string& path) const override {
			const auto found = files.find(path);
			return found == files.end() ? std::nullopt : std::optional<std::string>{ found->second };
		}
		bool exists(const std::string& path) const override { return files.count(path) != 0; }
		std::vector<std::string> list(const std::string&) const override { return { "only.txt" }; }
		std::map<std::string, std::string> files{ { "Data/only.txt", "packed" } };
	};
}

TEST_CASE("[Assets] the folder : a file read whole, its bytes as they are") {
	const auto folder = Folder().string();
	const auto file = ska::Assets::read(folder + "/a.ini");
	REQUIRE(file.has_value());
	CHECK(file->size() == 14);
	CHECK(file->back() == 's');
	CHECK_FALSE(ska::Assets::read(folder + "/none.txt").has_value());
	// (A folder is not a file)
	CHECK_FALSE(ska::Assets::read(folder + "/sub").has_value());
}

TEST_CASE("[Assets] the folder : a file there, not a folder") {
	const auto folder = Folder().string();
	CHECK(ska::Assets::exists(folder + "/b.txt"));
	CHECK_FALSE(ska::Assets::exists(folder + "/sub"));
	CHECK_FALSE(ska::Assets::exists(folder + "/none.txt"));
}

TEST_CASE("[Assets] the folder : its names sorted, files and folders ; nothing for no folder") {
	const auto folder = Folder().string();
	CHECK(ska::Assets::list(folder) == std::vector<std::string>{ "a.ini", "b.txt", "sub" });
	CHECK(ska::Assets::list(folder + "/none").empty());
}

TEST_CASE("[Assets] a stream as std::ifstream : read line by line, failed when the file is not there") {
	const auto folder = Folder().string();
	auto in = ska::Assets::stream(folder + "/a.ini");
	auto line = std::string{};
	REQUIRE(std::getline(in, line));
	CHECK(line == "[A]");
	auto none = ska::Assets::stream(folder + "/none.txt");
	CHECK_FALSE(none);
	CHECK_FALSE(none.good());
	CHECK_FALSE(static_cast<bool>(none >> line));
}

TEST_CASE("[Assets] another reader : every read goes through it, then the folder again") {
	ska::Assets::use(std::make_unique<Package>());
	CHECK(ska::Assets::read("Data/only.txt") == std::optional<std::string>{ "packed" });
	CHECK(ska::Assets::exists("Data/only.txt"));
	CHECK(ska::Assets::list("Data") == std::vector<std::string>{ "only.txt" });
	auto word = std::string{};
	CHECK(static_cast<bool>(ska::Assets::stream("Data/only.txt") >> word));
	CHECK(word == "packed");
	ska::Assets::use(nullptr);
	CHECK_FALSE(ska::Assets::exists("Data/only.txt"));
}

namespace {
	// Packs that replace nothing, the last on top
	std::vector<ska::Assets::Layer> Over(const std::vector<std::string>& roots) {
		auto layers = std::vector<ska::Assets::Layer>{};
		for (const auto& root : roots) {
			layers.push_back({ root, false });
		}
		return layers;
	}

	// The base and two packs over it, in a folder of their own that is the working directory (the packs lay over relative paths)
	struct Layered {
		std::filesystem::path before = std::filesystem::current_path();
		Layered() {
			const auto folder = std::filesystem::temp_directory_path() / "sad_assets_layers";
			std::filesystem::remove_all(folder);
			for (const auto* sub : { "Data", "packs/one/Data/Monsters", "packs/two/Data" }) {
				std::filesystem::create_directories(folder / sub);
			}
			std::ofstream{ folder / "Data/a.ini" } << "base";
			std::ofstream{ folder / "Data/list.txt" } << "b\n";
			std::ofstream{ folder / "Data/base.txt" } << "only in the base";
			std::ofstream{ folder / "packs/one/Data/a.ini" } << "one";
			std::ofstream{ folder / "packs/one/Data/list.txt" } << "1\n";
			std::ofstream{ folder / "packs/one/Data/new.txt" } << "new";
			std::ofstream{ folder / "packs/one/Data/Monsters/1001.ini" } << "[Description]";
			std::ofstream{ folder / "packs/two/Data/a.ini" } << "two";
			std::ofstream{ folder / "packs/two/Data/list.txt" } << "2\n";
			std::filesystem::current_path(folder);
		}
		~Layered() {
			ska::Assets::layer({});
			ska::Assets::merge({});
			std::filesystem::current_path(before);
		}
	};
}

TEST_CASE("[Assets] the packs : a file read from the top pack that has it, else from the one below, else as given") {
	const auto layered = Layered{};
	ska::Assets::layer(Over({ "packs/one", "packs/two/" }));
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "two" });
	CHECK(ska::Assets::read("./Data/a.ini") == std::optional<std::string>{ "two" });
	CHECK(ska::Assets::read("Data/new.txt") == std::optional<std::string>{ "new" });
	CHECK(ska::Assets::read("Data/base.txt") == std::optional<std::string>{ "only in the base" });
	CHECK(ska::Assets::resolve("Data/a.ini") == "packs/two/Data/a.ini");
	CHECK(ska::Assets::resolve("./Data/new.txt") == "packs/one/Data/new.txt");
	CHECK(ska::Assets::resolve("Data/base.txt") == "Data/base.txt");
	CHECK(ska::Assets::resolve("Data/none.txt") == "Data/none.txt");
	// (An absolute path in the game is one of its files, in the packs too : a script imported "wd:" ; out of it, the file itself)
	const auto here = std::filesystem::current_path().generic_string();
	CHECK(ska::Assets::read(here + "/Data/a.ini") == std::optional<std::string>{ "two" });
	CHECK(ska::Assets::resolve(here + "/Data/new.txt") == "packs/one/Data/new.txt");
	CHECK(ska::Assets::resolve(here + "/Data/base.txt") == here + "/Data/base.txt");
	CHECK(ska::Assets::resolve("/elsewhere/Data/a.ini") == "/elsewhere/Data/a.ini");
	// (A path of the game through a folder and back : the labs' <game>/src/../Data)
	CHECK(ska::Assets::read(here + "/packs/../Data/a.ini") == std::optional<std::string>{ "two" });
	CHECK(ska::Assets::list(here + "/packs/../Data").size() == 5);
	CHECK(ska::Assets::exists("Data/new.txt"));
	CHECK(ska::Assets::exists("Data/Monsters/1001.ini"));
	CHECK_FALSE(ska::Assets::exists("Data/none.txt"));
	auto word = std::string{};
	CHECK(static_cast<bool>(ska::Assets::stream("Data/a.ini") >> word));
	CHECK(word == "two");
	// (The order says which is on top)
	ska::Assets::layer(Over({ "packs/two", "packs/one" }));
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "one" });
	ska::Assets::layer({});
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "base" });
	CHECK_FALSE(ska::Assets::exists("Data/new.txt"));
}

TEST_CASE("[Assets] the packs : a folder lists what all of them hold, sorted, each name once") {
	const auto layered = Layered{};
	ska::Assets::layer(Over({ "packs/one", "packs/two" }));
	CHECK(ska::Assets::list("Data") == std::vector<std::string>{ "Monsters", "a.ini", "base.txt", "list.txt", "new.txt" });
	CHECK(ska::Assets::list("./Data/Monsters") == std::vector<std::string>{ "1001.ini" });
	CHECK(ska::Assets::list("Data/none").empty());
}

TEST_CASE("[Assets] the packs : each version of a file, the base first, then the packs from the bottom up") {
	const auto layered = Layered{};
	ska::Assets::layer(Over({ "packs/one", "packs/two" }));
	CHECK(ska::Assets::readAll("Data/list.txt") == std::vector<std::string>{ "b\n", "1\n", "2\n" });
	CHECK(ska::Assets::readAll("Data/new.txt") == std::vector<std::string>{ "new" });
	CHECK(ska::Assets::readAll("Data/none.txt").empty());
}

TEST_CASE("[Assets] the packs : a merged file is its versions joined, the base first ; a merged folder what they all hold") {
	const auto layered = Layered{};
	ska::Assets::layer(Over({ "packs/one", "packs/two" }));
	ska::Assets::merge({ "./Data/list.txt", "Data/Monsters/" });
	CHECK(ska::Assets::read("Data/list.txt") == std::optional<std::string>{ "b\n1\n2\n" });
	CHECK(ska::Assets::read("./Data/list.txt") == std::optional<std::string>{ "b\n1\n2\n" });
	auto lines = 0;
	auto in = ska::Assets::stream("Data/list.txt");
	for (auto line = std::string{}; std::getline(in, line);) {
		lines++;
	}
	CHECK(lines == 3);
	// (Not merged : the top one)
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "two" });
}

TEST_CASE("[Assets] the packs : one that replaces cuts the merged files and folders it has, not the others") {
	const auto layered = Layered{};
	ska::Assets::merge({ "Data/list.txt", "Data/Monsters", "Data/a.ini" });
	// (one replaces : its list and the one of two above it, not the base's)
	ska::Assets::layer(std::vector<ska::Assets::Layer>{ { "packs/one", true }, { "packs/two", false } });
	CHECK(ska::Assets::read("Data/list.txt") == std::optional<std::string>{ "1\n2\n" });
	CHECK(ska::Assets::readAll("Data/list.txt") == std::vector<std::string>{ "1\n", "2\n" });
	CHECK(ska::Assets::list("Data/Monsters") == std::vector<std::string>{ "1001.ini" });
	// (two replaces : only its own)
	ska::Assets::layer(std::vector<ska::Assets::Layer>{ { "packs/one", false }, { "packs/two", true } });
	CHECK(ska::Assets::read("Data/list.txt") == std::optional<std::string>{ "2\n" });
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "two" });
	// (A pack that replaces but has no such file or folder cuts nothing : the base and the packs below it as they are)
	CHECK(ska::Assets::list("Data/Monsters") == std::vector<std::string>{ "1001.ini" });
	std::filesystem::create_directories("Data/Monsters");
	std::ofstream{ "Data/Monsters/1.ini" } << "[Description]";
	CHECK(ska::Assets::list("Data/Monsters") == std::vector<std::string>{ "1.ini", "1001.ini" });
	ska::Assets::layer(std::vector<ska::Assets::Layer>{ { "packs/one", true } });
	CHECK(ska::Assets::list("Data/Monsters") == std::vector<std::string>{ "1001.ini" });
	ska::Assets::layer(std::vector<ska::Assets::Layer>{ { "packs/two", true } });
	CHECK(ska::Assets::list("Data/Monsters") == std::vector<std::string>{ "1.ini" });
	CHECK(ska::Assets::read("Data/base.txt") == std::optional<std::string>{ "only in the base" });
}

TEST_CASE("[Assets] the packs : one there for some folders only answers for what is under them, nothing else") {
	const auto layered = Layered{};
	ska::Assets::merge({ "Data/list.txt" });
	ska::Assets::layer({ { "packs/one", false, { "Data/Monsters" } }, { "packs/two", false } });
	CHECK(ska::Assets::read("Data/Monsters/1001.ini") == std::optional<std::string>{ "[Description]" });
	CHECK(ska::Assets::resolve("./Data/Monsters/1001.ini") == "packs/one/Data/Monsters/1001.ini");
	CHECK(ska::Assets::list("Data/Monsters") == std::vector<std::string>{ "1001.ini" });
	// (Its other files are not there : not read, not listed, not merged)
	CHECK_FALSE(ska::Assets::exists("Data/new.txt"));
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "two" });
	CHECK(ska::Assets::readAll("Data/list.txt") == std::vector<std::string>{ "b\n", "2\n" });
	CHECK(ska::Assets::list("Data") == std::vector<std::string>{ "a.ini", "base.txt", "list.txt" });
	// (A folder whose name starts as one of its folders is not one of them)
	ska::Assets::layer({ { "packs/one", false, { "Data/Mon" } } });
	CHECK_FALSE(ska::Assets::exists("Data/Monsters/1001.ini"));
}

TEST_CASE("[Assets] the packs : an absolute path out of the game is the file itself") {
	const auto layered = Layered{};
	ska::Assets::layer(Over({ "packs/one" }));
	const auto absolute = (std::filesystem::temp_directory_path() / "sad_assets_elsewhere.txt").generic_string();
	std::ofstream{ absolute } << "elsewhere";
	CHECK(ska::Assets::resolve(absolute) == absolute);
	CHECK(ska::Assets::read(absolute) == std::optional<std::string>{ "elsewhere" });
	std::filesystem::remove(absolute);
}

TEST_CASE("[Packs] a land pack apart of the world : still laid for its chromis, its species and skills, nothing else") {
	const auto before = std::filesystem::current_path();
	const auto folder = std::filesystem::temp_directory_path() / "sad_assets_apart";
	std::filesystem::remove_all(folder);
	const auto write = [&folder](const std::string& path, const std::string& text) {
		std::filesystem::create_directories((folder / path).parent_path());
		std::ofstream{ folder / path } << text;
	};
	write("Data/Packs/base.ini", "[Pack]\nid=base\nspecies=2001-2999\n");
	write("Data/Packs/merge.txt", "Data/World/spawns.txt\n");
	write("Data/Monsters/2001.ini", "base");
	write("Data/Skills/charge.ini", "base");
	write("Data/World/spawns.txt", "meadow 2001\n");
	write("Sprites/Charsets/1001.png", "base");
	write("packs/land/pack.ini", "[Pack]\nid=land\nspecies=3001-3010\nsprites=900-909\n");
	write("packs/land/Data/World/lands/land.miniska", "KEY = \"land\"");
	write("packs/land/Data/World/spawns.txt", "meadow_land 3001\n");
	write("packs/land/Data/Monsters/3001.ini", "its own");
	write("packs/land/Data/Monsters/2001.ini", "its look of a base species");
	write("packs/land/Sprites/Charsets/3001.png", "its own");
	write("packs/land/Sprites/Charsets/3001_sketch.png", "its sketch");
	write("packs/land/Sprites/Charsets/1001.png", "its boat");
	write("packs/land/Sounds/Cries/3001.ogg", "its cry");
	write("packs/land/Data/Skills/sap.ini", "its skill");
	write("packs/land/Data/Skills/charge.ini", "its charge");
	write("packs/land/Sprites/Fight/900.png", "its picture");
	std::filesystem::current_path(folder);
	setenv("SAD_PACKS", "packs/land", 1);
	auto errors = std::vector<std::string>{};
	packs::Use(errors);
	CHECK(errors.empty());
	CHECK(ska::Assets::read("Data/Monsters/2001.ini") == std::optional<std::string>{ "its look of a base species" });
	packs::UseWorld({ "land" }, errors);
	CHECK(errors.empty());
	// (Its chromis : known)
	CHECK(ska::Assets::read("Data/Monsters/3001.ini") == std::optional<std::string>{ "its own" });
	CHECK(ska::Assets::read("Sprites/Charsets/3001_sketch.png") == std::optional<std::string>{ "its sketch" });
	CHECK(ska::Assets::read("Sounds/Cries/3001.ogg") == std::optional<std::string>{ "its cry" });
	CHECK(ska::Assets::read("Data/Skills/sap.ini") == std::optional<std::string>{ "its skill" });
	CHECK(ska::Assets::read("Sprites/Fight/900.png") == std::optional<std::string>{ "its picture" });
	// (Its place and its looks of the base : not there)
	CHECK_FALSE(ska::Assets::exists("Data/World/lands/land.miniska"));
	CHECK(ska::Assets::read("Data/World/spawns.txt") == std::optional<std::string>{ "meadow 2001\n" });
	CHECK(ska::Assets::read("Data/Monsters/2001.ini") == std::optional<std::string>{ "base" });
	CHECK(ska::Assets::read("Data/Skills/charge.ini") == std::optional<std::string>{ "base" });
	CHECK(ska::Assets::read("Sprites/Charsets/1001.png") == std::optional<std::string>{ "base" });
	unsetenv("SAD_PACKS");
	ska::Assets::filter(nullptr);
	ska::Assets::layer({});
	ska::Assets::merge({});
	std::filesystem::current_path(before);
	std::filesystem::remove_all(folder);
}

TEST_CASE("[Packs] chosen by SAD_PACKS, else by packs.txt ; none : the base alone") {
	CHECK(packs::Roots(nullptr, std::nullopt).empty());
	CHECK(packs::Roots("packs/kanto", std::nullopt) == std::vector<std::string>{ "packs/kanto" });
	CHECK(packs::Roots("packs/kanto:../more ", std::nullopt) == std::vector<std::string>{ "packs/kanto", "../more" });
	CHECK(packs::Roots("C:\\packs\\kanto;D:\\more", std::nullopt) == std::vector<std::string>{ "C:\\packs\\kanto", "D:\\more" });
	const auto file = std::optional<std::string>{ "# what this game plays\npacks/kanto\n\n  ../johto  # a second one\r\n" };
	CHECK(packs::Roots(nullptr, file) == std::vector<std::string>{ "packs/kanto", "../johto" });
	CHECK(packs::Roots("packs/other", file) == std::vector<std::string>{ "packs/other" });
	CHECK(packs::Roots("", file).empty());
}

TEST_CASE("[Packs] the packs that come with the game laid first, under those chosen ; one left out by -<its folder's name>") {
	const auto builtin = std::vector<std::string>{ "packs/racines", "packs/marees" };
	CHECK(packs::Laid(builtin, {}) == builtin);
	CHECK(packs::Laid(builtin, { "packs/kanto" }) == std::vector<std::string>{ "packs/racines", "packs/marees", "packs/kanto" });
	CHECK(packs::Laid(builtin, { "-racines", "tests/packs/sample" }) == std::vector<std::string>{ "packs/marees", "tests/packs/sample" });
	CHECK(packs::Laid(builtin, { "packs/racines/", "packs/kanto" }) == std::vector<std::string>{ "packs/racines", "packs/marees", "packs/kanto" });
	CHECK(packs::Laid(builtin, { "-racines", "-marees" }).empty());
	CHECK(packs::Laid({}, { "-racines", "packs/kanto" }) == std::vector<std::string>{ "packs/kanto" });
	const auto base = packs::Read("", std::optional<std::string>{ "[Pack]\nid=base\npacks=packs/racines, packs/marees\n" });
	CHECK(base.builtin == builtin);
}

TEST_CASE("[Packs] a pack says its id, the ids it adds, whether it plays alone") {
	const auto kanto = packs::Read("packs/kanto/", std::optional<std::string>{ "; a note\n[Pack]\nid=kanto\nspecies=1-151, 160\nitems=\nroster=exclusive\n[Other]\nid=no\n" });
	CHECK(kanto.id == "kanto");
	CHECK(kanto.root == "packs/kanto/");
	REQUIRE(kanto.species.size() == 2);
	CHECK(kanto.species[0].first == 1);
	CHECK(kanto.species[0].last == 151);
	CHECK(kanto.species[1].first == 160);
	CHECK(kanto.species[1].last == 160);
	CHECK(kanto.items.empty());
	CHECK(kanto.exclusive);
	// (No pack.ini : its folder's name, nothing added, merged)
	const auto plain = packs::Read("../more/johto", std::nullopt);
	CHECK(plain.id == "johto");
	CHECK(plain.species.empty());
	CHECK_FALSE(plain.exclusive);
}

TEST_CASE("[Packs] two packs never add the same ids ; a species has one owner") {
	const auto base = packs::Read("", std::optional<std::string>{ "[Pack]\nid=base\nspecies=1001-1999\nitems=100-199" });
	const auto kanto = packs::Read("packs/kanto", std::optional<std::string>{ "[Pack]\nspecies=1-151" });
	const auto johto = packs::Read("packs/johto", std::optional<std::string>{ "[Pack]\nspecies=152-251\nitems=200-210" });
	CHECK(packs::Conflicts({ base, kanto, johto }).empty());
	const auto greedy = packs::Read("packs/greedy", std::optional<std::string>{ "[Pack]\nspecies=140-160\nitems=150" });
	const auto conflicts = packs::Conflicts({ base, kanto, greedy });
	REQUIRE(conflicts.size() == 2);
	CHECK(conflicts[0] == "the items 150 are both base's and greedy's");
	CHECK(conflicts[1] == "the species 140-151 are both kanto's and greedy's");
	CHECK(packs::Conflicts({ base, kanto, kanto }).front() == "two packs are \"kanto\" (packs/kanto, packs/kanto)");
	CHECK(packs::OwnerOf({ base, kanto, johto }, 25) == "kanto");
	// (The pictures of the skills : the same)
	const auto painter = packs::Read("packs/painter", std::optional<std::string>{ "[Pack]\nsprites=46-60" });
	const auto copier = packs::Read("packs/copier", std::optional<std::string>{ "[Pack]\nsprites=50" });
	CHECK(packs::Conflicts({ base, painter }).empty());
	CHECK(packs::Conflicts({ base, painter, copier }).front() == "the pictures of skills 50 are both painter's and copier's");
	CHECK(packs::OwnerOf({ base, kanto, johto }, 1001) == "base");
	CHECK(packs::OwnerOf({ base, kanto, johto }, 300).empty());
}

TEST_CASE("[Packs] a pack that reuses another one is played only above it") {
	const auto base = packs::Read("", std::optional<std::string>{ "[Pack]\nid=base" });
	const auto kanto = packs::Read("packs/kanto", std::nullopt);
	const auto more = packs::Read("packs/more", std::optional<std::string>{ "[Pack]\nrequires=kanto, johto\nsprites=46-50" });
	REQUIRE(more.required == std::vector<std::string>{ "kanto", "johto" });
	CHECK(packs::Unmet({ base, kanto }, more) == std::vector<std::string>{ "johto" });
	CHECK(packs::Unmet({ base, kanto, packs::Read("packs/johto", std::nullopt) }, more).empty());
	CHECK(packs::Unmet({ base }, kanto).empty());
}

TEST_CASE("[Packs] a lexicon over another one : its words replace theirs, the others kept") {
	const auto base = packs::Words(std::optional<std::string>{ "[Words]\ncreature=chromis\nskill.a=Trait\nskill.b=Lavis" });
	const auto kanto = packs::Words(std::optional<std::string>{ "[Words]\ncreature=Bestiole\nskill.b=Boule\nnew=yes" });
	const auto words = packs::Over(base, kanto);
	REQUIRE(words.size() == 4);
	CHECK(packs::Fill("{creature} {skill.a} {skill.b} {new}", words) == "Bestiole Trait Boule yes");
	CHECK(packs::Fill("{creature}", packs::Over(base, {})) == "chromis");
}

TEST_CASE("[Packs] a save keeps the packs it was played with, and is not played without them") {
	const auto base = packs::Read("", std::optional<std::string>{ "[Pack]\nid=base" });
	const auto kanto = packs::Read("packs/kanto", std::nullopt);
	const auto johto = packs::Read("packs/johto", std::nullopt);
	CHECK(packs::Record({ base }, "").empty());
	CHECK(packs::Record({ base, kanto }, "") == "kanto");
	// (Those it had kept, in their order, whatever is in play)
	CHECK(packs::Record({ base, johto }, "kanto") == "kanto,johto");
	CHECK(packs::Record({ base, kanto, johto }, "johto, kanto") == "johto,kanto");
	CHECK(packs::Missing("kanto,johto", { base, kanto }) == std::vector<std::string>{ "johto" });
	CHECK(packs::Missing("kanto", { base, kanto, johto }).empty());
	CHECK(packs::Missing("", { base }).empty());
}

TEST_CASE("[Packs] the words of the lexicon filled into a text ; another brace left as it is") {
	const auto words = packs::Words(std::optional<std::string>{ "; a note\n[Words]\ncreature = lavis\nCreatures=Lavis\n[Other]\nno=yes\n" });
	REQUIRE(words.size() == 2);
	CHECK(packs::Fill("Un {creature} sauvage ! {Creatures} et {creature}.", words) == "Un lavis sauvage ! Lavis et lavis.");
	CHECK(packs::Fill("{no} { } {creature", words) == "{no} { } {creature");
	CHECK(packs::Fill("x = { a = 1 } -- {creature}}", words) == "x = { a = 1 } -- lavis}");
	CHECK(packs::Fill("", words).empty());
	CHECK(packs::Words(std::nullopt).empty());
}

TEST_CASE("[Assets] a filter changes what is read, for the paths it chooses") {
	const auto layered = Layered{};
	ska::Assets::filter([](const std::string& path, std::string& content) {
		if (path.size() > 4 && path.substr(path.size() - 4) == ".ini") {
			content = "filtered " + content;
		}
	});
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "filtered base" });
	CHECK(ska::Assets::read("Data/base.txt") == std::optional<std::string>{ "only in the base" });
	ska::Assets::filter(nullptr);
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "base" });
}

TEST_CASE("[Packs] the chromis of a species no pack played has : set aside, back with their pack (SaveAway.h)") {
	namespace fs = std::filesystem;
	const auto save = (fs::temp_directory_path() / ("sad_away_" + std::to_string(std::rand()))).string();
	fs::remove_all(save);
	const auto put = [&](const std::string& folder, int index, int species) {
		fs::create_directories(save + "/" + folder);
		auto out = std::ofstream{ save + "/" + folder + "/" + std::to_string(index) + ".ini" };
		out << "[Data]\nid=" << species << "\nexperience=5\n";
	};
	const auto at = [&](const std::string& folder, int index) {
		const auto text = ska::Assets::read(save + "/" + folder + "/" + std::to_string(index) + ".ini");
		return text ? saveaway::SpeciesOf(*text) : 0;
	};
	const auto folders = std::vector<saveaway::Folder>{ { "Team", 3 }, { "Box", 4 } };
	put("Team", 0, 2001); put("Team", 1, 25); put("Team", 2, 2002); put("Box", 0, 4); put("Box", 1, 2003);
	const auto base = [](int species) { return species > 2000; };
	auto moves = saveaway::Settle(save, base, folders);
	CHECK(moves.away == 2);
	CHECK(at("Team", 0) == 2001);
	CHECK(at("Team", 1) == 2002);
	CHECK(at("Team", 2) == 0);
	CHECK(at("Box", 0) == 2003);
	CHECK(at("Box", 1) == 0);
	// Again on the base : nothing moves
	CHECK(saveaway::Settle(save, base, folders).away == 0);
	// A chromis caught meanwhile fills the team : the one of the team comes back to the box
	put("Team", 2, 2004);
	moves = saveaway::Settle(save, [](int) { return true; }, folders);
	CHECK(moves.back == 2);
	CHECK(at("Box", 1) == 25);
	CHECK(at("Box", 2) == 4);
	CHECK(!fs::exists(save + "/Away"));
	CHECK(saveaway::SpeciesOf("[Stats]\nid=3\n[Data]\r\nid=12\r\n") == 12);
	CHECK(saveaway::SpeciesOf("nothing") == -1);
	fs::remove_all(save);
}

TEST_CASE("[Packs] what a pack renamed : its saves read through it (Data/Packs/renames.ini)") {
	const auto table = saverenames::Parse("; a note\r\n[Variables]\r\nold_gone=new_gone\n[Claims]\nold=new\n[Other]\nx=y\n");
	CHECK(saverenames::Renamed(table.variables, "old_gone") == "new_gone");
	CHECK(saverenames::Renamed(table.variables, "kept") == "kept");
	CHECK(saverenames::Renamed(table.claims, "old") == "new");
	CHECK(table.claims.count("x") == 0);
	CHECK(saverenames::Parse("").variables.empty());
}
