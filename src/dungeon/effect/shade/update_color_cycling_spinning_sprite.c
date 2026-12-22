#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade.h"
#include "slus.h"




/* Advance effect motion, color, rotation, and size, and flag lifetime expiration. */
void update_color_cycling_spinning_sprite(ScaledRotationEffectBody *effect, ObjectPosition *motion_data, SpriteFrameState *sprite) {
    s16 size;
    s32 color_step;
    s32 color_index;
    s32 quarter_bias;
    s32 half_color;
    u16 frame;
    ObjectFlagBlock *global_flags;

    effect->owner->active_child_count++;
    frame = effect->elapsed_ticks;
    frame++;
    color_step = (s16) frame;
    effect->elapsed_ticks = frame;
    color_step = color_step % 7;
    color_step += 1;
    advance_sprite_animation_and_textures(sprite);
    color_index = (s16) color_step;
    sprite->angle_z += 0x300;
    quarter_bias = color_index;
    if (color_index < 0) {
        quarter_bias = color_index + 3;
    }
    half_color = (s32) (color_index + ((u32) (color_step << 0x10) >> 0x1F)) >> 1;
    sprite->color.c.r = (quarter_bias >> 2) << 7;
    sprite->color.c.g = (s32) (((s16) half_color - (((s32) ((s16) half_color + ((u32) (half_color << 0x10) >> 0x1F)) >> 1) * 2)) << 0x10) >> 9;
    sprite->color.c.b = (s32) ((color_index - (half_color * 2)) << 0x10) >> 9;
    size = (0x1400 / (s16) effect->lifetime) * (s16) effect->elapsed_ticks;
    sprite->scale_x = sprite->scale_y = size;
    motion_data->x.v = (s32) (motion_data->x.v + motion_data->velocity_x.v);
    motion_data->y.v = (s32) (motion_data->y.v + motion_data->velocity_y.v);
    motion_data->z.v = (s32) (motion_data->z.v + motion_data->velocity_z.v);
    if ((s16) effect->elapsed_ticks > effect->lifetime) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags = &object_flag_block;
        global_flags->flags |= OBJECT_REMOVE_PENDING;
    }
}
