#include "engine/graphics/sprite_animation.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libgte.h"
#include "dungeon/effect/depth_projection_work.h"

typedef long long s64;

typedef struct S_80D17000_2 {
    u8 pad_00[0x94];
    s16 unk_94;
    u16 unk_96;
    u8 pad_98[0x10];
    void * unk_A8;
} S_80D17000_2;   /* arg0 in damp_and_fade_effect_sprite */

   /* other in damp_and_fade_effect_sprite */


#include "modules/dungeon_ovl_7f43f800_p01.h"

/* Move and damp the effect, expand and fade its sprite, and expire its lifetime. */
/* Moves, damps, expands, and fades the effect sprite, adjusting its draw depth against the stored anchor
 * and facing. */
void damp_and_fade_effect_sprite(void *effect_arg, ObjectPosition *motion_arg, SpriteFrameState *sprite)
{
    ObjectPosition *motion = motion_arg;
    S_80D17000_2 *effect = effect_arg;
    DepthProjectionWork projection;
    s16 next_life;
    s16 life;
    s32 effect_depth;
    s32 render_value;
    MovingPosition *anchor;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v = motion->velocity_x.v * 9 / 10;
    motion->velocity_y.v = motion->velocity_y.v * 9 / 10;
    motion->velocity_z.v = motion->velocity_z.v * 8 / 10;

    if (sprite->scale_x == 0) {
        sprite->scale_y = 0x400;
        sprite->scale_x = 0x400;
    }

    render_value = sprite->scale_y + 0x32;
    sprite->scale_y = render_value;
    sprite->scale_x = render_value;

    projection.position.vx = motion->x.w.i;
    projection.position.vy = motion->y.w.i;
    projection.position.vz = motion->z.w.i;
    effect_depth = RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag);

    anchor = effect->unk_A8;
    projection.position.vx = anchor->x;
    projection.position.vy = anchor->y;
    projection.position.vz = anchor->z;
    sprite->depth_bias = effect_depth -
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag) -
        view_direction_depth_biases[((g_game_work.view.camera_rotation.parts.viewAngle + effect->unk_94 + 0x100) >> 9) & 7] * 2;

    life = ((s16)effect->unk_96);
    if (life < 10) {
        sprite->tpage_abr = 0x20;
        sprite->clut = 0xFF80;
        sprite->flags |= 0xC;
        render_value = (life << 7) / 10;
        sprite->color.c.b = render_value;
        sprite->color.c.g = render_value;
        sprite->color.c.r = render_value;
    }

    advance_sprite_animation_and_textures(sprite);
    next_life = effect->unk_96 - 1;
    effect->unk_96 = next_life;
    if ((next_life << 16) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
