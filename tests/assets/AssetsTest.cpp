#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>
#include <filesystem>
#include <fstream>
#include <map>
#include "Base/IO/Assets.h"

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
