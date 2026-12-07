#include "Musics.h"
#include "Base/IO/Assets.h"

namespace {
	constexpr auto File = "./Data/Music/music.ini";
	constexpr auto World = "./Music/Greencity.mp3";
}

Musics::Musics() :
	m_data(File) {
}

std::string Musics::file(const std::string& path) const {
	if (!m_data.exists(path)) {
		return {};
	}
	auto music = m_data.get<std::string>(path);
	return ska::Assets::exists(music) ? music : std::string{};
}

std::string Musics::kind(const std::string& map) {
	if (map.rfind("w_", 0) != 0) {
		return "world";
	}
	const auto end = map.find('_', 2);
	const auto word = map.substr(2, end == std::string::npos ? std::string::npos : end - 2);
	if (word.empty() || (word[0] >= '0' && word[0] <= '9')) {
		return "world";
	}
	return word;
}

std::string Musics::place(const std::string& map) const {
	auto music = file("Place " + kind(map));
	if (music.empty()) {
		music = file("Place world");
	}
	return music.empty() ? World : music;
}

std::string Musics::battle(Grade grade, bool pack) const {
	const auto* name = pack && grade == Grade::Leader ? "pack" : GradeName(grade);
	auto music = file(std::string{ "Battle " } + name);
	if (music.empty() && pack) {
		music = file("Battle pack");
	}
	return music.empty() ? file("Battle ordinary") : music;
}

std::string Musics::named(const std::string& name) const {
	return file("Music " + name);
}

std::string Musics::jingle(const std::string& name) {
	const auto music = "./Music/Jingles/" + name + ".ogg";
	return ska::Assets::exists(music) ? music : std::string{};
}
