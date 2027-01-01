/* Person object lifecycle. */
#include "town/person/person_object_lifecycle.h"
#include "shared/object_node.h"
#include "town/person.h"
#include "town/scene/object.h"
#include "engine/node.h"
#include "town/system.h"
#include "town/scene.h"
#include "town/person/object.h"

/* Clear the person's slot and remove them if the spawn flag rules them out or the view check puts them offscreen.
 * The view check lets people running call_object_callback keep updating offscreen. */
void update_object_position_or_cleanup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 check_result;
    TownSpawnEntry *spawn_entry;

    check_result = classify_object_by_spawn_flags_and_window(object, position);
    if (check_result != TOWN_BOUNDS_KEEP) {
        if ((check_result != TOWN_BOUNDS_OUT_OF_VIEW) || (object->state_callback != &call_object_callback)) {
            unlink_scene_list_node(&object->collider.head);
            spawn_entry = object->spawn_entry;
            if (spawn_entry != NULL) {
                spawn_entry->active = 0;
            }
            unlink_node_if_registered(object);
            clear_object_slot_and_mark_removed(object);
            return;
        }
        update_person_state_and_facing_sprite(object, position, sprite);
        return;
    }
    update_person_state_and_facing_sprite(object, position, sprite);
}

/* Updates a person: picks its collision bounds, runs its state, then sets the animation and mirroring that match its
 * heading. */
void update_person_state_and_facing_sprite(TownObjectRecord *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 table_index;
    u8 bounds_index;

    u32 sprite_flags;

    bounds_index = obj->bounds_index;
    if (bounds_index == TOWN_BOUNDS_STANDARD) {
        obj->collider.head.bounds = &person_default_collision_bounds;
    } else if (bounds_index == TOWN_BOUNDS_CHERRL) {
        obj->collider.head.bounds = &person_index_one_collision_bounds;
    } else {
        obj->collider.head.bounds = &person_fallback_collision_bounds;
    }

    obj->state_callback(obj, position, sprite);
    if (!(NODE_HEADER(obj)->flags & NODE_REMOVE)) {
        table_index = quantize_heading_to_sector(obj->heading, obj->direction_count);
        if (obj->direction_index != table_index) {
            clear_animation_hold_and_select_sprite_frame(obj, sprite, obj->direction_animations[table_index],
                                                         sprite->frame_index);
            obj->direction_index = table_index;
        }
        if (!(obj->flip_inverted & 1)) {
            if (check_heading_needs_sprite_flip(obj->heading, obj->direction_count) == 0) {
                sprite_flags = (u16)(sprite->flags & ~SPRITE_FLIP_X);
            } else {
                sprite_flags = sprite->flags | SPRITE_FLIP_X;
            }
        } else if (check_heading_needs_sprite_flip(obj->heading, obj->direction_count) != 0) {
            sprite_flags = sprite->flags;
            sprite_flags &= ~SPRITE_FLIP_X;
        } else {
            sprite_flags = sprite->flags | SPRITE_FLIP_X;
        }
        sprite->flags = sprite_flags;
        advance_sprite_unless_held(obj, sprite, 0, 0);
    }
}

/* Enable the collider if the person is registered. State 0 restores the original heading and path setup, state 1
 * starts a random wait and higher states use the handler table starting at index 0. */
void dispatch_object_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 state;

    if (is_node_registered(object) != 0) {
        object->collider.head.active = 1;
    }
    state = object->state_index;
    if (state == 0) {
        object->heading = object->origin_heading;
        reload_actor_animation_and_setup_path(object, position, sprite);
        return;
    }
    if (state == 1) {
        start_random_wait_before_moving(object, position, sprite);
        return;
    }
    object->state_handlers[(u8)object->state_index - 2](object, position, sprite);
}

/* Initialize the object and its animation, then dispatch its current state. */
void init_person_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    register_node_if_unregistered(object, project_sprite_chain);
    object->roam_range_x = 64;
    object->roam_range_y = 64;
    clear_animation_hold_and_select_sprite_frame(object, sprite, **object->animation_tables.lists, 0);
    init_scene_node_mode_1(&object->collider.head, position, &person_default_collision_bounds);
    dispatch_object_state(object, position, sprite);
}
