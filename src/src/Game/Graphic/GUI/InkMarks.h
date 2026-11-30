#pragma once
#include "Graphic/Texture.h"
#include "Canvas.h"

namespace ska {
	class DrawableContainer;
}
class WorldState;

// The marks of invisible ink (Levels/ink.miniska : the characters encre_...) : a glow over them that the sketch does not touch
// (drawn with the interface), softer where the world has its colours ; out of the screen, on its edge, its way
class InkMarks {
public:
	explicit InkMarks(WorldState& worldState);
	InkMarks(const InkMarks&) = delete;
	InkMarks& operator=(const InkMarks&) = delete;

	// Shown from as far as this (blocks)
	static constexpr float Sight = 26.F;
	void refresh(unsigned int ellapsedTime) { m_time += ellapsedTime; }
	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	void render(Ui::Canvas& canvas) const;

	WorldState& m_worldState;
	mutable ska::Texture m_image;
	mutable bool m_loaded = false;
	Ui::Layer m_layer;
	unsigned int m_time = 0;
};
