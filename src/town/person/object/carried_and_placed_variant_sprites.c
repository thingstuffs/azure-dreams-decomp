/* variant render object. */
#include "town/person/object/carried_and_placed_variant_sprites.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/person/position.h"
#include "town/person.h"
#include "town/scene.h"
#include "town/event/state.h"
#include "town/person/object.h"
#include "shared/sprite_part_command.h"

/* Create a child with the indexed sprite and register it for drawing. If the owner's first animation list is the
 * default, position the child immediately relative to the owner. Otherwise mark it for removal. */
void *create_and_invoke_render_object(TownObjectRecord *owner, s32 resource_index) {
    ObjectPosition *position;
    SpriteFrameState *render_data;
    TownObjectRecord *child_body;
    ObjectNodeHeader *object;

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    child_body = NODE_BODY(object);
    position = object->position;
    render_data = object->sprite;
    child_body->parent = owner;
    object->update_callback = update_entity_relative_position;
    render_data->scale_x = render_data->scale_y = ONE;
    render_data->color.word = COLOR_NEUTRAL;
    child_body->slot = resource_index;
    render_data->source = variant_object_sprite_sources[resource_index];
    register_node(object, project_sprite_chain);
    object->update_callback(child_body, position, render_data);
    return object;
}

/* Keep a child object placed from its parent's heading and sprite offset; remove it once the parent leaves its
 * default animations. */
void update_entity_relative_position(TownObjectRecord *entity, ObjectPosition *out_pos, SpriteFrameState *unused_sprite) {
    SpritePartCommand *source_part;
    TownObjectRecord *owner;
    ObjectPosition *base_pos;
    SpriteFrameState *owner_sprite;
    ObjectNodeHeader *state_header;

    owner = entity->parent;
    state_header = NODE_HEADER(owner);
    base_pos = state_header->position;
    owner_sprite = state_header->sprite;
    if (is_default_object_data(owner) == 0) {
        unlink_node_if_registered(entity);
        clear_object_slot_and_mark_removed(entity);
        return;
    }
    out_pos->x.v = base_pos->x.v + (rsin(entity->parent->heading) * 0x140);
    out_pos->y.v = base_pos->y.v + (rcos(entity->parent->heading) * 0x140);
    source_part = owner_sprite->source;
    out_pos->z.v = base_pos->z.v + (source_part->offset_y << 0x11) + 0x100000;
}

/* Call state_callback with the object twice, then the position and sprite. */
void invoke_object_handler(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    void (*handler)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    handler = object->state_callback;
    handler(object, object, position, sprite);
}

/* Sets up a variant object: slot and sprite from its variant, a flat collision box and invoke_object_handler as its
 * update. */
void init_variant_sprite_and_collider(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 table_index;

    table_index = object->variant;
    object->slot = table_index;
    sprite->source = variant_object_sprite_sources[table_index];
    init_scene_node_mode_3(&object->collider.head, position, &flat_object_bounds);
    initialize_optional_object_state(object, position, sprite, 0);
    NODE_HEADER(object)->update_callback = &invoke_object_handler;
}

/* Allocate and initialize an object with the given coordinates and variant. */
void allocate_variant_object(s32 variant, s32 x, s32 y) {
    SpriteFrameState *sprite;
    ObjectPosition *position;
    TownObjectRecord *body;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, 0, 0, 0);
    if (object != NULL) {
        position = object->position;
        sprite = object->sprite;
        body = NODE_BODY(object);
        position->x.v = x << 0x10;
        position->y.v = y << 0x10;
        position->z.v = WORLD_UNITS(-0x100);
        position->z.w.i = query_ground_height(position);
        body->variant = variant;
        init_variant_sprite_and_collider(body, position, sprite);
    }
}
