#include "Restart.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

void RestartInSave(const std::string& save, std::string& error) {
#ifdef __EMSCRIPTEN__
	EM_ASM({
		const save = UTF8ToString($0);
		try { sessionStorage.setItem("SAD_SAVE_ONCE", save); } catch (e) {}
		Module.FS.syncfs(false, () => location.reload());
	}, save.c_str());
	(void) error;
#elif defined(__linux__)
	::setenv("SAD_SAVE", save.c_str(), 1);
	auto in = std::ifstream{ "/proc/self/cmdline", std::ios::binary };
	const auto line = std::string{ std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{} };
	auto args = std::vector<std::string>{};
	for (auto start = std::size_t{ 0 }; start < line.size();) {
		const auto end = line.find('\0', start);
		args.push_back(line.substr(start, end == std::string::npos ? std::string::npos : end - start));
		start = end == std::string::npos ? line.size() : end + 1;
	}
	auto argv = std::vector<char*>{};
	for (auto& arg : args) {
		argv.push_back(arg.data());
	}
	argv.push_back(nullptr);
	std::fflush(nullptr);
	::execv("/proc/self/exe", argv.data());
	error = "the game cannot start again by itself : start it again";
#else
	(void) save;
	error = "the game cannot start again by itself : start it again";
#endif
}
