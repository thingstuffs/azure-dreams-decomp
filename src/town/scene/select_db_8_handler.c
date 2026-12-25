#include "common.h"

#include "town/scene.h"
/* What the guard says while the player has not been to the tower often enough. */
void *select_db_8_handler(void) { return tower_level_requirement_message; }
