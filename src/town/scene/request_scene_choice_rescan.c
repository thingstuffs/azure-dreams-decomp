#include "common.h"
#include "town/data.h"

/* Asks for another pass over the choices of the scene. */
void request_scene_choice_rescan(void) { scene_choice_rescan_requested[0] = 1; }
