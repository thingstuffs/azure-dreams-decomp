#include "common.h"

#include "town/scene.h"
/* What the guard says while the player has not been to the tower often enough. */
void *get_tower_requirement_message(void) { return tower_level_requirement_message; }
