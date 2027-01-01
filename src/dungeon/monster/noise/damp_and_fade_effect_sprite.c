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

#include "dungeon/effect/sprite/directional_depth_bias.h"

/* Moves, damps, expands, and fades the effect sprite, adjusting its draw depth against the stored anchor
 * and facing. */
void damp_and_fade_effect_sprite(NoiseAttackParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    DepthProjectionWork projection;
    s16 life;
    s32 effect_depth;
    s32 scale;
    s32 brightness;
    ObjectPosition *anchor;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v = position->velocity_x.v * 9 / 10;
    position->velocity_y.v = position->velocity_y.v * 9 / 10;
    position->velocity_z.v = position->velocity_z.v * 8 / 10;

    if (sprite->scale_x == 0) {
        sprite->scale_x = sprite->scale_y = ONE / 4;
    }

    scale = sprite->scale_y + 0x32;
    sprite->scale_x = sprite->scale_y = scale;

    projection.position.vx = position->x.w.i;
    projection.position.vy = position->y.w.i;
    projection.position.vz = position->z.w.i;
    effect_depth =
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag);

    anchor = effect->visual.reference_position;
    projection.position.vx = anchor->x.w.i;
    projection.position.vy = anchor->y.w.i;
    projection.position.vz = anchor->z.w.i;
    sprite->depth_bias =
        effect_depth -
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag) -
        view_direction_depth_biases[VIEW_DIRECTION(effect->visual.source_facing_angle)] * 2;

    life = effect->visual.ticks_remaining;
    if (life < 10) {
        sprite->tpage_abr = BLEND_ADD;
        sprite->clut = -CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        brightness = (life << 7) / 10;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    }

    advance_sprite_animation_and_textures(sprite);
    effect->visual.ticks_remaining--;
    if (effect->visual.ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
