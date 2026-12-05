#pragma once
#include "Core/Draw/DrawableContainer.h"
#include "Core/Draw/DrawableFixedPriority.h"

class WorldState;
namespace ska {
	class Renderer;
}

// In a dungeon, only the room the player is in is seen : the rest of its floor is in the dark (ExploreCameraStrategy holds the camera on
// the room, and gives its place while it goes from one to the next) ; in a battle too (its camera moves)
class RoomShade : public ska::DrawableFixedPriority {
public:
	explicit RoomShade(WorldState& worldState);
	void graphicUpdate(ska::DrawableContainer& drawables);
	void render(ska::Renderer& renderer) const override;

private:
	WorldState& m_worldState;
};
