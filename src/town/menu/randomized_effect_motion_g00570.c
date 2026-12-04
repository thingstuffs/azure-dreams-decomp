/* Initializes randomized effect motion and resets appearance when its countdown expires. */
/* inferred-strong randomized_effect_motion_g00570; joins PD:town/engine:800D0B20; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D0B20. */
#include "town/menu/randomized_effect_motion_g00570.h"
#include "shared/object_node.h"
#include "town/player/position.h"
#include "engine/window.h"
#include "town/menu.h"

/* Initializes the object record and a randomized motion vector. */
void initialize_randomized_motion_vector(RandomizedEffectMotionBody *obj, ObjectPosition *position, SpriteFrameState *record)
{
    s32 tilt_angle;
    s32 scale;
    s32 direction_angle;
    s32 direction_term;
    s32 init_value;
    SpriteSourceEntry *init_entry;
    s32 product;
    s32 scale_numerator;
    s32 scale_sample;
    s32 unit_scale;

    unit_scale = 0x1000;
    record->scale_y = unit_scale;
    record->color.word = 0x808080;
    record->scale_x = unit_scale;
    record->source = randomized_effect_sprite_sources[obj->variant];
    record->frame_entry = 0;
    record->frame_index = 0;
    record->frame_ticks = 0;

    init_entry = randomized_effect_animation_lists[obj->variant];
    if (init_entry != 0) {
        select_record_entry_and_value(record, init_entry, 0);
    }

    register_node(NODE_HEADER(obj), project_sprite_chain);

    if (obj->variant < 4) {
        init_value = scale_random_by_limit(0x1000);
        tilt_angle = 0x400;
        direction_angle = randomized_effect_base_angles[obj->variant] + (init_value & 0xFFFF);
    } else {
        direction_angle = scale_random_by_limit(0x1000) & 0xFFFF;
        tilt_angle = scale_random_by_limit(0x1000) & 0xFFFF;
    }
    scale_sample = scale_random_by_limit(0x1000) & 0xFFFF;
    scale_numerator = scale_sample + 0x1000;
    if (scale_numerator < 0) {
        scale_numerator = scale_sample + 0x101F;
    }
    scale = (s32)scale_numerator >> 5;
    product = rsin(direction_angle) * rsin(tilt_angle);
    if (product < 0) {
        product += 0xFFF;
    }
    position->velocity_x.v = product >> 12;

    direction_term = rcos(direction_angle);
    product = direction_term * rsin(tilt_angle);
    position->velocity_y.v = (product / 4096);

    position->velocity_z.v = rcos(tilt_angle);
    position->velocity_x.v *= scale;
    position->velocity_y.v *= scale;
    position->velocity_z.v *= scale;

    obj->velocity_x = position->velocity_x.v / 23;
    obj->velocity_y = position->velocity_y.v / 23;
    obj->velocity_z = position->velocity_z.v / 23;
    obj->ticks_left = 0x18;
    obj->callback = advance_motion_and_reset_appearance;

    add_motion_deltas_to_position(position);
    add_motion_deltas_to_position(position);
}

/* Updates the transform until the countdown expires, then resets appearance and advances state. */
void advance_motion_and_reset_appearance(RandomizedEffectMotionBody *state, ObjectPosition *transform, SpriteFrameState *appearance) {
    s32 ticks_left;

    ticks_left = state->ticks_left - 1;
    state->ticks_left = ticks_left;
    if (ticks_left < 0) {
        transform->velocity_x.v = 0;
        transform->velocity_y.v = 0;
        transform->velocity_z.v = 0;
        appearance->color.c.b = 0x40;
        appearance->color.c.g = 0x40;
        appearance->color.c.r = 0x40;
        appearance->tpage_abr = 0x20;
        appearance->flags = (u16) (appearance->flags | 0x1C);
        state->callback = decrease_primitive_brightness_and_mark_cleanup;
        transform->velocity_x.v = 0;
        transform->velocity_y.v = 0;
        transform->velocity_z.v =
            ((((u16) scale_random_by_limit(0x1000)) << 1) + 0x2000) << 4;
        return;
    }
    transform->velocity_x.v = (transform->velocity_x.v - state->velocity_x);
    transform->velocity_y.v = (transform->velocity_y.v - state->velocity_y);
    transform->velocity_z.v = (transform->velocity_z.v - state->velocity_z);
    add_motion_deltas_to_position(transform);
    if (randomized_effect_animation_lists[state->variant] != 0) {
        advance_sprite_animation_and_textures(appearance);
    }
}
