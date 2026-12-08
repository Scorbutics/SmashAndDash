#pragma once
#include "Game/__internalConfig/LoggerConfig.h"
#include "Base/Patterns/Observer.h"
#include "Audio/SoundRenderer.h"
#include "../Gameplay/Data/SettingsChangeEvent.h"
#include "../Gameplay/CreatureGameEventDispatcher.h"

class CreatureSoundRenderer :
	public ska::SoundRenderer,
	public ska::Observer<SettingsChangeEvent> {

public:
	explicit CreatureSoundRenderer(CreatureGameEventDispatcher& ged);
	CreatureSoundRenderer(CreatureSoundRenderer&&) = default;
	CreatureSoundRenderer(const CreatureSoundRenderer&) = delete;
	void operator=(const CreatureSoundRenderer&) = delete;

	bool onSettingsChange(SettingsChangeEvent& sce);
	virtual ~CreatureSoundRenderer();

private:
	CreatureGameEventDispatcher& m_ged;
	static const unsigned int SOUND_RENDERER_CHANNELS;
};

