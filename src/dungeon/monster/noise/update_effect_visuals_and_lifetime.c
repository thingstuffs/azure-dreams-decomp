#include "shared/sprite_part_command.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"

#include "dungeon/effect/sprite/directional_depth_bias.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/depth_projection_work.h"

/* Grow and later fade Noise's flute effect, keeping its vertical offset and depth sorting right, and mark it for
 * removal when its time runs out. */
void update_effect_visuals_and_lifetime(TimedActorVisualEffectBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    SpritePartCommand *effect_params;
    DepthProjectionWork coord_work;
    SpriteFrameState *effect;
    s16 ticks_left;
    s32 brightness;
    s32 scaled_offset;
    s32 effect_depth;
    s32 reference_depth;
    s32 effect_size;
    ObjectPosition *reference_coords;

    ticks_left = body->ticks_remaining;
    effect = sprite;
    if (ticks_left < 21) {
        brightness = (ticks_left << 7) / 20;
        effect->color.c.r = effect->color.c.g =
            effect->color.c.b = brightness;
    }

    ticks_left = body->ticks_remaining;
    if (ticks_left >= 43) {
        effect_size = effect->scale_y + 0x2BC;
        effect->scale_x = effect->scale_y = effect_size;
    } else if (ticks_left >= 40) {
        effect_size = effect->scale_y + 0x226;
        effect->scale_x = effect->scale_y = effect_size;
    } else if (ticks_left >= 38) {
        effect_size = effect->scale_y + 0x190;
        effect->scale_x = effect->scale_y = effect_size;
    } else if (ticks_left >= 36) {
        effect_size = effect->scale_y + 0xC8;
        effect->scale_x = effect->scale_y = effect_size;
    } else if (ticks_left >= 26) {
        effect_size = effect->scale_y + 0x64;
        effect->scale_x = effect->scale_y = effect_size;
    }

    effect_params = effect->source;
    scaled_offset = ((effect_params->data.texture.height + effect_params->offset_y) * effect->scale_y) / ONE;
    effect->offset_y = -scaled_offset / 2;

    if (body->use_linked_position == NOISE_ANCHOR_CASTER) {
        coord_work.position.vx = position->x.w.i;
        coord_work.position.vy = position->y.w.i;
        coord_work.position.vz = position->z.w.i;
        effect_depth =
            RotTransPers(&coord_work.position, &coord_work.screen_xy, &coord_work.depth_cue, &coord_work.gte_flag);

        reference_coords = body->reference_position;
        coord_work.position.vx = reference_coords->x.w.i;
        coord_work.position.vy = reference_coords->y.w.i;
        coord_work.position.vz = reference_coords->z.w.i;
        reference_depth =
            RotTransPers(&coord_work.position, &coord_work.screen_xy, &coord_work.depth_cue, &coord_work.gte_flag);
        effect->depth_bias = effect_depth - reference_depth -
                             (view_direction_depth_biases[VIEW_DIRECTION(body->source_facing_angle)] * 2);
    } else {
        effect->depth_bias = 4;
    }
    advance_sprite_animation_and_textures(effect);
    body->ticks_remaining--;
    if (body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
