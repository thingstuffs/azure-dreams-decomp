#include "shared/entity.h"
#include "sdk/libc.h"
/* Spawn and flag object parts.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_8009ED0C, CL:town/func_8009EEE8.
 */
#include "shared/object_node.h"
#include "town/event/state/spawn_and_flag_object_parts_g01128.h"
#include "shared/object_flags.h"
#include "town/person/position.h"
#include "town/player.h"
#include "town/event/state.h"
#include "town/player/position.h"
#include "town/scene/object.h"
#include "town/shop.h"
#include "engine/node.h"

/* Process an object action and set the object and global 0x8000 flags. */
void spawn_and_flag_object_parts(TownObjectRecord *object, s32 unused, ObjectPosition *position)
{
    SD_Call(0x600);
    spawn_randomized_effect_parts(object, (IntVector3 *)position);
    unlink_scene_list_node(object);
    unlink_node_if_registered(object);
    {
        u16 *flags = &NODE_HEADER(object)->flags;

        *flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
    spawn_queued_item_object(position);
}

/* Update the object and set the high bit in its header and the global flags. */
void unlink_and_remove_scene_object(TownObjectRecord *object, struct MovingCollider *unused_owner, ObjectPosition *unused_position, s32 unused_dispatch_param) {
    unlink_scene_list_node(object);
    unlink_node_if_registered(object);
    {
        u16 *flags = &NODE_HEADER(object)->flags;

        *flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a type 0x116 object with an optional parent and position, and initializes its rendering. */
ObjectNodeHeader *create_town_effect_object(ObjectNodeHeader *parent, IntVector3 *position, void *update_callback, void *state_callback) {
    TownObjectRecord *state;
    ObjectPosition *object_position;
    SpriteFrameState *render;
    ObjectNodeHeader *object;

    if (parent != 0) {
        object = allocate_list_node(0x116, &parent->next);
        state = NODE_BODY(object);
    } else {
        object = allocate_flagged_object_node(0x116);
        state = NODE_BODY(object);
    }
    if (object == NULL) {
        return NULL;
    }
    object_position = object->position;
    render = object->sprite;
    object->update_callback = update_callback;
    state->state_callback.as_pv = state_callback;
    if (parent != 0) {
        state->parent = NODE_BODY(parent);
    }
    if (position != NULL) {
        object_position->x.v = position->x;
        object_position->y.v = position->y;
        object_position->z.v = position->z;
    }
    render->scale_y = 0x1000;
    render->scale_x = 0x1000;
    render->color.word = 0x808080;
    return object;
}

/* Invoke the object's callback. */
void run_object_secondary_callback(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *context) {
    ((void (*)(TownObjectRecord *, ObjectPosition *, SpriteFrameState *))object->state_callback.as_pm)(object, motion, context);
}

/* Clear state, initialize the context resource, and set a 30-tick countdown and handler. */
void initialize_timed_fade_object(TownObjectRecord *object, ObjectPosition *unused, SpriteFrameState *sprite) {
    sprite->frame_entry = 0;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    register_node(NODE_HEADER(object), project_sprite_chain);
    object->timer = 30;
    object->state_callback.as_pv = D_8009C4E8;
}

/* Updates a timed object, expiring it or stopping its motion at the height limit. */
void update_timed_object_to_height_limit(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *appearance) {
    s16 height_limit;
    u16 timer;

    timer = object->timer - 1;
    object->timer = timer;
    if ((s16)(timer) < 0) {
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    add_vertical_gravity(motion);
    add_motion_deltas_to_position(motion);
    height_limit = query_lowered_transform_position(motion);
    if (motion->z.w.i > height_limit) {
        motion->z.w.i = height_limit;
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        appearance->color.c.b = 0x40;
        appearance->color.c.g = 0x40;
        appearance->color.c.r = 0x40;
        appearance->tpage_abr = 0x20;
        appearance->flags |= 0x1C;
        object->state_callback.as_pm = D_8009C5D8;
    }
}

/* Dims the primitive by six per tick, then unlinks and marks the object for removal at zero brightness. */
void fade_object_primitive(void *object, ObjectPosition *unusedContext, SpriteFrameState *primitive)
{
    s32 brightness;

    brightness = primitive->color.c.b - 6;
    if (brightness < 0) {
        brightness = 0;
    }
    primitive->color.c.b = brightness;
    primitive->color.c.g = brightness;
    primitive->color.c.r = brightness;
    if (brightness != 0) {
        return;
    }
    unlink_node_if_registered(object);
    NODE_HEADER(object)->flags |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/* Spawns up to six parts with source-selected data and randomized motion. */
void spawn_randomized_effect_parts(TownObjectRecord *source_data, IntVector3 *origin) {
    s8 part_indices[6];
    s32 velocity_bias;
    EffectPartCallbacks *part_params;
    s32 part_index;
    ObjectPosition *velocity;
    TownObjectRecord *part_data;
    ObjectNodeHeader *part_object;
    ObjectNodeHeader *source_node;
    s32 random_z;
    ObjectPosition *motion;

    memcpy(part_indices, randomized_effect_part_source_indices, 6);
    part_index = 0;
    velocity_bias = 0xFFFC0000;
    part_params = randomized_effect_part_callbacks;
    do {
        source_node = NODE_HEADER(source_data);
        part_object = create_town_effect_object(source_node, origin, part_params->update_callback,
            part_params->state_callback);
        if (part_object == NULL) {
            break;
        }
        velocity = part_object->position;
        part_data = NODE_BODY(part_object);
        part_object->sprite->source =
            source_data->descriptor->entries[part_indices[part_index]];
        part_data->slot = part_index;
        velocity->velocity_x.v = ((rand() * 0x10) + velocity_bias);
        velocity->velocity_y.v = ((rand() * 0x10) + velocity_bias);
        random_z = rand();
        motion = velocity;
        part_params += 1;
        motion->velocity_z.v = (0xFFF00000 - (random_z * 0x10));
        motion->x.v =
            (s32)(motion->x.v + (motion->velocity_x.v * 8));
        motion->y.v =
            (s32)(motion->y.v + (motion->velocity_y.v * 8));
        run_object_secondary_callback(part_data, motion, part_object->sprite);
        part_index += 1;
    } while (part_index < 6);
}
