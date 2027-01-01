/* Break a town object into flying parts and try to put the first queued item in its place. */
#include "shared/entity.h"
#include "sdk/libc.h"
#include "shared/object_node.h"
#include "town/event/state/object_breakage_and_debris.h"
#include "shared/object_flags.h"
#include "town/person/position.h"
#include "town/player.h"
#include "town/event/state.h"
#include "town/player/position.h"
#include "town/scene/object.h"
#include "town/shop.h"
#include "engine/node.h"

/* Break the object into parts and mark it for removal. Try to spawn the first queued item there unless the queue is
 * empty or the item is a familiar. */
void break_object_into_queued_item(TownObjectRecord *object, s32 unused, ObjectPosition *position) {
    SD_Call(AUDIO_TOWN_BREAK_OBJECT);
    spawn_randomized_effect_parts(object, position);
    unlink_scene_list_node(&object->collider.head);
    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
    spawn_queued_item_object(position);
}

/* Unlink the object from the scene and from drawing, and mark it for removal. */
void unlink_and_remove_scene_object(TownObjectRecord *object, struct MovingCollider *unused_owner,
                                    ObjectPosition *unused_position, struct SpriteFrameState *unused_dispatch_param) {
    unlink_scene_list_node(&object->collider.head);
    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
}

/* Creates a sprite object with the given update and state routines and optional parent and position; returns its
 * node, or NULL. */
ObjectNodeHeader *create_town_effect_object(ObjectNodeHeader *parent, ObjectPosition *position,
                                            void (*update_callback)(), TownStateHandler state_callback) {
    TownObjectRecord *body;
    ObjectPosition *object_position;
    SpriteFrameState *render;
    ObjectNodeHeader *object;

    if (parent != NULL) {
        object = alloc_list_node(NODE_WITH_ANIMATION | NODE_SPRITE_4, &parent->next);
        body = NODE_BODY(object);
    } else {
        object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_SPRITE_4);
        body = NODE_BODY(object);
    }
    if (object == NULL) {
        return NULL;
    }
    object_position = object->position;
    render = object->sprite;
    object->update_callback = update_callback;
    body->state_callback = state_callback;
    if (parent != NULL) {
        body->parent = NODE_BODY(parent);
    }
    if (position != NULL) {
        object_position->x.v = position->x.v;
        object_position->y.v = position->y.v;
        object_position->z.v = position->z.v;
    }
    render->scale_x = render->scale_y = ONE;
    render->color.word = COLOR_NEUTRAL;
    return object;
}

/* Runs the object's state callback with its position and sprite. */
void run_object_secondary_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->state_callback(object, position, sprite);
}

/* Draw the object's sprite and start a 30-tick countdown, during which update_timed_object_to_height_limit moves it. */
void init_timed_fade_object(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    sprite->frame_entry = NULL;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    register_node(NODE_HEADER(object), project_sprite_chain);
    object->timer = 30;
    object->state_callback = update_timed_object_to_height_limit;
}

/* Updates a timed object, expiring it or stopping its motion at the height limit. */
void update_timed_object_to_height_limit(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 height_limit;

    object->timer--;
    if (object->timer < 0) {
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    add_vertical_gravity(position);
    add_motion_deltas_to_position(position);
    height_limit = query_ground_height(position);
    if (position->z.w.i > height_limit) {
        position->z.w.i = height_limit;
        position->velocity_x.v = 0;
        position->velocity_y.v = 0;
        position->velocity_z.v = 0;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        object->state_callback = fade_object_primitive;
    }
}

/* Dims the primitive by six per tick, then unlinks and marks the object for removal at zero brightness. */
void fade_object_primitive(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 brightness;

    brightness = sprite->color.c.b - 6;
    if (brightness < 0) {
        brightness = 0;
    }
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    if (brightness != 0) {
        return;
    }
    unlink_node_if_registered(object);
    NODE_MARK_REMOVE(object);
}

/* Spawns up to six parts with source-selected data and randomized motion. */
void spawn_randomized_effect_parts(TownObjectRecord *source_data, ObjectPosition *origin) {
    s8 part_indices[6] = { 0, 1, 2, 2, 2, 2 };
    s32 velocity_bias;
    EffectPartCallbacks *part_params;
    s32 part_index;
    ObjectPosition *part_position;
    TownObjectRecord *part_data;
    ObjectNodeHeader *part_object;
    s32 random_z;
    ObjectPosition *motion;

    part_index = 0;
    velocity_bias = -0x40000;
    part_params = randomized_effect_part_callbacks;
    while (part_index < 6) {
        part_object = create_town_effect_object(NODE_HEADER(source_data), origin, part_params->update_callback,
                                                part_params->state_callback);
        if (part_object == NULL) {
            break;
        }
        part_position = part_object->position;
        part_data = NODE_BODY(part_object);
        part_object->sprite->source =
            source_data->descriptor->entries[part_indices[part_index]];
        part_data->slot = part_index;
        part_position->velocity_x.v = ((rand() * 0x10) + velocity_bias);
        part_position->velocity_y.v = ((rand() * 0x10) + velocity_bias);
        random_z = rand();
        motion = part_position;
        part_params += 1;
        motion->velocity_z.v = -0x100000 - (random_z * 0x10);
        motion->x.v += motion->velocity_x.v * 8;
        motion->y.v += motion->velocity_y.v * 8;
        run_object_secondary_callback(part_data, motion, part_object->sprite);
        part_index += 1;
    }
}
