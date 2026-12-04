#include <algorithm>
#include <sstream>
#include <string>

#include "Game/__internalConfig/LoggerConfig.h"
#include "ChargementImages.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "../Gameplay/Mobs/MobSpawner.h"
#include "Base/IO/Readers/IniReader.h"

// An index, as often as its weight (-1 : no weight)
int GetRandom(std::vector<int>& weights) {
	auto total = 0;
	for (const auto weight : weights) {
		total += std::max(0, weight);
	}
	if (total <= 0) {
		return -1;
	}
	auto r = static_cast<int>((static_cast<long long>(rand()) * 32749 + rand()) % total);
	for (auto i = 0U; i < weights.size(); i++) {
		r -= std::max(0, weights[i]);
		if (r < 0) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

ska::IniReader* GetRandomMobSettings(MobSpawner& w) {
	ska::IniReader* reader = nullptr;
	// The chance of each species in its place, by how common it is ; a rare one by its chance alone (x 100 : a few in 1000 of its place, whatever
	// its capture rate : tools/worldgen/data/spawns.txt rare)
	constexpr auto RareWeight = 100;
	auto weights = std::vector<int>{};
	for (auto& mob : w.getMobSettings()) {
		const auto rare = mob.exists("Spawn rare") && mob.get<int>("Spawn rare") != 0;
		weights.push_back(mob.get<int>("Spawn probability_percent") * (rare ? RareWeight : w.commonness(mob.get<int>("Data id"))));
	}
	const auto drawn = GetRandom(weights);
	if (drawn >= 0) {
		reader = &w.getMobSettings()[static_cast<std::size_t>(drawn)];
	}
	return reader;
}

void VariablesAcquisition(std::unordered_map<std::string, int> &vect, const std::string& filename) {
	ska::IniReader reader(filename);
	const auto varMaxNumber = reader.get<int>("Game var_number");
	std::stringstream ss;

	if (varMaxNumber > 0) {
		for (auto i = 1; i <= varMaxNumber; i++) {
			ss << "%";

			//TODO padding de str avec des '0'
			for (int j = 4 - ska::NumberUtils::getMax10Pow(i); j >= 0; j--)
				ss << "0";

			ss << i;

			const auto& variableNumberStr = ss.str();
			vect[variableNumberStr] = (reader.get<int>("Variable " + variableNumberStr));
			ss.str("");
		}
	}

}

void SwitchesAcquisition(std::unordered_map<std::string, bool> &vect, const std::string& filename)
{
	ska::IniReader reader(filename);
	const auto switchMaxNumber = reader.get<int>("Game switch_number");
	std::stringstream ss;

	if (switchMaxNumber > 0) {
		for (auto i = 1; i <= switchMaxNumber; i++) {
			ss << "%";

			//TODO padding de str avec des '0'
			for (int j = 4 - ska::NumberUtils::getMax10Pow(i); j >= 0; j--)
				ss << "0";

			ss << i;

			const auto& switchNumberStr = ss.str();
			vect[switchNumberStr] = (reader.get<int>("Switch " + switchNumberStr) != 0);
			ss.str("");
		}
	}

}

void VariablesWriting(const std::unordered_map<std::string, int> &vect, const std::string& filename) {
	ska::IniReader reader(filename);
	reader.set("Game var_number", vect.size());
	std::stringstream ss;

	for(unsigned int i = 1; i <= vect.size(); i++) {
		ss << "%";

		//TODO padding de str avec des '0'
		for (int j = 4 - ska::NumberUtils::getMax10Pow(i); j >= 0; j--)
			ss << "0";

		ss << i;

		const auto& variableNumberStr = ss.str();
		reader.set("Variable " + ss.str(), vect.at(variableNumberStr));
		ss.str("");
	}
	reader.save(filename);
}

void SwitchesWriting(const std::unordered_map<std::string, bool> &vect, const std::string& filename)
{
	ska::IniReader reader(filename);
	reader.set("Game switch_number", vect.size());
	std::stringstream ss;

	for(unsigned int i = 1; i <= vect.size(); i++)
	{
		ss << "%";

		//TODO padding de str avec des '0'
		for (int j = 4 - ska::NumberUtils::getMax10Pow(i); j >= 0; j--)
			ss << "0";

		ss << i;

		const auto& switchNumberStr = ss.str();
		reader.set("Switch " + ss.str(), vect.at(switchNumberStr));
		ss.str("");
	}
	reader.save(filename);
}
