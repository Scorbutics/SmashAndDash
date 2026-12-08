#include "CreatureSoundRenderer.h"
#include "../Gameplay/Data/Settings.h"
#include "../Gameplay/CreatureGameEventDispatcher.h"

//const unsigned int CreatureSoundRenderer::SOUND_RENDERER_CHANNELS = 10;

CreatureSoundRenderer::CreatureSoundRenderer(CreatureGameEventDispatcher& ged) :
    SoundRenderer(ged),
	ska::Observer<SettingsChangeEvent>(std::bind(&CreatureSoundRenderer::onSettingsChange, this, std::placeholders::_1)),
	m_ged(ged){
	m_ged.ska::Observable<SettingsChangeEvent>::addObserver(*this);
}

CreatureSoundRenderer::~CreatureSoundRenderer() {
	m_ged.ska::Observable<SettingsChangeEvent>::removeObserver(*this);
}

bool CreatureSoundRenderer::onSettingsChange(SettingsChangeEvent& sce) {
	if ((static_cast<int>(sce.eventType) & static_cast<int>(SettingsChangeEventType::MUSIC_VOLUME)) == static_cast<int>(SettingsChangeEventType::MUSIC_VOLUME)) {
		setMasterVolume(sce.settings.getMasterVolume());
		setMusicVolume(sce.settings.getMusicVolume());
		setSoundVolume(sce.settings.getSoundVolume());
	}
	return true;
}
