/* Update position displacement dispatch active entity handler. */
#include "shared/dungeon_item_entries.h"
#include "town/shop/position/update_position_displacement_dispatch_active_entity_handler_g01131.h"
#include "town/player/record.h"
#include "town/scene/collision.h"
#include "town/shop/position.h"
#include "town/player/position.h"
#include "engine/node.h"
#include "engine/resource.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "shared/item_ids.h"
#include "town/menu.h"

/* Update position and displacement, then dispatch the active entity handler. */
void bob_entity_and_dispatch_handler(TownObjectRecord *entity, SceneCollider *selected, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 previous_pos;

    previous_pos = motion->z.v;
    motion->z.v = entity->tail.item.rest_height + (rsin(entity->timer) << 6) + (-0x40000);
    entity->timer += 0x40;
    motion->velocity_z.v = (motion->z.v - previous_pos);
    if (town_actor_control.collider.head.selected == selected) {
        if (scene_object_payload_alias.action_callback == update_entity_and_dispatch_timed_state) {
            start_slot_entity_move_toward_view(entity, town_actor_control.collider.head.selected, motion, sprite);
            return;
        }
        if (scene_object_payload_alias.action_callback == follow_linked_position_until_timeout) {
            unlink_entity_and_set_bob_handler(entity, town_actor_control.collider.head.selected, motion, sprite);
        }
    }
}

/*
 * Moves halfway toward the view reference with a 0x200000 Z offset, then resolves the item after
 * countdown expiry. On success updates slot/type flags and clears the linked signal; otherwise
 * restores saved X/Y and initializes the type-dependent motion state.
 */
void move_entity_toward_view_reference(TownObjectRecord *entity, MovingCollider *collider, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 result[5];
    TownSpawnEntry *spawn_entry;
    TownSpawnEntry *cleared_entry;
    u32 delta_y;
    s32 offset_z;
    u8 slot;

    motion->velocity_x.v = (view_reference_entity.x.v - motion->x.v) / 2;
    delta_y = view_reference_entity.y.v - motion->y.v;
    motion->velocity_y.v = ((s32)(delta_y + (delta_y >> 31)) >> 1);
    offset_z = motion->z.v + 0x200000;
    motion->velocity_z.v = (view_reference_entity.z.v - offset_z) / 2;
    add_motion_deltas_to_position(motion);
    entity->timer--;
    if (entity->timer <= 0) {
        slot = entity->item_slot;
        if (remove_object_if_item_found(entity, collider, motion, sprite, result) != 0) {
            if (entity->item.kind == ITEM_KIND_FAMILIAR) {
                GameState *game = GAME_STATE;
                s32 record_index = game->town_monster_entries[slot].flags & TOWN_MONSTER_RECORD_MASK;
                game->town_monsters[record_index].taken_from_hut = 1;
                spawn_entry = entity->spawn_entry;
                if (spawn_entry != NULL) {
                    spawn_entry->active = 0;
                }
                pulsing_item_sync_timer_flag[0] = 0;
                cleared_entry = spawn_entry;
            } else {
                *(s32 *)&GAME_STATE->town_monster_entries[slot] = 0;
                cleared_entry = entity->spawn_entry;
                if (cleared_entry != NULL) {
                    cleared_entry->active = 0;
                }
            }
            dispatch_paired_table_values();
            return;
        }
        motion->x.v = 0;
        motion->y.v = 0;
        motion->x.w.i = entity->origin_x;
        motion->y.w.i = entity->origin_y;
        start_entity_bob(entity, collider, motion, sprite);
    }
}

/*
 * Sets both state bytes, clears all motion deltas, sets Z to -0x200000, and installs bob_entity_and_dispatch_handler
 * with a random 12-bit phase. Selects variant 0x58 for type 0x12 or 0x59 otherwise.
 */
void start_entity_bob(TownObjectRecord *entity, MovingCollider *collider, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    s32 variant_id;
    collider->head.mode = 1;
    collider->head.active = 1;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = 0;
    entity->tail.item.rest_height = -0x200000;
    position->z.v = WORLD_UNITS(-32);
    entity->state_callback = bob_entity_and_dispatch_handler;
    entity->timer = scale_random_by_limit(0x1000);
    variant_id = ITEM_KIND_EGG;
    if (entity->item.kind != variant_id) {
        entity->slot = 0x59;
    }
    else {
        entity->slot = 0x58;
    }
}

/* Initialize the entity's action and copy its selected record for state 0x13. */
void start_slot_entity_move_toward_view(TownObjectRecord *entity, SceneCollider *action, ObjectPosition *unused_motion, SpriteFrameState *unused_sprite)
{
    u8 state;
    void *callback;

    action->mode = 4;
    callback = &move_entity_toward_view_reference;
    action->active = 0;
    state = entity->item.kind;
    entity->state_callback = callback;
    entity->timer = 8;

    if (state == ITEM_KIND_FAMILIAR) {
        TownSlotSnapshot *records = GAME_STATE->town_monsters;
        GameState *game = GAME_STATE;

        town_slot_snapshot = records[game->town_monster_entries[entity->item_slot].flags & TOWN_MONSTER_RECORD_MASK];
    }
}

/* get_target_itemp: Prepares the target item and returns its item data pointer, or zero. */
DungeonItemEntry *get_target_itemp(void) {
    TownObjectRecord *target_object = (TownObjectRecord *)town_actor_control.collider.head.selected;

    if (target_object != 0) {
        s32 item_type = 4;

        if (target_object->collider.head.mode == item_type) {
            return &target_object->item;
        }
        return 0;
    }
    return 0;
}

/*
 * Sets target Z from the saved origin plus a sine offset and advances phase by 0x40. For the
 * matching active event and approach_target_tile_until_timeout payload, processes input, allocates callbacks, plays sound
 * 0x513, and synchronizes town state.
 */
void bob_entity_and_wait_for_event(TownObjectRecord *object, SceneCollider *event, ObjectPosition *position, SpriteFrameState *sprite) {
    SceneCollider *active_event;

    position->z.v = object->tail.item.rest_height
        + (rsin(object->timer) << 7);
    object->timer += 0x40;
    active_event = town_actor_control.collider.head.selected;
    if ((active_event == event) && (scene_object_payload_alias.action_callback == approach_target_tile_until_timeout)) {
        spawn_randomized_motion_burst(position);
        create_animated_menu_ring(position);
        SD_Call(0x513);
        snapshot_entity_slot_and_start_jitter(object, active_event, position, sprite);
    }
}

/*
 * Jitters Z by -8 through 7 fixed-point units and pulses opposite X/Y scales around 0x1000 using a
 * countdown-driven sine wave. Restores both scales and initializes type-dependent motion when the
 * countdown expires.
 */
void jitter_and_pulse_entity_scale(TownObjectRecord *entity, MovingCollider *collider, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 scale_x_wave;
    s32 scale_y_wave;

    position->z.v = entity->tail.item.rest_height + (((scale_random_by_limit(0x10) & 0xFFFF) - 8) << 0x10);
    scale_x_wave = rsin(entity->timer * 0x199);
    sprite->scale_x = (scale_x_wave / 4) + 0x1000;
    scale_y_wave = rsin(entity->timer * 0x199);
    sprite->scale_y = ONE - (scale_y_wave / 4);
    entity->timer--;
    if (entity->timer <= 0) {
        sprite->scale_x = sprite->scale_y = ONE;
        start_entity_bob(entity, collider, position, sprite);
    }
}

/* Call unlink_node_if_registered and set the record handler. */
void unlink_entity_and_set_bob_handler(TownObjectRecord *object, SceneCollider *unused_entry, ObjectPosition *unused_motion, SpriteFrameState *unused_sprite) {
    unlink_node_if_registered(object);
    object->state_callback = &bob_entity_and_wait_for_event;
}

/*
 * Builds an 0x54-byte actor snapshot and packed entry for the selected town slot, synchronizes
 * type/index fields, and applies the mode-selected object state. Installs the jitter/pulse
 * callback with a ten-tick countdown.
 */
void snapshot_entity_slot_and_start_jitter(TownObjectRecord *entity, SceneCollider *unused_entry, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    TownSlotSnapshot *snapshots;
    s32 record_value;
    s32 slot_index;
    s32 record_index;
    GameState *game;

    slot_index = entity->item_slot;
    register_node_if_unregistered(entity, (project_sprite_chain));
    GAME_STATE->town_monster_entries[slot_index].kind = ITEM_KIND_FAMILIAR;
    memset(&town_actor_scratch, 0, 0x54);
    func_80042640(&town_actor_scratch, entity->item.subtype);
    record_index = slot_index;
    apply_actor_template_and_direction(&town_actor_scratch, entity->item.subtype, 0);
    build_entity_slot_snapshot(&town_slot_snapshot, &town_actor_scratch);
    snapshots = GAME_STATE->town_monsters;
    snapshots[record_index] = town_slot_snapshot;
    __builtin_memcpy(GAME_STATE->town_monsters[record_index].name, get_mode_table_entry(entity->item.subtype),
                     CREATURE_DEFAULT_NAME_SIZE);
    game = GAME_STATE;
    game->town_monster_entries[slot_index].flags = (game->town_monster_entries[slot_index].flags & ~TOWN_MONSTER_RECORD_MASK) | record_index;
    /* The first 0x4C bytes of a snapshot are copied from the actor. */
    game->town_monsters[record_index].town_monster_slot = slot_index;
    entity->item.kind = game->town_monster_entries[slot_index].kind;
    entity->item.flags = game->town_monster_entries[slot_index].flags;
    record_index = game->town_monster_entries[entity->item_slot].flags & TOWN_MONSTER_RECORD_MASK;
    record_value = game->town_monsters[record_index].flags14;
    set_packed_2bit_flag(entity->item.subtype, 1);
    set_window_sprite_for_mode(entity, sprite, entity->item.subtype, record_value);
    entity->state_callback = &jitter_and_pulse_entity_scale;
    entity->timer = 0xA;
}
