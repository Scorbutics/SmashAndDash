#pragma once
#include <map>
#include <vector>
#include "Canvas.h"
#include "Graphic/Texture.h"

namespace ska {
	class CameraSystem;
	class DrawableContainer;
	class EntityManager;
}
class Angler;

// The line of the trainer fishing (World/Angler, World/Fishing.h), over the world, zoomed with it : the line from the tip of its rod
// (where its sheet draws it : Sprites/Fishing/tips.txt) to the float (Sprites/Fishing/bobber.png ; tools/assets/fishing3d.sh), sagging
// when slack ; the rings and the drops on the water ; the "!" over the trainer when it bites ; the Pokemon that leaps out of the water
// at the float (its sheet, facing the trainer), its lower part in the water as it comes out and falls back in. Over the characters,
// under the light of the map ; the "!" over everything, as the marks of the wild Pokemon
class FishingView {
public:
	FishingView(ska::EntityManager& entities, ska::CameraSystem& camera, const Angler& angler);

	void graphicUpdate(ska::DrawableContainer& drawables);

private:
	void render(Ui::Canvas& canvas);
	void renderMark(Ui::Canvas& canvas);
	const ska::Texture& monster(int species);

	ska::EntityManager& m_entities;
	ska::CameraSystem& m_camera;
	const Angler& m_angler;
	Ui::Layer m_layer;
	Ui::Layer m_markLayer;
	ska::Texture m_bobber;
	// [row][pose] : the tip of the rod in the frame
	std::vector<std::vector<ska::Point<int>>> m_tips;
	std::map<int, ska::Texture> m_monsters;
	// Where the tip was drawn last (the mark over the trainer)
	ska::Point<int> m_head;
};
