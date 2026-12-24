#include "dungeon/player/input.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "dungeon/player.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "shared/sys_flags.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "dungeon/system/restore_actor_script_data.h"
#include "engine/entity.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/player/item.h"
#include "engine/scene.h"
#include "engine/script.h"
#include "slus.h"
#include "dungeon/globals.h"
#include "shared/item_ids.h"
#include "shared/action_log_codes.h"






/* Rebuild the dungeon's slot tables from the 0x80010000 save page: relink each of the 0x14 entries with its 0x8C record, re-point the two dispatch slots, then spawn and register an actor for every flagged party member. */
void restore_inventory_and_familiars(PlayerRecord *dungeon, ActorRecord *actor, u16 base_x, u16 base_y) {
    s16 place_x;
    s16 place_y;
    u8 rand_x;
    u8 rand_y;
    u16 flag_was_set;
    void *kind;
    u32 scratch;
    s32 slot_i;
    s32 i;
    DungeonItemEntry *slot_ptr;
    ActorRecord *spawned;
    GameState *state;
    s32 sign_shift;
    s32 slot_index;

    state = GAME_STATE;
    flag_was_set = GAME_STATE->log.head.flags & LOG_RESTORE;
    GAME_STATE->log.head.flags |= LOG_RESTORE;
    restore_marked_item_flags();
    restore_actor_stats_from_snapshot(actor, &GAME_STATE->carry.player);
    dungeon->luck_phase = GAME_STATE->carry.player_F8;
    dungeon->dungeon_money = GAME_STATE->carry.dungeon_money;
    for (i = 0; i < 0x14; i++) {
        state->items[i] = state->carry.items[i];
        if (state->carry.item_list[i] != 0xFF) {
            state->item_list[i] = &GAME_STATE->items[state->carry.item_list[i]];
        } else {
            state->item_list[i] = 0;
        }
        familiar_record_storage[i] = state->carry.familiar_records[i];
        if (state->carry.familiar_slots[i] != 0xFF) {
            familiar_record_slots[i] = &familiar_record_storage[state->carry.familiar_slots[i]];
        } else {
            familiar_record_slots[i] = 0;
        }
    }

    GAME_STATE->item_list[i] = 0;
    for (i = 0; i < 2; i++) {
        if (GAME_STATE->carry.familiar_items[i] != 0xFF) {
            dungeon->familiar_items[i] = &GAME_STATE->items[GAME_STATE->carry.familiar_items[i]];
        } else {
            dungeon->familiar_items[i] = 0;
        }
    }
    if (GAME_STATE->carry.player.f4C != 0xFF) {
        slot_ptr = GAME_STATE->items + GAME_STATE->carry.player.f4C;
    } else {
        slot_ptr = 0;
    }
    equip_item_and_update_status(actor, slot_ptr);
    if (GAME_STATE->carry.player.f4D != 0xFF) {
        slot_ptr = GAME_STATE->items + GAME_STATE->carry.player.f4D;
    } else {
        slot_ptr = 0;
    }
    change_equipped_item_and_notify(actor, slot_ptr);
    slot_ptr = GAME_STATE->items;
    slot_i = 0;
    do {
        if (slot_ptr->kind == ITEM_KIND_FAMILIAR) {
            i = 0;
            if (slot_ptr->flags & ITEM_IN_USE) {
                scratch = 0;
                do {
                    if (dungeon->familiar_items[i] == slot_ptr) {
                        scratch = i + 1;
                    }
                    i += 1;
                } while (i < 2);
                if ((s16)scratch != 0) {
                    scratch -= 1;
                    kind = find_or_retain_sprite_resource_slot(slot_ptr->subtype, 3);
                    if (kind != 0) {
                        if (find_valid_nearby_position(0, base_x, base_y,
                                           &place_x, &place_y) == 0) {
                            do {
                            } while (select_dungeon_spawn_tile(&rand_x, &rand_y) < 0);
                            place_x = rand_x;
                            place_y = rand_y;
                        }
                        spawned = load_monster_code_module(slot_ptr->subtype, kind, 1)(
                            1, place_x, place_y,
                            actor->ground_height);
                        sign_shift = scratch << 16;
                        slot_index = sign_shift >> 16;
                        dungeon->actor.tail.player.familiars[slot_index] = spawned;
                        if (spawned != 0) {
                            func_80042640(spawned,
                                          spawned->species);
                            apply_actor_template_and_class(spawned,
                                          spawned->species,
                                          slot_ptr);
                            dungeon->familiar_items[slot_index] = slot_ptr;
                            slot_ptr->flags |= ITEM_IN_USE;
                            familiar_turn_counters_alias[slot_index] = 0;
                            if (spawned->mp == 0) {
                                spawned->flags1C |= ACTOR_MP_EMPTY;
                            }
                            familiar_record_slots[slot_ptr->flags & FAMILIAR_RECORD_MASK] =
                                spawned;
                            update_owner_class_bits(spawned);
                            retain_spawn_resource(slot_ptr->subtype, 3);
                            replay_actor_status_slots(spawned);
                            create_orbiting_teleport_effect(
                                spawned,
                                actor_event_values[(scratch = get_entity_class(spawned))],
                                slot_index, 1);
                        }
                    }
                }
            }
        }
        slot_i += 1;
        slot_ptr += 1;
    } while (slot_i < 0x14);
    if (flag_was_set == 0) {
        GAME_STATE->log.head.flags &= ~LOG_RESTORE;
    }
    call_script(restore_actor_script);
}
