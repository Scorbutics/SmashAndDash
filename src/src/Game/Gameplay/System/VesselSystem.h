#pragma once
#include "Core/ECS/System.h"
#include "../VesselComponent.h"
#include "Core/ECS/Basics/Physic/PositionComponent.h"
#include "Graphic/GraphicComponent.h"
#include "Graphic/AnimatedTexture.h"

// The capture items of the battles (VesselComponent) : the flight on its arc (the vessel spins), the bounce where it lands,
// the opening (the open vessel and a burst of light that grows and fades), or its return in the hands of the trainer ;
// a capture : it shakes, then it clicks or opens.
// Its pictures, its look : the capture style (Capture/CaptureStyle : thrown on an arc, or painted on its target).
class VesselSystem : public ska::System< ska::RequiredComponent<VesselComponent, ska::PositionComponent, ska::GraphicComponent>, ska::PossibleComponent<>>  {
public:
	explicit VesselSystem(ska::EntityManager& entityManager);
	VesselSystem& operator=(const VesselSystem&) = delete;
	~VesselSystem() override = default;

	// A capture item thrown from a point on the ground to another (world pixels) : its entity. "returning" : the recall (it
	// disappears at the end)
	static ska::EntityId Throw(ska::EntityManager& entityManager, ska::Point<float> from, ska::Point<float> to, bool returning);

	static constexpr unsigned int BounceDuration = 220;
	static constexpr unsigned int OpenDuration = 650;
	// A capture : the vessel still while the chromis goes in, each shake, the click before it fades
	static constexpr unsigned int ShakeDelay = 500;
	static constexpr unsigned int ShakeDuration = 700;
	static constexpr unsigned int CaughtDuration = 900;

protected:
	void refresh(unsigned int ellapsedTime) override;

private:
	// Its sprite with its bottom centre on a point of the ground, at a height
	void place(ska::EntityId entity, ska::Point<float> ground, float height, int width, int spriteHeight);
	void open(ska::EntityId entity, VesselComponent& vessel);

	ska::EntityManager& m_entities;
	ska::AnimatedTexture m_spin;
	ska::AnimatedTexture m_open;
	ska::AnimatedTexture m_burst;
	// The style (CaptureStyle) : drawn this much bigger, thrown or painted, its frames
	float m_scale = 1.5F;
	bool m_travel = true;
	int m_frames = 1;
	int Width() const { return static_cast<int>(m_spin.getWidth()); }
	int Height() const { return static_cast<int>(m_spin.getHeight()); }
};
