#include "engine/graphics/sprite_animation.h"
#include "engine/node/registration.h"
/* Copied-motion sprite creation with random rotation and timed grayscale growth. */
#include "dungeon/effect/transform.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/motion/advance_arc_motion_and_rotation.h"
#include "shared/direction.h"

enum {
    TRANSFORM_GROW_WIDEN = 0,
    TRANSFORM_GROW_STRETCH = 1,
    TRANSFORM_GROW_BRIGHTEN = 2,
    TRANSFORM_GROW_ANIMATE = 3
};

/* Creates one of the storm wall spell's half-size arc sprites with a random turn, moving like the spell. Returns NULL
 * if none is free. */
ObjectNodeHeader *create_wall_of_storm_arc_sprite(TransformSpellState *owner, ObjectPosition *origin, s16 duration) {
    s32 random_or_height;
    s32 roll;
    ObjectNodeHeader *object;
    TransformArcSpriteBody *arc;
    SpriteFrameState *display;
    ObjectPosition *input_copy;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        arc = NODE_BODY(object);
        object->update_callback = advance_arcing_effect_motion;
        arc->owner = owner;
        arc->elapsed = 0;
        arc->duration = duration;
        display = object->sprite;
        display->color.c.r = display->color.c.g = display->color.c.b = COLOR_NEUTRAL_LEVEL;
        display->source = wall_of_storm_arc_sprite_source;
        display->clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
        display->flags |= SPRITE_OWN_CLUT;
        roll = rand();
        random_or_height = roll;
        display->angle_z = random_or_height % ANGLE_FULL_TURN;
        display->scale_x = display->scale_y = ONE / 2;
        register_node(object, project_sprite_chain);
        input_copy = object->position;
        *input_copy = *origin;
        random_or_height = input_copy->z.v;
        arc->base_z = random_or_height;
        return object;
    }
    return 0;
}

/* Advances sprite animation and three timed stages of grayscale brightening and horizontal or vertical
   growth. */
void update_brightening_growth_effect(TransformGrowthSpriteBody *growth, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    s16 scale_or_tick;
    s32 next_scale_y;

    growth->owner->active++;
    growth->stage_ticks++;
    advance_sprite_animation_and_textures(sprite);

    switch (growth->stage) {
    case TRANSFORM_GROW_WIDEN:
    {
        u8 channel_value;
        u16 scale_x;

        scale_or_tick = sprite->scale_y;
        channel_value = ++sprite->color.c.b;
        sprite->color.c.r = sprite->color.c.g = channel_value;
        scale_x = sprite->scale_x;
        scale_or_tick += 0x10;
        sprite->scale_y = scale_or_tick;
        scale_x += 0x100;
        sprite->scale_x = scale_x;
        if (growth->stage_ticks < growth->stage_length) {
            return;
        }
        growth->stage_ticks = 0;
        growth->stage++;
        return;
    }
    case TRANSFORM_GROW_STRETCH:
    {
        u8 channel_value;
        u16 scale_x;

        scale_x = sprite->scale_x;
        scale_x += 0x80;
        channel_value = ++sprite->color.c.b;
        sprite->color.c.r = sprite->color.c.g = channel_value;
        sprite->scale_x = scale_x;
        next_scale_y = growth->stage_ticks << 8;
        sprite->scale_y = next_scale_y;
        if (growth->stage_ticks < growth->stage_length) {
            return;
        }
        growth->stage_ticks = 0;
        growth->stage++;
        return;
    }
    case TRANSFORM_GROW_BRIGHTEN:
    {
        u8 channel_value;

        channel_value = sprite->color.c.b + 6;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = channel_value;
        scale_or_tick = growth->stage_ticks;

        next_scale_y = (scale_or_tick + 0x10) << 8;
        sprite->scale_y = next_scale_y;
        if (growth->stage_ticks < growth->stage_length) {
            return;
        }
        growth->stage_ticks = 0;
        growth->stage++;
        return;
    }
    case TRANSFORM_GROW_ANIMATE:
        advance_sprite_animation_and_textures(sprite);
        return;
    default:
        return;
    }
}

/* The initial frame index is chosen from wall_of_storm_sprite_sources. */
enum WallOfStormFrameCount {
    WALL_OF_STORM_START_FRAMES = 16, /* Choose a random starting frame for the growing wall sprite */
};

/* Creates an initially black, zero-scale sprite with copied motion and a random starting animation frame. */
ObjectNodeHeader *create_growing_wall_sprite(TransformSpellState *owner, ObjectPosition *transform)
{
    SpriteFrameState *sprite;
    ObjectNodeHeader *return_value;
    TransformGrowthSpriteBody *growth;
    ObjectPosition *object_transform;

    return_value = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (return_value != 0) {
        growth = NODE_BODY(return_value);
        return_value->update_callback = &update_brightening_growth_effect;
        growth->owner = owner;
        growth->stage = TRANSFORM_GROW_WIDEN;
        growth->stage_ticks = 0;
        growth->stage_length = 0x10;
        sprite = return_value->sprite;
        sprite->clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        sprite->scale_y = 0;
        sprite->scale_x = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, &wall_of_storm_sprite_sources, rand() % WALL_OF_STORM_START_FRAMES);
        register_node(return_value, transform_effect_tag);
        object_transform = return_value->position;
        *object_transform = *transform;
        return return_value;
    }
    return 0;
}
