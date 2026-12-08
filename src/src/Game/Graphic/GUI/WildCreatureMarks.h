#pragma once
#include "Canvas.h"
#include "Core/ECS/System.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Core/ECS/Basics/Physic/HitboxComponent.h"
#include "Graphic/GraphicComponent.h"
#include "../../Gameplay/Control/GridMovementComponent.h"
#include "../../Gameplay/Mobs/WildCreatureComponent.h"
#include "../../Gameplay/Mobs/System/ArrivalSystem.h"

namespace ska {
	class CameraSystem;
	class DrawableContainer;
}

// Over the map, zoomed with it : a mark over a wild chromis that notices the player (GridMovementComponent::seeing) :
// a red "!" when it charges, a blue "?!" when it runs away. It pops, then fades. A hideout rustles before a chromis comes
// out of it.
class WildCreatureMarks :
	public ska::System<ska::RequiredComponent<WildCreatureComponent, ska::PositionComponent, ska::HitboxComponent, ska::GraphicComponent>, ska::PossibleComponent<GridMovementComponent>> {
public:
	// arrivals : the hideouts that rustle (bits of leaves and dust jump out of them)
	WildCreatureMarks(ska::EntityManager& entityManager, ska::CameraSystem& camera, const ArrivalSystem* arrivals = nullptr);
	// (And the marks over the characters : CharacterMarkComponent)
	~WildCreatureMarks() override = default;

	static constexpr unsigned int Duration = 1100;

	void graphicUpdate(ska::DrawableContainer& drawables);

protected:
	void refresh(unsigned int) override {}

private:
	void render(Ui::Canvas& canvas);

	ska::EntityManager& m_entities;
	ska::CameraSystem& m_camera;
	unsigned int m_time = 0;
	const ArrivalSystem* m_arrivals;
	Ui::Layer m_layer;
};
