#include "engine/graphics/sprite_animation.h"
#include "engine/node/registration.h"
/* Copied-motion sprite creation with random rotation and timed grayscale growth. */
#include "dungeon/effect/transform.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/motion/advance_arc_motion_and_rotation.h"

/* Creates one of the storm wall spell's half-size arc sprites with a random turn, moving like the spell. Returns NULL
 * if none is free. */
ObjectNodeHeader *create_wall_of_storm_arc_sprite(TransformSpellState *owner, ObjectPosition *origin, s16 duration) {
    s32 random_or_height;
    s32 rounded_random;
    ObjectNodeHeader *object;
    TransformArcSpriteBody *state;
    SpriteFrameState *display;
    ObjectPosition *input_copy;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        state = NODE_BODY(object);
        object->update_callback = advance_arcing_effect_motion;
        state->owner = owner;
        state->elapsed = 0;
        state->duration = duration;
        display = object->sprite;
        display->color.c.r = display->color.c.g = display->color.c.b = COLOR_NEUTRAL_LEVEL;
        display->source = wall_of_storm_arc_sprite_source;
        display->clut = CLUT_ID(32, 504);
        display->flags |= SPRITE_OWN_CLUT;
        rounded_random = rand();
        random_or_height = rounded_random;
        display->angle_z = random_or_height % 4096;
        display->scale_x = display->scale_y = ONE / 2;
        register_node(object, project_sprite_chain);
        input_copy = object->position;
        *input_copy = *origin;
        random_or_height = input_copy->z.v;
        state->base_z = random_or_height;
        return object;
    }
    return 0;
}

/* Advances sprite animation and three timed stages of grayscale brightening and horizontal or vertical
   growth. */
void update_brightening_growth_effect(TransformGrowthSpriteBody *growth, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    s16 word_or_frame;
    s32 next_high_word;

    growth->owner->active++;
    growth->stage_ticks++;
    advance_sprite_animation_and_textures(sprite);

    switch (growth->stage) {
    case 0:
    {
        u8 channel_value;
        u16 low_word;

        word_or_frame = sprite->scale_y;
        channel_value = ++sprite->color.c.b;
        sprite->color.c.r = sprite->color.c.g = channel_value;
        low_word = sprite->scale_x;
        word_or_frame += 0x10;
        sprite->scale_y = word_or_frame;
        low_word += 0x100;
        sprite->scale_x = low_word;
        if (growth->stage_ticks < growth->stage_length) {
            return;
        }
        growth->stage_ticks = 0;
        growth->stage++;
        return;
    }
    case 1:
    {
        u8 channel_value;
        u16 low_word;

        low_word = sprite->scale_x;
        low_word += 0x80;
        channel_value = ++sprite->color.c.b;
        sprite->color.c.r = sprite->color.c.g = channel_value;
        sprite->scale_x = low_word;
        next_high_word = growth->stage_ticks << 8;
        sprite->scale_y = next_high_word;
        if (growth->stage_ticks < growth->stage_length) {
            return;
        }
        growth->stage_ticks = 0;
        growth->stage++;
        return;
    }
    case 2:
    {
        u8 channel_value;

        channel_value = sprite->color.c.b + 6;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = channel_value;
        word_or_frame = growth->stage_ticks;

        next_high_word = (word_or_frame + 0x10) << 8;
        sprite->scale_y = next_high_word;
        if (growth->stage_ticks < growth->stage_length) {
            return;
        }
        growth->stage_ticks = 0;
        growth->stage++;
        return;
    }
    case 3:
        advance_sprite_animation_and_textures(sprite);
        return;
    default:
        return;
    }
}

/* Creates an initially black, zero-scale sprite with copied motion and a random starting animation frame. */
ObjectNodeHeader *create_growing_wall_sprite(TransformSpellState *owner, ObjectPosition *transform)
{
    SpriteFrameState *sprite;
    ObjectNodeHeader *return_value;
    TransformGrowthSpriteBody *state;
    ObjectPosition *object_transform;

    return_value = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (return_value != 0) {
        state = NODE_BODY(return_value);
        return_value->update_callback = &update_brightening_growth_effect;
        state->owner = owner;
        state->stage = 0;
        state->stage_ticks = 0;
        state->stage_length = 0x10;
        sprite = return_value->sprite;
        sprite->clut = CLUT_ID(32, 504);
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        sprite->scale_y = 0;
        sprite->scale_x = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, &wall_of_storm_sprite_sources, rand() % 16);
        register_node(return_value, transform_effect_tag);
        object_transform = return_value->position;
        *object_transform = *transform;
        return return_value;
    }
    return 0;
}
