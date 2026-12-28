/* variant render object. */
#include "town/person/variant_render_object_g00684.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/person/position.h"
#include "town/person.h"
#include "town/scene.h"
#include "town/event/state.h"
#include "town/person/object.h"
#include "shared/sprite_part_command.h"

/* Creates an object, initializes its render data, and invokes its callback. */
void *create_and_invoke_render_object(TownObjectRecord *owner, s32 resource_index) {
    ObjectPosition *position;
    SpriteFrameState *render_data;
    TownObjectRecord *state;
    ObjectNodeHeader *object;

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    state = NODE_BODY(object);
    position = object->position;
    render_data = object->sprite;
    state->parent = owner;
    object->update_callback = update_entity_relative_position;
    render_data->scale_x = render_data->scale_y = ONE;
    render_data->color.word = COLOR_NEUTRAL;
    state->slot = resource_index;
    render_data->source = variant_object_sprite_sources[resource_index];
    register_node(object, project_sprite_chain);
    object->update_callback(state, position, render_data);
    return object;
}

/* Keep a child object placed from its parent's heading and sprite offset; remove it once the parent leaves its
 * default animations. */
void update_entity_relative_position(TownObjectRecord *entity, ObjectPosition *out_pos) {
    SpritePartCommand *source_part;
    TownObjectRecord *owner;
    ObjectPosition *base_pos;
    SpriteFrameState *height_info;
    ObjectNodeHeader *state_header;

    owner = entity->parent;
    state_header = NODE_HEADER(owner);
    base_pos = state_header->position;
    height_info = state_header->sprite;
    if (is_default_object_data(owner) == 0) {
        unlink_node_if_registered(entity);
        clear_object_slot_and_mark_removed(entity);
        return;
    }
    out_pos->x.v = base_pos->x.v + (rsin(entity->parent->heading) * 0x140);
    out_pos->y.v = base_pos->y.v + (rcos(entity->parent->heading) * 0x140);
    source_part = height_info->source;
    out_pos->z.v = base_pos->z.v + (source_part->offset_y << 0x11) + 0x100000;
}

/* Invoke the object handler with the object and forwarded arguments. */
void invoke_object_handler(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    void (*handler)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    handler = object->state_callback;
    handler(object, object, position, sprite);
}

/* Sets up a variant object: slot and sprite from its variant, a flat collision box and invoke_object_handler as its
 * update. */
void init_variant_sprite_and_collider(TownObjectRecord *record_data, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 table_index;

    table_index = record_data->variant;
    record_data->slot = table_index;
    sprite->source = variant_object_sprite_sources[table_index];
    init_scene_node_mode_3(&record_data->collider.head, position, &flat_object_bounds);
    initialize_optional_object_state(record_data, position, sprite, 0);
    NODE_HEADER(record_data)->update_callback = &invoke_object_handler;
}

/* Allocate and initialize an object with the given coordinates and variant. */
void allocate_variant_object(s32 variant, s32 x, s32 y) {
    SpriteFrameState *setup_arg;
    ObjectPosition *position;
    TownObjectRecord *state;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, 0, 0, 0);
    if (object != NULL) {
        position = object->position;
        setup_arg = object->sprite;
        state = NODE_BODY(object);
        position->x.v = x << 0x10;
        position->y.v = y << 0x10;
        position->z.v = WORLD_UNITS(-0x100);
        position->z.w.i = query_ground_height(position);
        state->variant = variant;
        init_variant_sprite_and_collider(state, position, setup_arg);
    }
}
