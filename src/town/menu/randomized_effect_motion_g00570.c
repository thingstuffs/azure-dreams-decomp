/* Initializes randomized effect motion and resets appearance when its countdown expires. */
#include "town/menu/randomized_effect_motion_g00570.h"
#include "shared/object_node.h"
#include "town/player/position.h"
#include "engine/window.h"
#include "town/menu.h"
#include "shared/direction.h"

/* Sets up the variant's effect sprite and throws it in a random direction, level for the first four variants. */
void initialize_scattered_effect_sprite(RandomizedEffectMotionBody *obj, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 tilt_angle;
    s32 scale;
    s32 direction_angle;
    s32 direction_term;
    s32 random_angle;
    SpriteSourceEntry *init_entry;
    s32 product;
    s32 scale_numerator;
    s32 scale_sample;

    sprite->scale_y = ONE;
    sprite->color.word = COLOR_NEUTRAL;
    sprite->scale_x = ONE;
    sprite->source = randomized_effect_sprite_sources[obj->variant];
    sprite->frame_entry = 0;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;

    init_entry = randomized_effect_animation_lists[obj->variant];
    if (init_entry != 0) {
        select_record_entry_and_value(sprite, init_entry, 0);
    }

    register_node(NODE_HEADER(obj), project_sprite_chain);

    if (obj->variant < 4) {
        random_angle = scale_random_by_limit(ANGLE_FULL_TURN);
        tilt_angle = ANGLE_QUARTER_TURN;
        direction_angle = randomized_effect_base_angles[obj->variant] + (random_angle & 0xFFFF);
    } else {
        direction_angle = scale_random_by_limit(ANGLE_FULL_TURN) & 0xFFFF;
        tilt_angle = scale_random_by_limit(ANGLE_FULL_TURN) & 0xFFFF;
    }
    scale_sample = scale_random_by_limit(0x1000) & 0xFFFF;
    scale_numerator = scale_sample + 0x1000;
    if (scale_numerator < 0) {
        scale_numerator = scale_sample + 0x101F;
    }
    scale = scale_numerator >> 5;
    position->velocity_x.v = rsin(direction_angle) * rsin(tilt_angle) / ONE;

    direction_term = rcos(direction_angle);
    product = direction_term * rsin(tilt_angle);
    position->velocity_y.v = (product / ONE);

    position->velocity_z.v = rcos(tilt_angle);
    position->velocity_x.v *= scale;
    position->velocity_y.v *= scale;
    position->velocity_z.v *= scale;

    obj->deceleration_x = position->velocity_x.v / 23;
    obj->deceleration_y = position->velocity_y.v / 23;
    obj->deceleration_z = position->velocity_z.v / 23;
    obj->ticks_left = 0x18;
    obj->callback = advance_motion_and_reset_appearance;

    add_motion_deltas_to_position(position);
    add_motion_deltas_to_position(position);
}

/* Updates the transform until the countdown expires, then resets appearance and advances state. */
void advance_motion_and_reset_appearance(RandomizedEffectMotionBody *effect, ObjectPosition *transform, SpriteFrameState *sprite) {
    effect->ticks_left--;
    if (effect->ticks_left < 0) {
        transform->velocity_x.v = 0;
        transform->velocity_y.v = 0;
        transform->velocity_z.v = 0;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect->callback = decrease_primitive_brightness_and_mark_cleanup;
        transform->velocity_x.v = 0;
        transform->velocity_y.v = 0;
        transform->velocity_z.v =
            ((((u16) scale_random_by_limit(0x1000)) << 1) + 0x2000) << 4;
        return;
    }
    transform->velocity_x.v = (transform->velocity_x.v - effect->deceleration_x);
    transform->velocity_y.v = (transform->velocity_y.v - effect->deceleration_y);
    transform->velocity_z.v = (transform->velocity_z.v - effect->deceleration_z);
    add_motion_deltas_to_position(transform);
    if (randomized_effect_animation_lists[effect->variant] != 0) {
        advance_sprite_animation_and_textures(sprite);
    }
}
