#pragma once
#include <string>
#include "Core/ECS/Component.h"

// A mark floating over a character (Character.mark : what is still to be done there, ex the masters of the start), drawn by
// WildCreatureMarks with the other marks of the map
struct CharacterMarkComponent {
	std::string text;
};

SKA_DECLARE_COMPONENT(CharacterMarkComponent);
