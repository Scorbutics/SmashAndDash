#include "Game/__internalConfig/LoggerConfig.h"
#include "SkillRefreshSystem.h"
#include "Core/Utils/TimeUtils.h"
#include "Base/Values/Numbers/NumberUtils.h"
#include "Core/Utils/PhysicUtils.h"
#include "Core/Utils/RectangleUtils.h"
#include "Base/IO/Readers/IniReader.h"
#include "Core/Inputs/InputContextManager.h"
#include "../../CustomEntityManager.h"
#include <SDL3/SDL_stdinc.h>
#include <algorithm>
#include <cmath>

SkillRefreshSystem::SkillRefreshSystem(ska::EntityManager& em, BattleStage& stage) :
	System(em),
	m_entities(em),
	m_stage(stage) {

}

void SkillRefreshSystem::refresh(unsigned int ellapsedTime) {
	// A step per logic update (20 ms) : shorter in slow motion, none during a hit stop
	const auto timeFactor = ellapsedTime == 0 ? 0.F : static_cast<float>(m_stage.delta()) / static_cast<float>(ellapsedTime);
	if (timeFactor <= 0.F) {
		return;
	}
	const auto& processed = getEntities();
	for (ska::EntityId entityId : processed) {
		auto& sc = m_componentAccessor.get<SkillComponent>(entityId);
		auto& mc = m_componentAccessor.get<ska::MovementComponent>(entityId);
		auto& pc = m_componentAccessor.get<ska::PositionComponent>(entityId);

		const unsigned int t = sc.currentTime;

		/* Example : sinusoidal move with noise */
		// At least 300 pixels per second : a slow skill is avoided too easily and stays on the screen
		mc.vx = std::max(sc.speed + 1, 6.F);
		mc.vy = sc.amplitude * static_cast<float>(ska::NumberUtils::sinus((t-sc.firstTime + sc.noise) * M_PI / 180));
		mc.vz = 0;
		/* End of example */

		auto pp = ska::PolarPoint<float>::polar(sc.target.x - sc.origin.x,  sc.target.y - sc.origin.y);
		ska::Point<float> emptyFloatPoint;
		ska::Point<float> velocityPoint(mc.vx, mc.vy);
		const auto& directionalPoint = ska::Point<float>::rotate(emptyFloatPoint, pp.angle, velocityPoint);
		mc.vx = directionalPoint.x;
		mc.vy = directionalPoint.y;
		// A skill has no physics body : it moves by itself (pixels per frame), through the obstacles.
		// It crosses its range in 6 frames at least : a fast skill (ex : a melee attack) can touch its target.
		const auto maxStep = std::max(4.F, static_cast<float>(sc.range) / 6.F);
		const auto step = std::sqrt(mc.vx * mc.vx + mc.vy * mc.vy);
		const auto factor = (step > maxStep ? maxStep / step : 1.F) * timeFactor;
		const auto before = ska::Point<float>{ static_cast<float>(pc.x), static_cast<float>(pc.y) };
		pc.x += static_cast<long>(mc.vx * factor);
		pc.y += static_cast<long>(mc.vy * factor);

		// Bouncing : drawn hopping along its way (it touches as on the ground)
		if (sc.path == SkillPath::Bounce && m_componentPossibleAccessor.get<ska::GraphicComponent>(entityId) != nullptr) {
			const auto travelled = std::sqrt(static_cast<float>(ska::RectangleUtils::distanceSquared<int>(sc.origin, pc)));
			m_componentPossibleAccessor.get<ska::GraphicComponent>(entityId)->effect.offsetY = -static_cast<int>(std::abs(std::sin(travelled / 60.F * 3.14159265F)) * 30.F);
		}
		// Its trail : where it passes, every other update (a ray : at each one, a line of light)
		if (!sc.spent && (sc.path == SkillPath::Beam || (++sc.trailCount % 2) == 0) && m_componentPossibleAccessor.get<ska::GraphicComponent>(entityId) != nullptr) {
			const auto& sprite = m_componentPossibleAccessor.get<ska::GraphicComponent>(entityId)->animatedSprites;
			if (!sprite.empty()) {
				auto trail = BattleMark{};
				trail.kind = BattleMark::Kind::Trail;
				trail.position = ska::Point<float>{ static_cast<float>(pc.x) + static_cast<float>(sprite[0].getWidth()) / 2.F, static_cast<float>(pc.y) + static_cast<float>(sprite[0].getHeight()) / 2.F };
				trail.value = sc.spriteId;
				trail.ray = sc.path == SkillPath::Beam;
				m_stage.mark(trail);
				// A ray : between its last two places too, without a gap
				if (trail.ray) {
					trail.position.x -= (static_cast<float>(pc.x) - before.x) / 2.F;
					trail.position.y -= (static_cast<float>(pc.y) - before.y) / 2.F;
					m_stage.mark(trail);
				}
			}
		}

		/* Max range reached : delete the skill */
		if (static_cast<unsigned int>(ska::RectangleUtils::distanceSquared<int>(sc.origin, pc)) > sc.range*sc.range) {
			// A boomerang comes back to the one that threw it (where it is now), and can hit again
			if (sc.path == SkillPath::Boomerang && !sc.returning && sc.range > 0) {
				sc.returning = true;
				sc.dodgedBy = 0;
				sc.target = sc.origin;
				if (m_entities.hasComponent<ska::PositionComponent>(sc.battler)) {
					const auto& back = m_entities.getComponent<ska::PositionComponent>(sc.battler);
					sc.target = ska::Point<int>{ static_cast<int>(back.x), static_cast<int>(back.y) };
				}
				sc.origin = ska::Point<int>{ static_cast<int>(pc.x), static_cast<int>(pc.y) };
				continue;
			}
			if (!sc.spent && !sc.foreseen) {
				SLOG(ska::LogLevel::Debug) << "Battle : a skill missed at " << pc.x << ", " << pc.y;
				// (Once for the particles of an attack, none of which touched)
				if (std::find(m_stage.missed.begin(), m_stage.missed.end(), sc.battler) == m_stage.missed.end()) {
					m_stage.missed.push_back(sc.battler);
				}
			}
			scheduleDeferredRemove(entityId);
		}

		sc.lastTime = sc.currentTime;
		sc.currentTime = ska::TimeUtils::getTicks();
	}
}

SkillRefreshSystem::~SkillRefreshSystem() {
}
