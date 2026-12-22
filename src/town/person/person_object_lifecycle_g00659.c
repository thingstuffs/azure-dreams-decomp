/* Person object lifecycle. */
#include "town/person/person_object_lifecycle_g00659.h"
#include "shared/object_node.h"
#include "town/person.h"
#include "town/scene/object.h"
#include "engine/node.h"
#include "town/system.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Update the object motion or clear its state and clean it up when the position check fails. */
void update_object_position_or_cleanup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 check_result;
    TownSpawnEntry *spawn_entry;

    check_result = classify_object_against_bounds(object, position);
    if (check_result != 0) {
        if ((check_result != 2) || (object->state_callback != &call_object_callback)) {
            unlink_scene_list_node(object);
            spawn_entry = object->spawn_entry;
            if (spawn_entry != 0) {
                spawn_entry->active = 0;
            }
            unlink_node_if_registered(object);
            clear_object_slot_and_mark_removed(object);
            return;
        }
        update_object_motion_and_flags(object, position, sprite);
        return;
    }
    update_object_motion_and_flags(object, position, sprite);
}

/* Selects state data, invokes the object callback, and updates motion data and flags. */
void update_object_motion_and_flags(TownObjectRecord *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    TargetObj *movement;
    s32 table_index;
    u8 state;

    u32 motion_flags;

    state = obj->bounds_index;
    if (state == 0) {
        obj->collider.head.bounds = &person_default_collision_bounds;
    } else if (state == 1) {
        obj->collider.head.bounds = &person_index_one_collision_bounds;
    } else {
        obj->collider.head.bounds = &person_fallback_collision_bounds;
    }

    obj->state_callback(obj, position, sprite);
    if (!(NODE_HEADER(obj)->flags & NODE_REMOVE)) {
        table_index = quantize_heading_to_sector(obj->heading, obj->direction_count);
        movement = (TargetObj *)obj;
        if (movement->facing_sector != table_index) {
            clear_object_status_and_dispatch_target(obj, sprite, obj->direction_animations[table_index], sprite->frame_index);
            movement->facing_sector = table_index;
        }
        if (!(obj->flip_inverted & 1)) {
            if (check_heading_past_half_sector(obj->heading, obj->direction_count) == 0) {
                motion_flags = (u16)(sprite->flags & ~SPRITE_FLIP_X);
            } else {
                motion_flags = sprite->flags | SPRITE_FLIP_X;
            }
        } else if (check_heading_past_half_sector(obj->heading, obj->direction_count) != 0) {
            motion_flags = sprite->flags;
            motion_flags &= ~SPRITE_FLIP_X;
        } else {
            motion_flags = sprite->flags | SPRITE_FLIP_X;
        }
        sprite->flags = motion_flags;
        advance_object_animation_when_idle(obj, sprite, 0, 0);
    }
}

/* Update the object's flag and dispatch its current state handler. */
void dispatch_object_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 state;

    if (is_node_registered(object) != 0) {
        object->collider.head.active = 1;
    }
    state = (u8)object->state_index;
    if (state == 0) {
        object->heading = object->origin_heading;
        install_stored_value_handler(object, position, sprite);
        return;
    }
    if (state == 1) {
        initialize_object_assigns_state_data(object, position, sprite);
        return;
    }
    object->state_handlers[(u8)object->state_index - 2](object, position, sprite);
}

/* Initialize the object and its animation, then dispatch its current state. */
void initialize_person_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *animation) {
    register_node_if_unregistered(object, project_sprite_chain);
    object->roam_range_x = 0x40;
    object->roam_range_y = 0x40;
    clear_object_status_and_dispatch_target(object, animation, **object->animation_tables.as_pps32, 0);
    init_scene_node_mode_1(&object->collider.head, position, &person_default_collision_bounds);
    dispatch_object_state(object, position, animation);
}
