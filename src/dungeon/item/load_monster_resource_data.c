#include "common.h"
#include "engine/cd.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "sdk/libc.h"
#include "slus.h"
#include "dungeon/data.h"
#include "dungeon/item.h"
#include "engine/cd_commands.h"


/* Load a monster's code module from disc (or reuse the cached one), optionally waiting for the read. */
MonsterFactory load_monster_code_module(s32 resource_id, void *resource_entry, s32 wait_for_read) {
    MonsterResourceSlot *entry = resource_entry;
    s16 asset_id = resource_id;
    s32 wait_mode = wait_for_read;
    s32 cached_id_abs = entry->type;
    MonsterFactory result = 0;
    u8 *data;
    u8 *cd_params;
    s32 compare_id;
    s32 requested_id;
    s32 id_high;
    s32 loaded_id;
    s32 read_size;
    s32 disc_offset;
    s32 slot_part;
    s32 asset_index;
    s32 asset_offset;
    s32 slot;

    if (cached_id_abs != 2) {
        compare_id = monster_resource_cache_ids[entry->cache_index];
        cached_id_abs = abs(compare_id);
        compare_id = resource_id << 16;
        compare_id >>= 16;
        if ((cached_id_abs == compare_id) && (cached_id_abs != 0x39)) {
            entry->resource_id = asset_id;
        }
    }

    if (entry->resource_id == 0) {
        id_high = asset_id << 0x10;
        requested_id = id_high >> 0x10;
        if (requested_id == 0x38) {
            data = monster_slot_e_module_base;
            disc_offset = 0x56B1;
            read_size = 0x24;
        } else if (requested_id == 0x31) {
            data = monster_slot_f_module_base;
            disc_offset = 0x569C;
            read_size = 0x18;
        } else {
            slot = entry->cache_index;
            read_size = 0xC;
            /* Select a PS1 bank address in the 32-bit address domain. */
            data = monster_slot_g_module_base - ((slot * 3) << 13);
            asset_index = requested_id - 1;
            asset_offset = asset_index * 0x54;
            slot_part = slot * 12 + 0x4340;
            disc_offset = asset_offset + slot_part;
        }
        cd_params = monster_module_read_descriptor;
        pack_tagged_resource_descriptor(read_size, data, cd_params, disc_offset);
        Control_CD(CdlReadN, cd_params, 0);

        if ((wait_mode << 0x10) != 0) {
            drain_cd_command_queue();
            if (entry->type != 2) {
                monster_resource_cache_ids[entry->cache_index] = asset_id;
                result = *(MonsterFactory *)data;
            } else {
                result = *(MonsterFactory *)data;
            }
            entry->factory = result;
        } else if (entry->type != 2) {
            monster_resource_cache_ids[entry->cache_index] = -asset_id;
        }
    } else {
        if (entry->type != 2) {
            monster_resource_cache_ids[entry->cache_index] = asset_id;
        }
        loaded_id = asset_id;
        if (loaded_id == 0x38) {
            data = monster_slot_e_module_base;
        } else if (loaded_id == 0x31) {
            data = monster_slot_f_module_base;
        } else {
            data = monster_slot_g_module_base - entry->cache_index * 0x6000;
        }
        result = *(MonsterFactory *)data;
    }
    return result;
}
