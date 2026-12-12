#include "shared/game_state.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/dir_step.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player/state.h"
#include "dungeon/data.h"
#include "dungeon/monster/picket.h"

/*
 * Attempts to take an item from the tile ahead or a neighboring actor's inventory, rejecting
 * protected items and slots.
 */
s32 *take_item_from_tile_ahead_or_neighbor(SpriteFrameState *origin, ActorRecord *actor)
{
    s32 direction_offset;
    s16 ground_index;
    ActorRecord *target;
    s32 item_offset;
    u8 kind;
    u8 *page;
    u8 *item_slot;

    direction_offset = (((u16)actor->facing) >> 8) & 0xE;
    ground_index = find_floor_item_at_world_position(
        (s16)(origin->tile_x + dir_step_x[direction_offset >> 1]),
        (s16)(origin->tile_y + dir_step_y[direction_offset >> 1]),
        actor->ground_height);
    if (ground_index >= 0) {
        picket_slot_f_item_result[0] = *(s32 *)&dungeon_ground_items[ground_index];
        *(s32 *)&dungeon_ground_items[ground_index] = 0;
        return picket_slot_f_item_result;
    }

    target = probe_directional_neighbor(actor, origin->tile_x, origin->tile_y,
                           actor->facing);
    if (target != 0) {
        if (target == dungeon_actor_ring_anchor) {
            if (has_item_theft_protection(target, target) != 0) {
                return 0;
            }
            {
                s16 occupied_count;
                register s32 slot_index;
                slot_index = 0;
                occupied_count = slot_index;
                item_slot = (u8 *)GAME_STATE;
scan_loop:
                if (((s32 *)item_slot)[167] != 0) {
                    occupied_count++;
                }
                slot_index++;
                item_slot += sizeof(s32);
                if (slot_index < 20) {
                    goto scan_loop;
                }
                if (occupied_count == 0) {
                    return 0;
                }
                item_offset =
                    (s32)((((generate_random_value() & 0xFFFF) % occupied_count) << 16) >> 14);
                page = item_offset + (u8 *)GAME_STATE;
                kind = ((DungeonItemEntry *)(page + 0x248))->kind;
                if (kind == 0 || kind == 0x13) {
                    return 0;
                }
                if (((DungeonItemEntry *)(page + 0x248))->flags & 0x20) {
                    return 0;
                }
                {
                    s32 item_data;

                    item_slot = (u8 *)GAME_STATE->items;
                    item_slot += item_offset;
                    item_data = *(s32 *)item_slot;
                    picket_slot_f_item_result[0] = item_data;
                    clear_item_slot(item_slot);
                    return picket_slot_f_item_result;
                }
            }
        }
        if (target->carried_item.kind == 0) {
            return 0;
        }
        if (target->carried_item.flags & 0x20) {
            return 0;
        }
        {
            s32 item_data;
            s32 *carried = (s32 *)&target->carried_item;

            item_data = *carried;
            picket_slot_f_item_result[0] = item_data;
            *carried = 0;
            return picket_slot_f_item_result;
        }
    }
    return 0;
}
