#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "town/minigame/keima.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "town/minigame.h"

/* Select the racer's camera-relative frames and horizontal flip, restarting a completed animation. */
void update_racer_sprite_direction(KeimaPathActor *orientation, KeimaPathActor *actor, SpriteFrameState *sprite) {
    s32 direction;
    u8 *direction_data;
    s32 angle_sector;
    u16 angle;
    u16 flags;
    u8 *frames;

    angle = (orientation->facing + 0x2000) & ANGLE_MASK;
    orientation->facing = angle;
    angle_sector = (g_game_work.view.camera_rotation.parts.viewAngle + angle + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
    direction = angle_sector & DIRECTION_MASK;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        frames = sprite->frameTable;
        select_sprite_entry(sprite, frames[direction], 0);
    }
    if (actor->sprite_direction == direction) {
        /* Keep the current frame and still update the direction flag below. */
    } else {
        direction_data = sprite->frameTable;
        if (direction_data != NULL) {
            set_sprite_group_frame(sprite, direction_data[direction], sprite->frame_index);
        }
        actor->sprite_direction = direction;
    }
    direction_data = dir_sprite_flag + direction;
    if (direction_data[0] != 0) {
        flags = sprite->flags | SPRITE_FLIP_X;
    } else {
        flags = sprite->flags & ~SPRITE_FLIP_X;
    }
    sprite->flags = flags;
}
