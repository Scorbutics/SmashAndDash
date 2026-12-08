#include <fstream>
#include <climits>
#include "Game/__internalConfig/LoggerConfig.h"
#include "../Data/Settings.h"
#include "WorldImpl.h"
#include "Core/Draw/DrawableContainer.h"
#include "Base/IO/Readers/IniReader.h"
#include "Base/IO/Files/FileUtils.h"
#include "../../Utils/IDs.h"
#include "Base/IO/Assets.h"

#define WEATHER_ALPHA_LVL 85

WorldImpl::WorldImpl(CreatureGameEventDispatcher& ged, const unsigned int blockSize) :
	TileWorld(ged, blockSize),
	SubObserver<SettingsChangeEvent>(std::bind(&WorldImpl::onSettingsChange, this, std::placeholders::_1), ged) ,
	m_fog(*this),
	m_weather(*this) {
	m_fog.setMosaicEffect(true);

	/* TODO organisation des "priorities" fixes dans un enum pour mettre de la cohérence */
	m_weather.setPriority(WeatherPriority);
	m_fog.setPriority(FogPriority);
	m_fog.resetPos();
	m_fog.setMosaicEffect(true);
}

std::vector<ska::IniReader>& WorldImpl::getMobSettings() {
	return m_mobSettings;
}

Weather& WorldImpl::getFog() {
	return m_fog;
}

Weather& WorldImpl::getWeather() {
	return m_weather;
}

namespace {
	// The values of the keys of a section of a map .ini, to compare two maps
	std::string Values(const ska::IniReader& reader, const std::string& section, std::initializer_list<const char*> keys) {
		auto result = std::string{};
		for (const auto* key : keys) {
			const auto name = section + " " + key;
			result += (reader.exists(name) ? reader.get<std::string>(name) : std::string{ "-" }) + ";";
		}
		return result;
	}
}

void WorldImpl::setMap(const std::string& mapDirectory) {
	const ska::FileNameData fndata(mapDirectory);
	const auto& dataFile = mapDirectory + "/" + fndata.name + ".ini";
	const auto reader = ska::IniReader{ dataFile };
	const auto weather = Values(reader, "Weather", { "sprite", "transparency", "xintensity", "yintensity", "number" });
	if (weather != m_weatherShown) {
		m_weatherShown = weather;
		loadWeatherFromData(dataFile);
	}
	const auto fog = Values(reader, "Fog", { "sprite", "transparency", "xintensity", "yintensity", "number" });
	if (fog != m_fogShown) {
		m_fogShown = fog;
		loadFogFromData(dataFile);
	}

	// The wild chromis of the map : <map>/Monsters/0.ini, 1.ini... (MobSpawningSystem)
	m_mobSettings.clear();
	for (auto index = 0;; index++) {
		const auto file = mapDirectory + "/Monsters/" + std::to_string(index) + ".ini";
		if (!ska::Assets::exists(file)) {
			break;
		}
		m_mobSettings.emplace_back(file);
	}
}

void WorldImpl::loadFogFromData(const std::string& stringDataFile) {
	ska::IniReader reader(stringDataFile);

	const std::string& fogSpritePath = "Fog sprite";
	const auto sprite = reader.exists(fogSpritePath);
	// (A map without fog has no fog settings)
	if(!sprite) {
		SLOG(ska::LogLevel::Info) << "Le brouillard est inexistant sur cette map";
		m_fog.hide(true);
		return;
	}

	const auto xintensity = reader.get<int>("Fog xintensity");
	const auto yintensity = reader.get<int>("Fog yintensity");
	const auto number = reader.get<int>("Fog number");
	const auto transparency = reader.get<bool>("Fog transparency");

	const auto alpha = transparency ? WEATHER_ALPHA_LVL : 255;
	m_fog.load(reader.get<std::string>(fogSpritePath), number, 100, xintensity, yintensity, alpha);
	m_fog.hide(false);
}

void WorldImpl::loadWeatherFromData(const std::string& stringDataFile) {
	ska::IniReader reader(stringDataFile);
	const std::string& weatherSpritePath = "Weather sprite";
	// (An empty sprite : no weather)
	const auto sprite = reader.exists(weatherSpritePath) && !reader.get<std::string>(weatherSpritePath).empty();

	if(sprite) {
		const auto transparency = reader.get<bool>("Weather transparency");
		const auto xintensity = reader.get<int>("Weather xintensity");
		const auto yintensity = reader.get<int>("Weather yintensity");
		const auto number = reader.get<int>("Weather number");

		m_weather.load(reader.get<std::string>(weatherSpritePath), number, 100, xintensity, yintensity, transparency);
		m_weather.hide(false);
	} else {
		std::clog << "Le temps est inexistant sur cette map" << std::endl;
		m_weather.hide(true);
	}

}

bool WorldImpl::onSettingsChange(SettingsChangeEvent& sce) {
	if ((static_cast<int>(sce.eventType) & static_cast<int>(SettingsChangeEventType::WEATHER)) == static_cast<int>(SettingsChangeEventType::WEATHER)) {
		m_weather.hide(!sce.settings.getWeatherActive());
	}

	if ((static_cast<int>(sce.eventType) & static_cast<int>(SettingsChangeEventType::FOG)) == static_cast<int>(SettingsChangeEventType::FOG)) {
		m_fog.hide(!sce.settings.getFogActive());
	}

	return true;
}
