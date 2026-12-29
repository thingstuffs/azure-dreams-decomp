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






/* Restore the player's stats, money, items, familiar records and equipment from the carried save, then respawn the
 * familiars that were out. */
void restore_inventory_and_familiars(PlayerRecord *player, ActorRecord *actor, u16 base_x, u16 base_y) {
    s16 place_x;
    s16 place_y;
    u8 rand_x;
    u8 rand_y;
    s32 i;
    s32 item_number;
    s16 slot;
    u16 was_restoring;
    DungeonItemEntry *item;
    ActorRecord *familiar;
    void *resource;

    was_restoring = GAME_STATE->log.head.flags & LOG_RESTORE;
    GAME_STATE->log.head.flags |= LOG_RESTORE;
    restore_marked_item_flags();
    restore_actor_stats_from_snapshot(&actor->creature, &GAME_STATE->carry.player);
    player->luck_phase = GAME_STATE->carry.luck_phase;
    player->dungeon_money = GAME_STATE->carry.dungeon_money;
    for (i = 0; i < CARRIED_ITEM_COUNT; i++) {
        GAME_STATE->items[i] = GAME_STATE->carry.items[i];
        if (GAME_STATE->carry.item_list[i] != CARRY_INDEX_NONE) {
            GAME_STATE->item_list[i] = &GAME_STATE->items[GAME_STATE->carry.item_list[i]];
        } else {
            GAME_STATE->item_list[i] = NULL;
        }
        familiar_record_storage[i] = GAME_STATE->carry.familiar_records[i];
        if (GAME_STATE->carry.familiar_slots[i] != CARRY_INDEX_NONE) {
            familiar_record_slots[i] = &familiar_record_storage[GAME_STATE->carry.familiar_slots[i]];
        } else {
            familiar_record_slots[i] = NULL;
        }
    }
    GAME_STATE->item_list[i] = NULL;
    for (i = 0; i < 2; i++) {
        if (GAME_STATE->carry.familiar_items[i] != CARRY_INDEX_NONE) {
            player->familiar_items[i] = &GAME_STATE->items[GAME_STATE->carry.familiar_items[i]];
        } else {
            player->familiar_items[i] = NULL;
        }
    }
    if (GAME_STATE->carry.player.weapon_index != CARRY_INDEX_NONE) {
        item = &GAME_STATE->items[GAME_STATE->carry.player.weapon_index];
    } else {
        item = NULL;
    }
    equip_or_remove_weapon(actor, item);
    if (GAME_STATE->carry.player.shield_index != CARRY_INDEX_NONE) {
        item = &GAME_STATE->items[GAME_STATE->carry.player.shield_index];
    } else {
        item = NULL;
    }
    equip_or_remove_shield(actor, item);
    item = GAME_STATE->items;
    for (item_number = 0; item_number < CARRIED_ITEM_COUNT; item_number++, item++) {
        if (item->kind == ITEM_KIND_FAMILIAR && (item->flags & ITEM_IN_USE)) {
            for (i = 0, slot = 0; i < 2; i++) {
                if (player->familiar_items[i] == item) {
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
                    familiar = load_monster_code_module(item->subtype, resource, MONSTER_MODULE_WAIT)(MONSTER_SPAWN_FAMILIAR, place_x, place_y,
                                                                      actor->creature.ground_height);
                    player->actor.tail.player.familiars[slot] = familiar;
                    if (familiar != NULL) {
                        init_monster_from_stats(familiar, familiar->creature.species);
                        apply_actor_template_and_class(familiar, familiar->creature.species, item);
                        player->familiar_items[slot] = item;
                        item->flags |= ITEM_IN_USE;
                        familiar_hp_regen_accumulators[slot] = 0;
                        if (familiar->creature.mp == 0) {
                            familiar->creature.state_flags |= ACTOR_MP_EMPTY;
                        }
                        familiar_record_slots[item->flags & FAMILIAR_RECORD_MASK] = familiar;
                        set_monster_sprite_clut_by_class(familiar);
                        retain_spawn_resource(item->subtype, MONSTER_SLOT_FAMILIAR);
                        replay_actor_status_slots(familiar);
                        create_orbiting_teleport_effect(familiar, teleport_hue_by_class[get_entity_class(familiar)],
                                                        slot, TELEPORT_ARRIVE);
                    }
                }
            }
        }
    }
    if (was_restoring == 0) {
        GAME_STATE->log.head.flags &= ~LOG_RESTORE;
    }
    call_script(restore_actor_script);
}
