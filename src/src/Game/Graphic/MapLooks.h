#pragma once
#include "Core/Draw/DrawableContainer.h"
#include "PaperLook.h"
#include "RoofView.h"
#include "RoomShade.h"
#include "TowerLight.h"

class WorldState;

// How the map looks, on the map (StateMap) as in a battle fought on it (StateFight) : painted on paper with the bare paper of
// its borders, the dark around the room of a dungeon, the roof of a tower, the light of its floors. A look added here is
// seen in both.
class MapLooks {
public:
	explicit MapLooks(WorldState& worldState) : m_paper(worldState), m_shade(worldState), m_roof(worldState), m_tower(worldState) {}

	void graphicUpdate(ska::DrawableContainer& drawables) {
		m_tower.graphicUpdate(drawables);
		m_roof.graphicUpdate(drawables);
		m_shade.graphicUpdate(drawables);
		m_paper.graphicUpdate(drawables);
	}

private:
	PaperLook m_paper;
	RoomShade m_shade;
	RoofView m_roof;
	TowerLight m_tower;
};
