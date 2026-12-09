#pragma once
#include <string>
#include "Core/Draw/DrawableContainer.h"
#include "GUI/Canvas.h"
#include "Graphic/Texture.h"
#include "../Gameplay/World/Roof.h"

class WorldState;

// How the master of the storm shows itself on the roof (Roof::intro, its moments : Roof::Intro) : the wind stops, the strokes of the rune light
// one by one, the colours of the land rise in threads, a shadow passes below, a flash and its silhouette, its name painted with a brush
class RoofIntro {
public:
	explicit RoofIntro(WorldState& worldState);
	RoofIntro(const RoofIntro&) = delete;
	RoofIntro& operator=(const RoofIntro&) = delete;

	void graphicUpdate(ska::DrawableContainer& drawables);
	// Over the land, under the tower ; on the roof ; in front of all
	void below(ska::Renderer& renderer, float middleX, float middleY) const;
	void floor(ska::Renderer& renderer, float middleX, float middleY) const;
	void over(ska::Renderer& renderer, float middleX, float middleY) const;
	// The master, charging over the roof (the second act) : its shadow on the floor, itself
	void hovering(ska::Renderer& renderer, float middleX, float middleY, bool shadow) const;

private:
	void load() const;
	void light(ska::Renderer& renderer, float x, float y, float scale, float alpha) const;
	void threads(ska::Renderer& renderer, float middleX, float middleY, bool behind) const;
	void name(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	Ui::Layer m_layer;
	mutable ska::Texture m_spark, m_master, m_shadow;
	mutable std::string m_name;
	mutable int m_named = 0;
	mutable bool m_loaded = false;
};
