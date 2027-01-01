#include "common.h"
#include "shared/game_work.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/person/motion.h"
#include "town/person/position.h"
#include "town/system.h"
#include "town/system/sprite_animation_hold_and_frame_selection.h"

/* Chooses a town person's animation by the heading relative to the camera.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Returns the quarter-turn sector of the stored angle relative to the offset input angle. */
u32 get_facing_sector(s32 angle) {
    s32 angle_delta;

    angle -= 0x600;
    angle_delta = (g_game_work.view.camera_rotation.parts.viewAngle - angle) & ANGLE_MASK;
    return angle_delta / ANGLE_QUARTER_TURN;
}

/* Stores the direction animations, starts the one for the heading and restarts its frame ticks. */
void store_value_table_and_reset_target(TownObjectRecord *object, SpriteFrameState *sprite,
                                        TownAnimationSource *direction_animations) {
    object->direction_animations = direction_animations;
    clear_animation_hold_and_select_sprite_frame(object, sprite,
                                                 object->direction_animations[get_facing_sector(object->heading)], 0);
    sprite->frame_ticks = 0;
}
