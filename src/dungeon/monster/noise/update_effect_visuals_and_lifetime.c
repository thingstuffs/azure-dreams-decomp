#include "shared/sprite_part_command.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"

#include "modules/dungeon_ovl_7f43f800_p01.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/depth_projection_work.h"

/* Update effect brightness, size and position, then decrement its lifetime. */
void update_effect_visuals_and_lifetime(TimedActorVisualEffectBody *state_arg, ObjectPosition *position, SpriteFrameState *effect_arg)
{
    TimedActorVisualEffectBody *state = state_arg;
    DepthProjectionWork coord_work;
    ObjectPosition *effect_coords;
    SpriteFrameState *effect;
    s16 ticks_left;
    s16 next_ticks;
    s32 brightness;
    s32 scaled_offset;
    s32 position_value;
    s32 reference_value;
    s32 effect_size;
    ObjectPosition *reference_coords;

    effect_coords = position;

    ticks_left = state->ticks_remaining;
    effect = effect_arg;
    if (ticks_left < 0x15) {
        brightness = (ticks_left << 7) / 20;
        effect->color.c.r = effect->color.c.g =
            effect->color.c.b = brightness;
    }

    ticks_left = state->ticks_remaining;
    if (ticks_left >= 0x2B) {
        effect_size = effect->scale_y + 0x2BC;
        effect->scale_y = effect_size;
        effect->scale_x = effect_size;
    } else if (ticks_left >= 0x28) {
        effect_size = effect->scale_y + 0x226;
        effect->scale_y = effect_size;
        effect->scale_x = effect_size;
    } else if (ticks_left >= 0x26) {
        effect_size = effect->scale_y + 0x190;
        effect->scale_y = effect_size;
        effect->scale_x = effect_size;
    } else if (ticks_left >= 0x24) {
        effect_size = effect->scale_y + 0xC8;
        effect->scale_y = effect_size;
        effect->scale_x = effect_size;
    } else if (ticks_left >= 0x1A) {
        effect_size = effect->scale_y + 0x64;
        effect->scale_y = effect_size;
        effect->scale_x = effect_size;
    }

    {
        SpritePartCommand *effect_params;

        effect_params = effect->source;
        scaled_offset = (effect_params->data.texture.height + effect_params->offset_y) *
                  effect->scale_y;
    }
    if (scaled_offset < 0) {
        scaled_offset += 0xFFF;
    }
    scaled_offset >>= 12;
    effect->offset_y = (s16)(((s32)(-scaled_offset)) / 2);

    if (state->use_linked_position == 0) {
        coord_work.position.vx = effect_coords->x.w.i;
        coord_work.position.vy = effect_coords->y.w.i;
        coord_work.position.vz = effect_coords->z.w.i;
        position_value = RotTransPers(&coord_work.position, &coord_work.screen_xy, &coord_work.depth_cue, &coord_work.gte_flag);

        reference_coords = state->reference_position;
        coord_work.position.vx = reference_coords->x.w.i;
        coord_work.position.vy = reference_coords->y.w.i;
        coord_work.position.vz = reference_coords->z.w.i;
        reference_value = RotTransPers(&coord_work.position, &coord_work.screen_xy, &coord_work.depth_cue, &coord_work.gte_flag);
        effect->depth_bias = position_value - reference_value -
            (view_direction_depth_biases[((g_game_work.view.camera_rotation.parts.viewAngle + state->direction + 0x100) >> 9) & 7] * 2);
    } else {
        effect->depth_bias = 4;
    }
    advance_sprite_animation_and_textures(effect);
    next_ticks = state->ticks_remaining - 1;
    state->ticks_remaining = next_ticks;
    if ((next_ticks << 16) <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
