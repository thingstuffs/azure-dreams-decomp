#include "engine/graphics/sprite_animation.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "dungeon/effect/depth_projection_work.h"
#include "dungeon/monster/noise/attack_particle.h"

#include "modules/dungeon_ovl_7f43f800_p01.h"

/* Moves, damps, expands, and fades the effect sprite, adjusting its draw depth against the stored anchor
 * and facing. */
void damp_and_fade_effect_sprite(NoiseAttackParticleBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    DepthProjectionWork projection;
    s16 next_life;
    s16 life;
    s32 effect_depth;
    s32 render_value;
    ObjectPosition *anchor;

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

    anchor = effect->anchor;
    projection.position.vx = anchor->x.w.i;
    projection.position.vy = anchor->y.w.i;
    projection.position.vz = anchor->z.w.i;
    sprite->depth_bias = effect_depth -
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag) -
        view_direction_depth_biases[((g_game_work.view.camera_rotation.parts.viewAngle + effect->facing + 0x100) >> 9) & 7] * 2;

    life = effect->remaining;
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
    next_life = effect->remaining - 1;
    effect->remaining = next_life;
    if ((next_life << 16) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
