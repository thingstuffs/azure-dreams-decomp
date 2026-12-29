#include "common.h"
#include "engine/cd.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "sdk/libc.h"
#include "slus.h"
#include "dungeon/data.h"
#include "dungeon/item.h"
#include "engine/cd_commands.h"
#include "shared/disc_layout.h"
#include "shared/monster_ids.h"


/* Load a monster's code module from disc (or reuse the cached one), optionally waiting for the read. */
MonsterFactory load_monster_code_module(s32 resource_id, MonsterResourceSlot *entry, s32 wait_for_read) {
    s16 asset_id = resource_id;
    s32 wait = wait_for_read;
    s32 slot_type = entry->type;
    s32 cached_id;
    MonsterFactory factory = NULL;
    MonsterModule *module;
    s32 sector;
    s32 slot;
    s32 slot_sector;
    s32 module_sector;
    s32 sector_count;

    if (slot_type != MONSTER_SLOT_SUMMONED) {
        cached_id = abs(monster_resource_cache_ids[entry->cache_index]);
        if (cached_id == asset_id && cached_id != MONSTER_KEWNE_FIRST_VISIT) {
            entry->resource_id = asset_id;
        }
    }
    if (entry->resource_id == MONSTER_RESOURCE_FREE) {
        if (asset_id == MONSTER_BELDO_LARGE) {
            module = monster_slot_e_module_base;
            sector = DISC_BELDO_LARGE_CODE;
            sector_count = MONSTER_CODE_BELDO_LARGE_SECTORS;
        } else if (asset_id == MONSTER_GHOSH) {
            module = monster_slot_f_module_base;
            sector = DISC_GHOSH_CODE;
            sector_count = MONSTER_CODE_GHOSH_SECTORS;
        } else {
            slot = entry->cache_index;
            sector_count = MONSTER_CODE_SECTORS;
            module = monster_slot_g_module_base - slot;
            module_sector = (asset_id - 1) * (MONSTER_CODE_SLOTS * MONSTER_CODE_SECTORS);
            slot_sector = slot * MONSTER_CODE_SECTORS + DISC_MONSTER_CODE;
            sector = module_sector + slot_sector;
        }
        pack_tagged_resource_descriptor(sector_count, module, &monster_module_read_descriptor, sector);
        Control_CD(CdlReadN, &monster_module_read_descriptor, 0);
        if ((s16)wait != MONSTER_MODULE_QUEUE) {
            drain_cd_command_queue();
            if (entry->type != MONSTER_SLOT_SUMMONED) {
                monster_resource_cache_ids[entry->cache_index] = asset_id;
            }
            factory = module->spawn;
            entry->factory = factory;
        } else if (entry->type != MONSTER_SLOT_SUMMONED) {
            monster_resource_cache_ids[entry->cache_index] = -asset_id;
        }
    } else {
        if (entry->type != MONSTER_SLOT_SUMMONED) {
            monster_resource_cache_ids[entry->cache_index] = asset_id;
        }
        if (asset_id == MONSTER_BELDO_LARGE) {
            module = monster_slot_e_module_base;
        } else if (asset_id == MONSTER_GHOSH) {
            module = monster_slot_f_module_base;
        } else {
            module = monster_slot_g_module_base - entry->cache_index;
        }
        factory = module->spawn;
    }
    return factory;
}
