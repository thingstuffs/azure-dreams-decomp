#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade.h"
#include "slus.h"



/* cfail-repair: tf7-phase1-cache-v3 */
/* Advance effect motion, color, rotation, and size, and flag lifetime expiration. */
void update_color_cycling_spinning_sprite(ScaledRotationEffectBody *effect, void *motion_data, SpriteFrameState *sprite) {
    s16 size;
    s32 color_step;
    s32 color_index;
    s32 quarter_bias;
    s32 half_color;
    u16 frame;
    DirectedMovementSpell *owner;
    ObjectPosition *motion;
    ObjectFlagBlock *global_flags;

    owner = effect->owner;
    motion = (ObjectPosition *)motion_data;
    owner->active_child_count = (u16) (owner->active_child_count + 1);
    frame = effect->elapsed_ticks;
    frame = (u16) (frame + 1);
    color_step = (s16) frame;
    effect->elapsed_ticks = frame;
    color_step = color_step % 7;
    color_step += 1;
    advance_sprite_animation_and_textures(sprite);
    color_index = (s16) color_step;
    sprite->angle_z = (u16) (sprite->angle_z + 0x300);
    quarter_bias = color_index;
    if (color_index < 0) {
        quarter_bias = color_index + 3;
    }
    half_color = (s32) (color_index + ((u32) (color_step << 0x10) >> 0x1F)) >> 1;
    sprite->color.c.r = (s8) ((quarter_bias >> 2) << 7);
    sprite->color.c.g = (s8) ((s32) (((s16) half_color - (((s32) ((s16) half_color + ((u32) (half_color << 0x10) >> 0x1F)) >> 1) * 2)) << 0x10) >> 9);
    sprite->color.c.b = (s8) ((s32) ((color_index - (half_color * 2)) << 0x10) >> 9);
    size = (0x1400 / (s16) effect->lifetime) * (s16) effect->elapsed_ticks;
    sprite->scale_y = size;
    sprite->scale_x = size;
    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    if ((s16) effect->elapsed_ticks > effect->lifetime) {
        NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | 0x8000);
        global_flags = &object_flag_block;
        global_flags->flags = (s32) (global_flags->flags | 0x8000);
    }
}
