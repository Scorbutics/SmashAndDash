#pragma once
#include <string>
#include "Canvas.h"
#include "ScreenOverlay.h"

namespace ska {
	class DrawableContainer;
}
class WorldState;

// The name of the zone the player comes into (the infinite world : the level of its chunk, Data/Battle/encounters.miniska
// zoneName) : a banner at the top of the screen, faded in and out, when the name changes (not during a battle). The level
// of the zone under it.
class ZoneBanner {
public:
	explicit ZoneBanner(WorldState& worldState);
	ZoneBanner(const ZoneBanner&) = delete;
	ZoneBanner& operator=(const ZoneBanner&) = delete;

	void refresh(unsigned int ellapsedTime);
	void graphicUpdate(ska::DrawableContainer& drawables);

	// How long it is shown (ms), its fades
	static constexpr unsigned int Shown = 3600;
	static constexpr unsigned int Fade = 500;

private:
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	ScreenOverlay m_piece;
	std::string m_zone;
	int m_level = 0;
	int m_season = -1;
	// How much of the region is painted (percents)
	int m_painted = 0;
	// Since it was shown (ms), Shown and more : hidden
	unsigned int m_age = Shown;
};
