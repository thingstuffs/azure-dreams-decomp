#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "town/minigame/keima.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "town/minigame.h"


/* Update the record for its current direction and set its direction flag. */
void update_directional_record(KeimaPathActor *orientation, KeimaPathActor *state_ptr, SpriteFrameState *sprite) {
    s32 direction;
    u8 *direction_data;
    s32 angle_sector;
    u16 angle;
    u16 flags;
    u8 *frames;

    angle = (orientation->facing + 0x2000) & 0xFFF;
    orientation->facing = angle;
    angle_sector = (s32)(g_game_work.view.camera_rotation.parts.viewAngle + angle + 0x100) >> 9;
    direction = angle_sector & 7;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        frames = sprite->frameTable;
        select_sprite_entry(sprite, frames[direction], 0);
    }
    if (state_ptr->sprite_direction == direction) {
        /* Keep the current frame and still update the direction flag below. */
    } else {
        direction_data = sprite->frameTable;
        if (direction_data != 0) {
            select_indirect_table_entry(sprite, direction_data[direction], sprite->frame_index);
        }
        state_ptr->sprite_direction = direction;
    }
    direction_data = dir_sprite_flag + direction;
    if (direction_data[0] != 0) {
        flags = sprite->flags | SPRITE_FLIP_X;
    } else {
        flags = sprite->flags & ~SPRITE_FLIP_X;
    }
    sprite->flags = flags;
}
