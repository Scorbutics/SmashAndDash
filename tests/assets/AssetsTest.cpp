#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>
#include <filesystem>
#include <fstream>
#include <map>
#include "Base/IO/Assets.h"
#include "Packs/Packs.h"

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
			std::filesystem::current_path(before);
		}
	};
}

TEST_CASE("[Assets] the packs : a file read from the top pack that has it, else from the one below, else as given") {
	const auto layered = Layered{};
	ska::Assets::layer({ "packs/one", "packs/two/" });
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "two" });
	CHECK(ska::Assets::read("./Data/a.ini") == std::optional<std::string>{ "two" });
	CHECK(ska::Assets::read("Data/new.txt") == std::optional<std::string>{ "new" });
	CHECK(ska::Assets::read("Data/base.txt") == std::optional<std::string>{ "only in the base" });
	CHECK(ska::Assets::resolve("Data/a.ini") == "packs/two/Data/a.ini");
	CHECK(ska::Assets::resolve("./Data/new.txt") == "packs/one/Data/new.txt");
	CHECK(ska::Assets::resolve("Data/base.txt") == "Data/base.txt");
	CHECK(ska::Assets::resolve("Data/none.txt") == "Data/none.txt");
	CHECK(ska::Assets::exists("Data/new.txt"));
	CHECK(ska::Assets::exists("Data/Monsters/1001.ini"));
	CHECK_FALSE(ska::Assets::exists("Data/none.txt"));
	auto word = std::string{};
	CHECK(static_cast<bool>(ska::Assets::stream("Data/a.ini") >> word));
	CHECK(word == "two");
	// (The order says which is on top)
	ska::Assets::layer({ "packs/two", "packs/one" });
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "one" });
	ska::Assets::layer({});
	CHECK(ska::Assets::read("Data/a.ini") == std::optional<std::string>{ "base" });
	CHECK_FALSE(ska::Assets::exists("Data/new.txt"));
}

TEST_CASE("[Assets] the packs : a folder lists what all of them hold, sorted, each name once") {
	const auto layered = Layered{};
	ska::Assets::layer({ "packs/one", "packs/two" });
	CHECK(ska::Assets::list("Data") == std::vector<std::string>{ "Monsters", "a.ini", "base.txt", "list.txt", "new.txt" });
	CHECK(ska::Assets::list("./Data/Monsters") == std::vector<std::string>{ "1001.ini" });
	CHECK(ska::Assets::list("Data/none").empty());
}

TEST_CASE("[Assets] the packs : each version of a file, the base first, then the packs from the bottom up") {
	const auto layered = Layered{};
	ska::Assets::layer({ "packs/one", "packs/two" });
	CHECK(ska::Assets::readAll("Data/list.txt") == std::vector<std::string>{ "b\n", "1\n", "2\n" });
	CHECK(ska::Assets::readAll("Data/new.txt") == std::vector<std::string>{ "new" });
	CHECK(ska::Assets::readAll("Data/none.txt").empty());
}

TEST_CASE("[Assets] the packs : an absolute path is the file itself") {
	const auto layered = Layered{};
	ska::Assets::layer({ "packs/one" });
	const auto absolute = (std::filesystem::current_path() / "Data/a.ini").string();
	CHECK(ska::Assets::resolve(absolute) == absolute);
	CHECK(ska::Assets::read(absolute) == std::optional<std::string>{ "base" });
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
