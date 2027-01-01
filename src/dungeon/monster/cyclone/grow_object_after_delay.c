#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/cyclone.h"
#include "engine/graphics.h"
#include "slus.h"
#include "dungeon/monster/cyclone_frames.h"

/* Updates object direction and grows it to full scale after an eight-tick delay. */
void grow_object_after_delay(DirectionalRenderObjectBody *animation, ObjectPosition *unused_position,
                             SpriteFrameState *sprite) {
    s32 direction_index;
    u16 scale;

    animation->ticks++;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        direction_index = g_game_work.view.camera_rotation.parts.viewAngle;
        direction_index += animation->facing_angle;
        direction_index += ANGLE_STEP / 2;
        direction_index >>= DIRECTION_SHIFT;
        direction_index &= DIRECTION_MASK;
        select_sprite_entry(sprite, cyclone_move_direction_frames[direction_index], 0);
    }

    switch (animation->phase) {
    case CYCLONE_GROWTH_DELAY:
        if (animation->ticks >= 8) {
            animation->phase++;
        }
        break;
    case CYCLONE_GROWING:
        scale = sprite->scale_y + 0x100;
        sprite->scale_x = sprite->scale_y = scale;
        if (scale >= ONE || sprite->scale_y >= ONE) {
            sprite->scale_x = sprite->scale_y = ONE;
            animation->phase++;
        }
        break;
    case CYCLONE_FULL_SIZE:
        break;
    }
}
