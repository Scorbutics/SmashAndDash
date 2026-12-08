#pragma once
#include "Core/ECS/Component.h"
#include "Core/Utils/TimeUtils.h"
#include "Core/ECS/ECSDefines.h"
#include "Core/Point.h"
#include "SkillDescriptor.h"

class SkillComponent {
public:
	SkillComponent(): range(0), battler(0), amplitude(0) {
		damage = 0;
		knockback = 0;
		speed = 0.01F;
		noise = 0;

		lastTime = ska::TimeUtils::getTicks();
		currentTime = lastTime;
		firstTime = lastTime;
	}

	int damage;
	int knockback;

	unsigned int range;

	int noise;

	ska::EntityId battler;
	ska::Point<int> origin;
	ska::Point<int> target;
	unsigned int currentTime;
	unsigned int lastTime;
	unsigned int firstTime;

	float speed;
	float amplitude;

	int power = 0;
	bool special = false;
	// A skill hits once
	bool spent = false;
	// Its sprite (Sprites/Fight/<id>.png), for its trail
	int spriteId = 0;
	// The skill used (its index in the skills of the chromis that used it), the fighter that dodged it (it goes through)
	unsigned int skillIndex = 0;
	ska::EntityId dodgedBy = 0;
	unsigned int trailCount = 0;
	// Its way (SkillDescriptor::path) ; a boomerang on its way back
	SkillPath path = SkillPath::Straight;
	bool returning = false;
	// A blow foreseen (Prescience) : it falls long after its thrower moved on, its miss does not leave it open
	bool foreseen = false;
};

SKA_DECLARE_COMPONENT(SkillComponent);
