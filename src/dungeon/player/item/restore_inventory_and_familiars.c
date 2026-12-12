#include "dungeon/player/input.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "dungeon/player.h"
#include "common.h"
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

typedef struct S_80041E28_Dst S_80041E28_Dst;
typedef struct S_80041E28_Src S_80041E28_Src;


extern s32 familiar_record_slots[];

extern s32 get_entity_class(ActorRecord *);


/* Rebuild the dungeon's slot tables from the 0x80010000 save page: relink each of the 0x14 entries with its 0x8C record, re-point the two dispatch slots, then spawn and register an actor for every flagged party member. */
void restore_inventory_and_familiars(PlayerRecord *dungeon, ActorRecord *actor, u16 base_x, u16 base_y) {
    s16 place_x;
    s16 place_y;
    u8 rand_x;
    u8 rand_y;
    u16 spawn_x;
    u16 spawn_y;
    u16 flag_was_set;
    u8 *page_base;
    u8 *save_page;
    void *kind;
    u32 scratch;
    s32 slot_i;
    s32 i;
    DungeonItemEntry *slot_ptr;
    FamiliarItemSlotView *slot_rec;
    ActorRecord *spawned;
    void *cursor;
    GameState *state;
    u8 item_index;
    s16 entry_idx;
    u32 entry_idx32;
    s32 ff2;
    s32 sign_shift;
    s32 slot_index;
    s32 slot_offset;

    state = GAME_STATE;
    flag_was_set = GAME_STATE->log.head.flags & 2;
    GAME_STATE->log.head.flags = GAME_STATE->log.head.flags | 2;
    spawn_x = base_x;
    spawn_y = base_y;
    restore_marked_item_flags();
    restore_actor_stats_from_snapshot(actor, (S_80041E28_Src *)&GAME_STATE->carry.player);
    *(u16 *)dungeon->pad_F8 = GAME_STATE->carry.player_F8;
    dungeon->dungeon_money = GAME_STATE->carry.dungeon_money;
    i = 0;
    do {
        state->items[i] = state->carry.items[i];
        if (state->carry.item_list[i] != 0xFF) {
            state->item_list[i] = &GAME_STATE->items[state->carry.item_list[i]];
        } else {
            state->item_list[i] = 0;
        }
        familiar_record_storage[i] = ((D_800E3E48_Entry *)state->carry.familiar_records)[i];
        entry_idx = state->carry.familiar_slots[i];
        if (entry_idx != 0xFF) {
            entry_idx32 = entry_idx;
            familiar_record_slots[i] = (s32)&familiar_record_storage[entry_idx32];
        } else {
            familiar_record_slots[i] = 0;
        }
        i++;
    } while (i < 0x14);

    save_page = (u8 *)0x80010000;
    GAME_STATE->item_list[i] = 0;
    i = 0;
    page_base = save_page;
    ff2 = 0xFF;
    do {
        entry_idx32 = i + (unsigned long)page_base;
        item_index = ((GameState *)entry_idx32)->carry.familiar_items[0];
        if (item_index != ff2) {
            ((FamiliarItemSlotView *)((u8 *)dungeon + i * 4))->item = &GAME_STATE->items[item_index];
        } else {
            ((FamiliarItemSlotView *)((u8 *)dungeon + i * 4))->item = 0;
        }
        i += 1;
    } while (i < 2);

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
        if (slot_ptr->kind == 0x13) {
            i = 0;
            if (slot_ptr->flags & 0x20) {
                scratch = 0;
                cursor = dungeon;
                do {
                    if (((FamiliarItemSlotView *)cursor)->item == slot_ptr) {
                        scratch = i + 1;
                    }
                    i += 1;
                    cursor += 4;
                } while (i < 2);
                if ((scratch << 0x10) != 0) {
                    scratch -= 1;
                    kind = find_or_retain_sprite_resource_slot(slot_ptr->subtype, 3);
                    if (kind != 0) {
                        if ((find_valid_nearby_position(0, (s16)spawn_x, (s16)spawn_y,
                                           &place_x, &place_y) << 0x10) == 0) {
                            do {
                            } while ((select_dungeon_spawn_tile(&rand_x, &rand_y) << 16) < 0);
                            place_x = (s16)rand_x;
                            place_y = (s16)rand_y;
                        }
                        spawned = load_monster_code_module(slot_ptr->subtype, kind, 1)(
                            1, place_x, place_y,
                            actor->ground_height);
                        sign_shift = scratch << 16;
                        slot_index = sign_shift >> 16;
                        slot_offset = slot_index * 4;
                        slot_rec = (void *)((u32)slot_offset +
                                            (unsigned long)dungeon);
                        slot_rec->familiar = spawned;
                        if (spawned != 0) {
                            func_80042640(spawned,
                                          spawned->species);
                            apply_actor_template_and_class(spawned,
                                          spawned->species,
                                          slot_ptr);
                            slot_rec->item = slot_ptr;
                            slot_ptr->flags =
                                (u8)(slot_ptr->flags | 0x20);
                            familiar_turn_counters_alias[slot_index] = 0;
                            if (spawned->mp == 0) {
                                spawned->flags1C =
                                    (spawned->flags1C | ACTOR_MP_EMPTY);
                            }
                            familiar_record_slots[slot_ptr->flags & 0x1F] =
                                (s32)spawned;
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
        GAME_STATE->log.head.flags = GAME_STATE->log.head.flags & 0xFFFD;
    }
    call_script(restore_actor_script);
    return;
}
