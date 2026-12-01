#pragma once
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/DrawableFixedPriority.h"
#include "Graphic/Texture.h"
#include "RoofIntro.h"
#include "RoofSounds.h"

class WorldState;
namespace ska {
	class Renderer;
}

// The roof of a tower (World/Roof) : behind the map the land far below, the clouds over it, the shaft and the crown of the tower ; in front of
// the characters the near parapet, the clouds of the storm that turn around it. (Nothing half transparent is filled : the alpha of the
// world is its paint, Shaders/paper)
class RoofView {
public:
	explicit RoofView(WorldState& worldState);
	RoofView(const RoofView&) = delete;
	RoofView& operator=(const RoofView&) = delete;
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	class Layer : public ska::DrawableFixedPriority {
	public:
		Layer(const RoofView& view, bool front, int priority);
		void render(ska::Renderer& renderer) const override;
	private:
		const RoofView& m_view;
		bool m_front;
	};
	void back(ska::Renderer& renderer) const;
	void front(ska::Renderer& renderer) const;
	void cloud(ska::Renderer& renderer, const ska::Texture& texture, float x, float y, float scale, float alpha) const;
	void rings(ska::Renderer& renderer) const;
	void strikes(ska::Renderer& renderer) const;
	void bolt(ska::Renderer& renderer, float x, float y, int seed, float left) const;

	WorldState& m_worldState;
	RoofIntro m_intro;
	RoofSounds m_sounds;
	Layer m_back, m_front;
	mutable ska::Texture m_land, m_landBefore, m_ring, m_spark, m_cloud, m_storm, m_crown, m_parapet;
	mutable int m_shown = 0, m_shownBefore = 0;
	mutable bool m_loaded = false;
};
