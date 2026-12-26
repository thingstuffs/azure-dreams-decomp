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
    s32 i;
    s32 item_number;
    s16 slot;
    u16 log_open;
    DungeonItemEntry *item;
    ActorRecord *familiar;
    void *resource;

    log_open = GAME_STATE->log.head.flags & LOG_RESTORE;
    GAME_STATE->log.head.flags |= LOG_RESTORE;
    restore_marked_item_flags();
    restore_actor_stats_from_snapshot(actor, &GAME_STATE->carry.player);
    dungeon->luck_phase = GAME_STATE->carry.player_F8;
    dungeon->dungeon_money = GAME_STATE->carry.dungeon_money;
    for (i = 0; i < 20; i++) {
        GAME_STATE->items[i] = GAME_STATE->carry.items[i];
        if (GAME_STATE->carry.item_list[i] != 0xFF) {
            GAME_STATE->item_list[i] = &GAME_STATE->items[GAME_STATE->carry.item_list[i]];
        } else {
            GAME_STATE->item_list[i] = NULL;
        }
        familiar_record_storage[i] = GAME_STATE->carry.familiar_records[i];
        if (GAME_STATE->carry.familiar_slots[i] != 0xFF) {
            familiar_record_slots[i] = &familiar_record_storage[GAME_STATE->carry.familiar_slots[i]];
        } else {
            familiar_record_slots[i] = NULL;
        }
    }
    GAME_STATE->item_list[i] = NULL;
    for (i = 0; i < 2; i++) {
        if (GAME_STATE->carry.familiar_items[i] != 0xFF) {
            dungeon->familiar_items[i] = &GAME_STATE->items[GAME_STATE->carry.familiar_items[i]];
        } else {
            dungeon->familiar_items[i] = NULL;
        }
    }
    if (GAME_STATE->carry.player.f4C != 0xFF) {
        item = &GAME_STATE->items[GAME_STATE->carry.player.f4C];
    } else {
        item = NULL;
    }
    equip_item_and_update_status(actor, item);
    if (GAME_STATE->carry.player.f4D != 0xFF) {
        item = &GAME_STATE->items[GAME_STATE->carry.player.f4D];
    } else {
        item = NULL;
    }
    change_equipped_item_and_notify(actor, item);
    item = GAME_STATE->items;
    for (item_number = 0; item_number < 20; item_number++, item++) {
        if (item->kind == ITEM_KIND_FAMILIAR && (item->flags & ITEM_IN_USE)) {
            for (i = 0, slot = 0; i < 2; i++) {
                if (dungeon->familiar_items[i] == item) {
                    slot = i + 1;
                }
            }
            if (slot != 0) {
                slot--;
                resource = find_or_retain_sprite_resource_slot(item->subtype, MONSTER_SLOT_FAMILIAR);
                if (resource != NULL) {
                    if (find_valid_nearby_position(0, base_x, base_y, &place_x, &place_y) == 0) {
                        do {
                        } while (select_dungeon_spawn_tile(&rand_x, &rand_y) < 0);
                        place_x = rand_x;
                        place_y = rand_y;
                    }
                    familiar = load_monster_code_module(item->subtype, resource, 1)(1, place_x, place_y,
                                                                      actor->ground_height);
                    dungeon->actor.tail.player.familiars[slot] = familiar;
                    if (familiar != NULL) {
                        func_80042640(familiar, familiar->species);
                        apply_actor_template_and_class(familiar, familiar->species, item);
                        dungeon->familiar_items[slot] = item;
                        item->flags |= ITEM_IN_USE;
                        familiar_turn_counters_alias[slot] = 0;
                        if (familiar->mp == 0) {
                            familiar->flags1C |= ACTOR_MP_EMPTY;
                        }
                        familiar_record_slots[item->flags & FAMILIAR_RECORD_MASK] = familiar;
                        update_owner_class_bits(familiar);
                        retain_spawn_resource(item->subtype, MONSTER_SLOT_FAMILIAR);
                        replay_actor_status_slots(familiar);
                        create_orbiting_teleport_effect(familiar, actor_event_values[get_entity_class(familiar)],
                                                        slot, 1);
                    }
                }
            }
        }
    }
    if (log_open == 0) {
        GAME_STATE->log.head.flags &= ~LOG_RESTORE;
    }
    call_script(restore_actor_script);
}
