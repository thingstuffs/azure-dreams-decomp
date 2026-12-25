#include "common.h"
#include "engine/cd.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "sdk/libc.h"
#include "slus.h"
#include "dungeon/data.h"
#include "dungeon/item.h"
#include "engine/cd_commands.h"


/* Load a monster's code module from disc (or reuse the cached one), optionally waiting for the read. */
MonsterFactory load_monster_code_module(s32 resource_id, MonsterResourceSlot *entry, s32 wait_for_read) {
    s16 asset_id = resource_id;
    s32 wait = wait_for_read;
    s32 cached_id = entry->type;
    MonsterFactory factory = NULL;
    u8 *module;
    s32 sector;
    s32 slot;
    s32 slot_sector;
    s32 module_sector;
    s32 sector_count;

    if (cached_id != 2) {
        cached_id = abs(monster_resource_cache_ids[entry->cache_index]);
        if (cached_id == asset_id && cached_id != 0x39) {
            entry->resource_id = asset_id;
        }
    }
    if (entry->resource_id == 0) {
        if (asset_id == 0x38) {
            module = monster_slot_e_module_base;
            sector = 0x56B1;
            sector_count = 0x24;
        } else if (asset_id == 0x31) {
            module = monster_slot_f_module_base;
            sector = 0x569C;
            sector_count = 0x18;
        } else {
            slot = entry->cache_index;
            sector_count = 12;
            module = monster_slot_g_module_base - slot * 0x6000;
            module_sector = (asset_id - 1) * 0x54;
            slot_sector = slot * 12 + 0x4340;
            sector = module_sector + slot_sector;
        }
        pack_tagged_resource_descriptor(sector_count, module, &monster_module_read_descriptor, sector);
        Control_CD(CdlReadN, &monster_module_read_descriptor, 0);
        if ((s16)wait != 0) {
            drain_cd_command_queue();
            if (entry->type != 2) {
                monster_resource_cache_ids[entry->cache_index] = asset_id;
            }
            factory = *(MonsterFactory *)module;
            entry->factory = factory;
        } else if (entry->type != 2) {
            monster_resource_cache_ids[entry->cache_index] = -asset_id;
        }
    } else {
        if (entry->type != 2) {
            monster_resource_cache_ids[entry->cache_index] = asset_id;
        }
        if (asset_id == 0x38) {
            module = monster_slot_e_module_base;
        } else if (asset_id == 0x31) {
            module = monster_slot_f_module_base;
        } else {
            module = monster_slot_g_module_base - entry->cache_index * 0x6000;
        }
        factory = *(MonsterFactory *)module;
    }
    return factory;
}
