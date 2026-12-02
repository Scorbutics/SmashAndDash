#pragma once
#include "Core/ECS/Component.h"

// What the trainer holds, nothing at the start of a new game (Levels/start.miniska gives them, Character.give ; a trainer created
// later holds what its save says : WorldState::equipTrainer).
// Its brush : the world gains its colours where it goes
struct BrushComponent {};
// Its Carnet : the Pokemon seen, fought, caught are noted
struct CarnetComponent {};
// Its stride : it runs (the run key ; earned at the first Croquis : the Carnet mark "course" ; until then the wild Pokemon charge slower
// than its walk : WildPokemonComponent ReactToPlayer)
struct RunnerComponent {};

SKA_DECLARE_COMPONENT(BrushComponent);
SKA_DECLARE_COMPONENT(CarnetComponent);
SKA_DECLARE_COMPONENT(RunnerComponent);
