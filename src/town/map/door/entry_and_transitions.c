/* Handles door collision, opening and closing, entrance interactions, and map changes. */
#include "script_symbols.h"
#include "town/player/record.h"
#include "shared/object_flags.h"
#include "town/map/door/entry_and_transitions.h"
#include "town/scene/collision.h"
#include "town/menu/animation.h"
#include "town.h"
#include "town/map.h"
#include "engine/script.h"
#include "shared/action_log_codes.h"
#include "shared/disc_layout.h"
#include "town/person.h"
#include "town/player/input.h"
#include "town/scene/motion.h"
#include "shared/direction.h"

/* Test the object status, reversing the result with TOWN_SPAWN_DOOR_REVERSED. */
s32 check_door_status_inverted(TownObjectRecord *door) {
    if ((door->spawn_entry->flags & TOWN_SPAWN_DOOR_REVERSED) != 0) {
        return door->item_slot == 0;
    }
    return door->item_slot != 0;
}

/* A door starts with work_90 display parts left to create. */
#define DOOR_LEAF_COUNT 2 /* Create mirrored door meshes on opposite sides of the origin */

/* Initialize the record and select its handler according to its state_index. */
void init_door_variant(TownObjectRecord *record_data, ObjectPosition *position,
                       struct SpriteFrameState *unused_sprite) {
    u32 state_index;

    state_index = ((u8)(record_data->state_index));
    NODE_HEADER(record_data)->update_callback = update_door_object;
    if (state_index == 1) {
        record_data->work_90 = DOOR_LEAF_COUNT;
        record_data->origin_heading = 0;
        record_data->state_callback = create_door_transition_objects;
    } else if (state_index == 0) {
        record_data->state_callback = check_door_entry_and_change_map;
    } else {
        record_data->origin_heading = 0;
        record_data->state_callback = create_door_shared_object;
    }
    record_data->collider.head.position = position;
    record_data->collider.head.bounds = &town_door_collision_bounds;
    record_data->phase = 0;
}

/* If the bounds check fails, deactivate the door's spawn entry, unlink the door and mark it for removal; else run its
 * state handler. */
void update_door_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;
    s32 check_result;
    void (*callback)(void *, void *, ObjectPosition *, SpriteFrameState *);

    check_result = classify_object_by_spawn_flags_and_window(object, position);

    if (check_result != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    } else {
        callback = object->state_callback;
        callback(object, object, position, sprite);
    }
}

/* Creates the door's display object, then starts checking for the player to enter. */
void create_door_shared_object(TownObjectRecord *object, TownObjectRecord *unused_context, ObjectPosition *origin,
                               SpriteFrameState *unused_sprite) {
    TownSpawnEntry *spawn_entry = object->spawn_entry;
    u8 part_index = object->state_index;

    if (create_default_display_object(object, spawn_entry, origin, part_index) != NULL) {
        object->state_callback = &check_door_entry_and_open;
    }
}

/* Check whether the player may enter the door and, if so, start opening it and send the player walking to the door's
 * position. */
void check_door_entry_and_open(TownObjectRecord *entity, TownObjectRecord *collision_body, ObjectPosition *position) {
    if (entity->phase == 0) {
        if (check_door_status_inverted(entity) != 0) {
            return;
        }
    } else if (check_door_status_inverted(entity) == 0) {
        return;
    }
    if (can_player_use_door(entity, collision_body) != 0) {
        entity->state_callback = open_door_to_target;
        start_player_walk_to_offset_point(entity->heading, position->x.w.i, position->y.w.i);
    }
}

// Turns the door further open; at a quarter turn, changes to the door's map.
void open_door_to_target(TownObjectRecord *object, TownObjectRecord *collision_body) {
    object->origin_heading += 0x40;
    if ((s16)object->origin_heading >= ANGLE_QUARTER_TURN) {
        object->origin_heading = ANGLE_QUARTER_TURN;
        change_door_map(object, collision_body->creation_argument);
        object->state_callback = &noop_door_state;
    }
}

/* Returns without performing any work. */
void noop_door_state(void) {
}

/* Increase the door opening angle and switch handlers when fully open. */
void update_door_open_angle(TownObjectRecord *door) {
    door->origin_heading += 0x40;
    if ((s16)door->origin_heading >= ANGLE_QUARTER_TURN) {
        door->origin_heading = ANGLE_QUARTER_TURN;
        door->state_callback = &tick_door_open_countdown;
    }
}

/* Decrement the countdown and switch to update_door_close_angle when it expires. */
void tick_door_open_countdown(TownObjectRecord *object) {
    object->timer--;
    if (object->timer <= 0) {
        object->state_callback = &update_door_close_angle;
    }
}

/* Decrease the door opening angle and switch handlers when closed. */
void update_door_close_angle(TownObjectRecord *door) {
    door->origin_heading -= 0x40;
    if ((s16)door->origin_heading <= 0) {
        door->origin_heading = 0;
        door->state_callback = &check_door_entry_and_open;
    }
}

/* Finds the active door object that was created with the given map change record or table. Suspended nodes and nodes with flag 0x400 are passed over. */
struct ObjectNodeHeader *find_door_keyed_node(struct InputRecord *map_change) {
    ObjectNodeHeader *node;
    ObjectNodeHeader *next_node;
    TownObjectRecord *node_data;
    ObjectNodeHeader *result;

    node = active_node_list_head;
    if (node != NULL) {
        do {
            next_node = node->next;
            if ((s32)node->update_callback < 0) {
                if (!(node->flags & NODE_SKIP_CALLBACK)) {
                    node_data = NODE_BODY(node);
                    if ((node->update_callback == update_door_object) &&
                        (node_data->creation_argument.map_change == map_change)) {
                        result = node;
                        return result;
                    }
                }
            }
            node = next_node;
        } while (node != NULL);
    }
    result = NULL;
    return result;
}

/* door_open_demo_set_sub: Open the door; the value is the number of updates it stays open before it closes. */
void door_open_demo_set_sub(struct InputRecord *map_change, s16 open_ticks) {
    ObjectNodeHeader *door_object;
    TownObjectRecord *door;

    door_object = find_door_keyed_node(map_change);
    door = NODE_BODY(door_object);
    if (door_object != NULL) {
        door->state_callback = &update_door_open_angle;
        door->timer = open_ticks;
    }
}

/* door_open_demo_set: Open the door for a demo and hold it open for 8 updates. */
void door_open_demo_set(struct InputRecord *map_change) {
    door_open_demo_set_sub(map_change, 8);
}

/* door_atari_on_off: Set the entry phase of the door with this ID; a nonzero phase reverses the door status that lets
 * the player enter. */
void door_atari_on_off(struct InputRecord *map_change, s16 entry_phase) {
    ObjectNodeHeader *door_object;
    TownObjectRecord *door;

    door_object = find_door_keyed_node(map_change);
    if (door_object != NULL) {
        door = NODE_BODY(door_object);
        door->phase = entry_phase;
    }
}

/* into_dn_door_demo_set: Start the transition effect of the dungeon entrance door, if the door is present. */
void into_dn_door_demo_set(void) {
    ObjectNodeHeader *door_object;
    TownObjectRecord *door;

    door_object = find_door_keyed_node(&dungeon_entrance_map_change);
    door = NODE_BODY(door_object);
    if (door_object != NULL) {
        door->work_90 = DOOR_CHILD_COUNT;
        door->state_callback = &start_door_transition_effect;
    }
}

/* Check whether the player may enter the door and, if so, change to the door's map and send the player walking to the
 * door's position. */
void check_door_entry_and_change_map(TownObjectRecord *actor, TownObjectRecord *collision_body,
                                     ObjectPosition *position) {
    if (actor->phase == 0) {
        if (check_door_status_inverted(actor) != 0) {
            return;
        }
    } else {
        if (check_door_status_inverted(actor) == 0) {
            return;
        }
    }
    if (can_player_use_door(actor, collision_body) == 0) {
        return;
    }
    change_door_map(actor, collision_body->creation_argument);
    actor->state_callback = &noop_door_state;
    start_timed_player_walk_to_xy(actor->heading, position->x.w.i, position->y.w.i);
}

/* Changes maps using direct map data or a selected table entry. */
void change_door_map(TownObjectRecord *door, union TownObjectArgument argument) {
    s32 map_index;

    if (door->variant == 0) {
        change_map(argument.map_change);
        return;
    }
    if (door->variant == 1) {
        map_index = get_monster_hut_size_index();
    } else {
        map_index = get_player_homerank();
    }
    change_map(argument.map_changes[map_index]);
}

/* Creates the door's display objects, keeping the number still to make; once all exist, hands over to
 * start_door_entry_or_wait. */
void create_door_transition_objects(TownObjectRecord *entity, TownObjectRecord *unused_context, ObjectPosition *origin,
                                    SpriteFrameState *unused_sprite) {
    s16 remaining_parts;

    remaining_parts = create_display_object_series(entity, entity->spawn_entry, origin, entity->work_90);
    entity->work_90 = remaining_parts;
    if (remaining_parts == 0) {
        entity->state_callback = &start_door_entry_or_wait;
    }
}

/* Once the player may enter: with fewer than six item slots used, starts the door transition; else runs a script
 * and waits for it to finish. */
void start_door_entry_or_wait(TownObjectRecord *door, TownObjectRecord *collision_body, ObjectPosition *position) {
    if (can_player_use_door(door, collision_body) != 0) {
        if (count_used_item_slots() < 6) {
            door->work_90 = DOOR_CHILD_COUNT;
            door->state_callback = &start_door_transition_effect;
            start_timed_player_walk_to_xy(door->heading, position->x.w.i, position->y.w.i);
            return;
        }
        door->state_callback = &resume_door_entry_when_script_idle;
        face_player_heading_and_run_script(door->heading);
    }
}

/* Set the object handler when is_runtime_script_or_map_change_pending returns zero. */
void resume_door_entry_when_script_idle(TownObjectRecord *object, TownObjectRecord *unused_context,
                                        ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        object->state_callback = &start_door_entry_or_wait;
    }
}

/* Creates the pieces of the door transition over several calls, then starts the spin, loads resource package 0 and
 * plays the door sound cue. */
void start_door_transition_effect(TownObjectRecord *door, TownObjectRecord *unused_context, ObjectPosition *position,
                                  SpriteFrameState *sprite) {
    s16 remaining_parts;

    remaining_parts = create_door_transition_parts(&door_transition_state, position, door->work_90);
    door->work_90 = remaining_parts;
    if (remaining_parts == 0) {
        noop_door_transition_hook(&door_transition_state, position, sprite);
        door->state_callback = update_door_transition_spin;
        load_indexed_resource_package(0);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_DOOR_FROM, TOWER_SOUND_DOOR_TO);
        SD_Call(AUDIO_PLAY_CD_CUE);
    }
}

/* Turn the door while its transition effect spins and shrinks; when that animation ends, start a countdown of 32
 * updates. */
void update_door_transition_spin(TownObjectRecord *door, TownObjectRecord *unused_context, ObjectPosition *position,
                                 SpriteFrameState *sprite) {
    step_door_transition_sprite(&door_transition_state, position, sprite);
    door->origin_heading += 0x10;
    if (animate_spinning_shrinking_object(&door_transition_state, position, sprite) != 0) {
        door->timer = 32;
        door->state_callback = &tick_door_countdown;
    }
}

/* Count down the door transition, then change to the door's map and run the dungeon entrance jobs. */
void tick_door_countdown(TownObjectRecord *object, TownObjectRecord *collision_body, ObjectPosition *position,
                         SpriteFrameState *sprite) {
    step_door_transition_sprite(&door_transition_state, position, sprite);
    object->timer--;
    if (object->timer <= 0) {
        change_door_map(object, collision_body->creation_argument);
        object->state_callback = &noop_door_state;
        into_dn_door_jobs();
    }
}

/* into_dn_door_jobs: Run dungeon entrance setup and reset entry flags. */
void into_dn_door_jobs(void) {
    clear_resident_bit_patterns();
    clear_resident_bitmap_bit(sn_mam_pan_give);
    apply_building_pending_updates();
    sync_resident_flag_pairs();
    current_dungeon_floor = 1;
    runtime_dispatch_state.entry_flags = 0;
    system_update_flags &= ~(LOG_DEMO_FLOOR | LOG_RESTORE | LOG_PLAYBACK);
}

/* Returns 1 if the player walks or runs against the door, facing within a quarter turn of its heading (without
 * wrap-around), else 0. */
s32 can_player_use_door(TownObjectRecord *object, TownObjectRecord *collision_body) {
    if (get_box_overlap_axis(&collision_body->collider.head, &town_actor_control.collider) != NULL) {
        TownPlayerRecord *player = &town_player_record;
        s32 player_facing = player->facing & ANGLE_MASK;
        s32 object_angle = object->heading & ANGLE_MASK;

        if (object_angle - player_facing >= -0x3FF && object_angle - player_facing <= 0x3FF) {
            if ((town_player_record.action_callback == dispatch_actor_input_actions) ||
                (town_player_record.action_callback == update_actor_input_and_interaction)) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}
