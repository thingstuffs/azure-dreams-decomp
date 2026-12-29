#include "common.h"
#include "shared/town_pointees.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/motion.h"

/* Lets the camera follow its usual target again; the position it builds is not used. */
void reset_camera_chase_with_repeated_x(void) {
    ObjectPosition position;

    /* BUG: y takes the x of the player, and both are whole units where a position has 16.16. Nothing reads them: tcame_chase_fix_reset takes no position. */
    position.x.v = town_scene_root->position->variables[TOWN_VAR_X];
    position.y.v = town_scene_root->position->variables[TOWN_VAR_X];
    position.z.v = 0;
    town_scene_root->services->tcame_chase_set(0);
    town_scene_root->services->tcame_chase_fix_reset(&position);
}
