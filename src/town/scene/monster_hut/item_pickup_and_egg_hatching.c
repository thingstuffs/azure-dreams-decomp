/* Handle item pickup in the monster hut and hatch eggs into familiars. */
#include "shared/dungeon_item_entries.h"
#include "town/scene/monster_hut/item_pickup_and_egg_hatching.h"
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
#include "town/menu/object.h"
#include "shared/direction.h"

/* Bob the item up and down; when the player has selected it, start its move to the player or unlink it, as the
 * player's action asks. */
void bob_item_and_check_player_action(TownObjectRecord *entity, SceneCollider *collider, ObjectPosition *motion,
                                      SpriteFrameState *sprite) {
    s32 previous_pos;

    previous_pos = motion->z.v;
    motion->z.v = entity->tail.item.rest_height + (rsin(entity->timer) << 6) + (-0x40000);
    entity->timer += 64;
    motion->velocity_z.v = (motion->z.v - previous_pos);
    if (town_actor_control.collider.head.selected == collider) {
        if (town_player_record.action_callback == slow_player_then_open_pending_item_menu) {
            start_slot_entity_move_toward_view(entity, town_actor_control.collider.head.selected, motion, sprite);
            return;
        }
        if (town_player_record.action_callback == follow_linked_position_until_timeout) {
            unlink_entity_and_set_bob_handler(entity, town_actor_control.collider.head.selected, motion, sprite);
        }
    }
}

/*
 * Moves the item toward the player; when the timer ends, adds it to the item list and updates the hut records, or
 * puts it back if the list is full.
 */
void move_slot_item_to_player_and_try_pickup(TownObjectRecord *entity, MovingCollider *collider, ObjectPosition *motion,
                                             SpriteFrameState *sprite) {
    s32 unused_work[5];
    TownSpawnEntry *spawn_entry;
    TownSpawnEntry *cleared_entry;
    u32 delta_y;
    s32 offset_z;
    u8 slot;

    motion->velocity_x.v = (view_reference_entity.x.v - motion->x.v) / 2;
    delta_y = view_reference_entity.y.v - motion->y.v;
    motion->velocity_y.v = (s32)delta_y / 2;
    offset_z = motion->z.v + 0x200000;
    motion->velocity_z.v = (view_reference_entity.z.v - offset_z) / 2;
    add_motion_deltas_to_position(motion);
    entity->timer--;
    if (entity->timer <= 0) {
        slot = entity->item_slot;
        if (pick_up_item_if_inventory_has_room(entity, collider, motion, sprite, unused_work) != 0) {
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
                CLEAR_ITEM_ENTRY(&GAME_STATE->town_monster_entries[slot]);
                cleared_entry = entity->spawn_entry;
                if (cleared_entry != NULL) {
                    cleared_entry->active = 0;
                }
            }
            sync_resident_flags_with_hut_familiars();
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
 * Stops the item and starts it bobbing 32 units up at a random phase; its slot becomes 0x58 for an egg, 0x59
 * otherwise.
 */
void start_entity_bob(TownObjectRecord *entity, MovingCollider *collider, ObjectPosition *position,
                      SpriteFrameState *unused_sprite) {
    s32 egg_kind;
    collider->head.mode = COLLIDER_SCRIPT;
    collider->head.active = 1;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = 0;
    entity->tail.item.rest_height = -0x200000;
    position->z.v = WORLD_UNITS(-32);
    entity->state_callback = bob_item_and_check_player_action;
    entity->timer = scale_random_by_limit(ANGLE_FULL_TURN);
    egg_kind = ITEM_KIND_EGG;
    if (entity->item.kind != egg_kind) {
        entity->slot = 0x59;
    } else {
        entity->slot = 0x58;
    }
}

/* Start the item's move to the player: turn its collider off and, for a familiar, copy its town record into
 * town_slot_snapshot. */
void start_slot_entity_move_toward_view(TownObjectRecord *entity, SceneCollider *collider,
                                        ObjectPosition *unused_motion, SpriteFrameState *unused_sprite) {
    u8 item_kind;
    TownStateHandler callback;

    collider->mode = COLLIDER_ITEM;
    callback = &move_slot_item_to_player_and_try_pickup;
    collider->active = 0;
    item_kind = entity->item.kind;
    entity->state_callback = callback;
    entity->timer = 8;

    if (item_kind == ITEM_KIND_FAMILIAR) {
        TownSlotSnapshot *records = GAME_STATE->town_monsters;
        GameState *game = GAME_STATE;

        town_slot_snapshot = records[game->town_monster_entries[entity->item_slot].flags & TOWN_MONSTER_RECORD_MASK];
    }
}

/* get_target_itemp: Returns the item of the player's selected object when its collider mode is 4, else zero. */
DungeonItemEntry *get_target_itemp(void) {
    TownObjectRecord *target_object = (TownObjectRecord *)town_actor_control.collider.head.selected;

    if (target_object != NULL) {
        s32 collider_mode = COLLIDER_ITEM;

        if (target_object->collider.head.mode == collider_mode) {
            return &target_object->item;
        }
        return NULL;
    }
    return NULL;
}

/*
 * Bobs the item about its rest height. When the player has selected it and runs approach_move_target_until_timeout,
 * spawns a motion burst and a ring, plays sound 0x513 and creates the town monster.
 */
void bob_entity_and_wait_for_event(TownObjectRecord *object, SceneCollider *collider, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    SceneCollider *selected;

    position->z.v = object->tail.item.rest_height +
                    (rsin(object->timer) << 7);
    object->timer += 64;
    selected = town_actor_control.collider.head.selected;
    if ((selected == collider) && (town_player_record.action_callback == approach_move_target_until_timeout)) {
        spawn_randomized_motion_burst(position);
        create_fading_ring(position);
        SD_Call(AUDIO_BURST_OR_DEFLECT);
        create_town_monster_and_start_jitter(object, selected, position, sprite);
    }
}

/*
 * Jitters Z by -8 through 7 world units and pulses opposite X/Y scales around 0x1000 using a countdown-driven sine
 * wave. Restores both scales and starts the item's bobbing when the countdown expires.
 */
void jitter_and_pulse_entity_scale(TownObjectRecord *entity, MovingCollider *collider, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s32 scale_x_wave;
    s32 scale_y_wave;

    position->z.v = entity->tail.item.rest_height + (((scale_random_by_limit(0x10) & 0xFFFF) - 8) << 16);
    scale_x_wave = rsin(entity->timer * 0x199);
    sprite->scale_x = (scale_x_wave / 4) + ONE;
    scale_y_wave = rsin(entity->timer * 0x199);
    sprite->scale_y = ONE - (scale_y_wave / 4);
    entity->timer--;
    if (entity->timer <= 0) {
        sprite->scale_x = sprite->scale_y = ONE;
        start_entity_bob(entity, collider, position, sprite);
    }
}

/* Stops drawing the item and sets bob_entity_and_wait_for_event to run. */
void unlink_entity_and_set_bob_handler(TownObjectRecord *object, SceneCollider *unused_entry,
                                       ObjectPosition *unused_motion, SpriteFrameState *unused_sprite) {
    unlink_node_if_registered(object);
    object->state_callback = &bob_entity_and_wait_for_event;
}

/* Save the 0x54-byte monster snapshot for the town slot and sync the familiar kind and record index with the item.
 * Select its sprite by subtype and flags and start a ten-tick jitter and pulse.
 */
void create_town_monster_and_start_jitter(TownObjectRecord *entity, SceneCollider *unused_entry,
                                          ObjectPosition *unused_position, SpriteFrameState *sprite) {
    TownSlotSnapshot *snapshots;
    s32 property_flags;
    s32 slot_index;
    s32 record_index;
    GameState *game;

    slot_index = entity->item_slot;
    register_node_if_unregistered(entity, (project_sprite_chain));
    GAME_STATE->town_monster_entries[slot_index].kind = ITEM_KIND_FAMILIAR;
    memset(&town_actor_scratch, 0, 0x54);
    init_monster_from_stats(&town_actor_scratch, entity->item.subtype);
    record_index = slot_index;
    apply_actor_template_and_direction(&town_actor_scratch, entity->item.subtype, NULL);
    build_entity_slot_snapshot(&town_slot_snapshot, &town_actor_scratch);
    snapshots = GAME_STATE->town_monsters;
    snapshots[record_index] = town_slot_snapshot;
    __builtin_memcpy(GAME_STATE->town_monsters[record_index].name, get_default_creature_name(entity->item.subtype),
                     CREATURE_DEFAULT_NAME_SIZE);
    game = GAME_STATE;
    game->town_monster_entries[slot_index].flags =
        (game->town_monster_entries[slot_index].flags & ~TOWN_MONSTER_RECORD_MASK) | record_index;
    /* The slot index is set after the snapshot has been copied. */
    game->town_monsters[record_index].town_monster_slot = slot_index;
    entity->item.kind = game->town_monster_entries[slot_index].kind;
    entity->item.flags = game->town_monster_entries[slot_index].flags;
    record_index = game->town_monster_entries[entity->item_slot].flags & TOWN_MONSTER_RECORD_MASK;
    property_flags = game->town_monsters[record_index].property_flags;
    set_packed_2bit_flag(entity->item.subtype, CATALOG_MARK_REGISTERED);
    set_familiar_sprite_by_subtype_and_flags(entity, sprite, entity->item.subtype, property_flags);
    entity->state_callback = &jitter_and_pulse_entity_scale;
    entity->timer = 10;
}
