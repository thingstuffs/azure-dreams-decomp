/* Update position displacement dispatch active entity handler.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800A1A60, CL:town/func_800A1D2C, CL:town/func_800A1D60.
 */
#include "town/shop/position/update_position_displacement_dispatch_active_entity_handler_g01131.h"
#include "town/player/record.h"
#include "town/scene/collision.h"
#include "town/shop/position.h"
#include "town/player/position.h"
#include "engine/node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "town/menu.h"

/* Update position and displacement, then dispatch the active entity handler. */
void bob_entity_and_dispatch_handler(TownObjectRecord *entity, SceneCollider *selected, ObjectPosition *motion, SpriteFrameState *context) {
    s32 previous_pos;

    previous_pos = motion->z.v;
    motion->z.v = (u32) (entity->unk_A0 + (rsin(entity->timer) << 6) + 0xFFFC0000);
    entity->timer = (s16) ((u16) entity->timer + 0x40);
    motion->velocity_z.v = (motion->z.v - previous_pos);
    if (town_actor_control.collider.head.selected == selected) {
        if (scene_object_payload_alias.action_callback == update_entity_and_dispatch_timed_state) {
            start_slot_entity_move_toward_view(entity, town_actor_control.collider.head.selected, motion, context);
            return;
        }
        if (scene_object_payload_alias.action_callback == follow_linked_position_until_timeout) {
            unlink_entity_and_set_bob_handler(entity, town_actor_control.collider.head.selected, motion, context);
        }
    }
}

/*
 * Moves halfway toward the view reference with a 0x200000 Z offset, then resolves the item after
 * countdown expiry. On success updates slot/type flags and clears the linked signal; otherwise
 * restores saved X/Y and initializes the type-dependent motion state.
 */
void move_entity_toward_view_reference(TownObjectRecord *entity, TownObjectRecord *state, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 result[5];
    u8 *linked_flag;
    u8 *clear_flag;
    u16 ticks_left;
    u32 delta_y;
    s32 offset_z;
    u8 slot;

    motion->velocity_x.v = ((s32)(view_reference_entity.x.v - motion->x.v) / 2);
    delta_y = view_reference_entity.y.v - motion->y.v;
    motion->velocity_y.v = ((s32)(delta_y + (delta_y >> 31)) >> 1);
    offset_z = motion->z.v + 0x200000;
    motion->velocity_z.v = ((s32)(view_reference_entity.z.v - offset_z) / 2);
    add_motion_deltas_to_position(motion);
    ticks_left = entity->timer - 1;
    entity->timer = ticks_left;
    if ((ticks_left << 16) <= 0) {
        slot = entity->item_slot;
        if (remove_object_if_item_found(entity, state, motion, sprite, result) != 0) {
            if (entity->item_kind == 0x13) {
                GameState *game = GAME_STATE;
                s32 record_index = game->town_monster_entries[slot].flags & 0x3F;
                game->town_monsters[record_index].pad0[0x44] = 1;
                linked_flag = entity->spawn_active;
                if (linked_flag != NULL) {
                    *linked_flag = 0;
                }
                pulsing_item_sync_timer_flag[0] = 0;
                clear_flag = linked_flag;
            } else {
                *(s32 *)&GAME_STATE->town_monster_entries[slot] = 0;
                clear_flag = entity->spawn_active;
                if (clear_flag != NULL) {
                    *clear_flag = 0;
                }
            }
            dispatch_paired_table_values();
            return;
        }
        motion->x.v = 0;
        motion->y.v = 0;
        motion->x.w.i = entity->origin_x;
        motion->y.w.i = entity->origin_y;
        start_entity_bob(entity, state, motion, sprite);
    }
}

/*
 * Sets both state bytes, clears all motion deltas, sets Z to -0x200000, and installs D_8009EE9C
 * with a random 12-bit phase. Selects variant 0x58 for type 0x12 or 0x59 otherwise.
 */
void start_entity_bob(TownObjectRecord *entity, TownObjectRecord *state, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    s32 variant_id;
    state->scene_mode = 1;
    state->scene_active = 1;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = 0;
    entity->unk_A0 = 0xFFE00000;
    position->z.v = 0xFFE00000;
    entity->state_callback.as_pm = D_8009EE9C;
    entity->timer = scale_random_by_limit(0x1000);
    variant_id = 0x12;
    if (entity->item_kind != variant_id) {
        entity->slot = 0x59;
    }
    else {
        entity->slot = 0x58;
    }
}

/* Initialize the entity's action and copy its selected record for state 0x13. */
void start_slot_entity_move_toward_view(TownObjectRecord *entity, SceneCollider *action, ObjectPosition *unused_motion, SpriteFrameState *unused_context)
{
    u8 state;
    void *callback;

    action->mode = 4;
    callback = &D_8009EF88;
    action->active = 0;
    state = entity->item_kind;
    entity->state_callback.as_pv = callback;
    entity->timer = 8;

    if (state == 0x13) {
        TownSlotSnapshot *records = GAME_STATE->town_monsters;
        GameState *game = GAME_STATE;

        town_slot_snapshot = records[game->town_monster_entries[entity->item_slot].flags & 0x3F];
    }
}

/* get_target_itemp: Prepares the target item and returns its item data pointer, or zero. */
s32 get_target_itemp(void) {
    u8 *target_object = (u8 *)town_actor_control.collider.head.selected;

    if (target_object != 0) {
        s32 item_type = 4;

        if (target_object[0x14] == item_type) {
            return (s32)(target_object + 0x4C);
        }
        return 0;
    }
    return 0;
}

/*
 * Sets target Z from the saved origin plus a sine offset and advances phase by 0x40. For the
 * matching active event and D_800935BC payload, processes input, allocates callbacks, plays sound
 * 0x513, and synchronizes town state.
 */
void bob_entity_and_wait_for_event(TownObjectRecord *state, SceneCollider *event, ObjectPosition *target, SpriteFrameState *context) {
    SceneCollider *active_event;

    target->z.v = (s32) (state->unk_A0
        + (rsin((state->timer)) << 7));
    state->timer = (s16) (state->timer + 0x40);
    active_event = town_actor_control.collider.head.selected;
    if ((active_event == event) && (scene_object_payload_alias.action_callback == D_800935BC)) {
        spawn_randomized_motion_burst(target);
        create_animated_menu_ring(target);
        SD_Call(0x513);
        snapshot_entity_slot_and_start_jitter(state, active_event, target, context);
    }
}

/*
 * Jitters Z by -8 through 7 fixed-point units and pulses opposite X/Y scales around 0x1000 using a
 * countdown-driven sine wave. Restores both scales and initializes type-dependent motion when the
 * countdown expires.
 */
void jitter_and_pulse_entity_scale(TownObjectRecord *entity, TownObjectRecord *state, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ticks_left;
    s32 scale_x_wave;
    s32 scale_y_wave;

    position->z.v = (s32) (entity->unk_A0 + (((scale_random_by_limit(0x10) & 0xFFFF) - 8) << 0x10));
    scale_x_wave = rsin(entity->timer * 0x199);
    sprite->scale_x = (s16) ((scale_x_wave / 4) + 0x1000);
    scale_y_wave = rsin(entity->timer * 0x199);
    sprite->scale_y = (s16) (0x1000 - (scale_y_wave / 4));
    ticks_left = entity->timer - 1;
    entity->timer = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        start_entity_bob(entity, state, position, sprite);
    }
}

/* Call unlink_node_if_registered and set the record handler. */
void unlink_entity_and_set_bob_handler(TownObjectRecord *record, SceneCollider *unused_entry, ObjectPosition *unused_motion, SpriteFrameState *unused_context) {
    unlink_node_if_registered(record);
    record->state_callback.as_pm = &D_8009F2A8;
}

/*
 * Builds an 0x54-byte actor snapshot and packed entry for the selected town slot, synchronizes
 * type/index fields, and applies the mode-selected object state. Installs the jitter/pulse
 * callback with a ten-tick countdown.
 */
void snapshot_entity_slot_and_start_jitter(TownObjectRecord *entity, SceneCollider *unused_entry, ObjectPosition *unused_position, SpriteFrameState *context) {
    u8 *stored_entry;
    s32 record_offset;
    TownSlotSnapshot *snapshots;
    s32 record_value;
    s32 slot_index;
    register s32 record_index;
    struct PackedTownEntry *source_entry;
    GameState *game;

    slot_index = entity->item_slot;
    register_node_if_unregistered(entity, (project_sprite_chain));
    GAME_STATE->town_monster_entries[slot_index].kind = 0x13;
    memset(&town_actor_scratch, 0, 0x54);
    func_80042640(&town_actor_scratch, entity->item_subtype);
    record_index = slot_index;
    apply_actor_template_and_direction(&town_actor_scratch, entity->item_subtype, 0);
    build_entity_slot_snapshot(&town_slot_snapshot, &town_actor_scratch);
    snapshots = GAME_STATE->town_monsters;
    snapshots[record_index] = town_slot_snapshot;
    stored_entry = ((ActorRecord *)GAME_STATE->town_monsters)->name;
    record_offset = record_index * sizeof(TownSlotSnapshot);
    stored_entry += record_offset;
    source_entry = get_mode_table_entry(entity->item_subtype);
    *(struct PackedTownEntry *)stored_entry = *source_entry;
    game = GAME_STATE;
    game->town_monster_entries[slot_index].flags = (game->town_monster_entries[slot_index].flags & 0xC0) | record_index;
    /* The first 0x4C bytes of a snapshot are copied from the actor. */
    ((ActorRecord *)&game->town_monsters[record_index])->town_monster_slot = slot_index;
    entity->item_kind = game->town_monster_entries[slot_index].kind;
    entity->unk_4F = game->town_monster_entries[slot_index].flags;
    record_index = game->town_monster_entries[entity->item_slot].flags & 0x3F;
    record_value = ((ActorRecord *)&game->town_monsters[record_index])->flags14;
    func_8003E188(entity->item_subtype, 1);
    set_window_sprite_for_mode(entity, context, entity->item_subtype, record_value);
    entity->state_callback.as_pm = &jitter_and_pulse_entity_scale;
    entity->timer = 0xA;
}
