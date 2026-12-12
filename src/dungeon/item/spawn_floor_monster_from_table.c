#include "dungeon/level/monster_spawn.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "dungeon/level/experience_data.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/system/random.h"
#include "dungeon/item/monster_resource_slots_g00325.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"

#include "sdk/abs.h"
#include "dungeon/actor/effect.h"

typedef MonsterFactory SpawnFunc;


extern void init_monster_from_stats(void *, s32); /* Unprototyped: the call needs this local declaration to preserve the full-width monster argument; the owning prototype declares it as a signed halfword */
struct EntityLinkNode;
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
/* Retail 0x800A6D30 (+0xC15D0 in DUNGEON.BIN), 48 bytes: RNG reads no argument registers, including a3. */

/* Places a monster from the spawn table and raises it to the selected level. */
void spawn_floor_monster_from_table(s32 spawn_mode) {
    MonsterResourceSlot *resource_slot;
    ActorRecord *monster;
    s32 monster_type;
    s32 mode;
    s32 spawn_level;
    register u8 raw_variant;
    s16 attempt;
    s32 distance;
    SpriteFrameState *reference_object;
    s32 fixed_entry_offset;
    s32 spawn_height;
    s32 dx;
    s32 dy;
    u8 tile_x;
    u8 tile_y;
    u32 *limits = 0;
    u32 *next_limits;
    SpawnFunc spawn_monster;
    ActorRecord *level_monster; /* MATCH: Both threshold arms supply the call argument in the branch delay slot. */

    distance = 0x100;
    if (dungeon_floor_flags & 0x10000000) {
        return;
    }
    if (g_dungeon_status.monster_count >= 0x20) {
        return;
    }

    attempt = 0;
    reference_object = &reference_tile_object;
    mode = (s16)spawn_mode;
    fixed_entry_offset = (mode - 2) * 2;

    for (; attempt < 0x10; ++attempt) {
        select_dungeon_spawn_tile(&tile_x, &tile_y);
        if ((s16)find_active_rect_containing_point(tile_x, tile_y) < 0) {
            continue;
        }

        if (mode == 0) {
            dx = abs(reference_object->tile_x - tile_x);
            dy = abs(reference_object->tile_y - tile_y);
            distance = dx + dy;
        }
        if ((s16)distance < 0x21) {
            continue;
        }

        {
            s16 entry_offset;
            FloorMonsterSpawn *spawn_entry;

            entry_offset = (mode < 2) ?
                             ((generate_random_value() & 0xF) * 2) : fixed_entry_offset;
            {
                u8 **spawn_table_addr = &g_dungeon_status.monster_spawn_table;
                s32 signed_entry_offset = entry_offset;
                u8 *spawn_table = *spawn_table_addr;
                spawn_entry = (FloorMonsterSpawn *)(signed_entry_offset + (unsigned long)spawn_table);
            }
            raw_variant = spawn_entry->level;
            spawn_level = raw_variant;
            entity_spawn_variant_code = raw_variant;
            monster_type = spawn_entry->species;
        }

        if (monster_type == 0) {
            return;
        }
        resource_slot = (MonsterResourceSlot *)find_or_retain_sprite_resource_slot(monster_type, 1);
        if (resource_slot == 0) {
            continue;
        }

        spawn_height = sample_terrain_surface_height((tile_x << 6) | 0x20, (tile_y << 6) | 0x20, -0x400);
        spawn_monster = load_monster_code_module(monster_type, resource_slot, 1);
        monster = spawn_monster(0, tile_x, tile_y, (s16)spawn_height);
        if (monster == 0) {
            return;
        }

        retain_spawn_resource(monster_type, 1);
        init_monster_from_stats(monster, monster_type);
        monster->town_monster_slot = generate_random_value();
        monster->ai_mode = 0;

        if (mode >= 2) {
            SpriteFrameState *owner = NODE_HEADER(monster)->sprite;
            update_map_cell_flags_with_item_limit(owner->tile_x, owner->tile_y, 0x3000);
            detach_record_and_update_slot_state(monster);
            unlink_entity_node((struct EntityLinkNode *)monster);
            NODE_HEADER(monster)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }

        limits = level_experience_table;
        monster->experience = limits[spawn_level];
        next_limits = limits + 1;
        if ((u32)monster->experience >= next_limits[monster->level]) {
            u32 *level_thresholds;
            u32 next_level_exp;
            level_thresholds = next_limits;
            do {
                /*
                 * BUG: second-tower spawn groups can request level 100 on floor 99. At level 99,
                 * raise_entity_level stops changing the monster, so this loop never exits.
                 * Found and documented by the Azure Dreams community
                 * (adrando.com/guide/bugs.html).
                 */
                raise_entity_level(monster, 0);
                next_level_exp = level_thresholds[monster->level];
            } while ((u32)monster->experience >= next_level_exp);
        }
        level_monster = monster;
        if (level_monster->carried_item.kind != 0) {
            return;
        }
        *(s32 *)&monster->carried_item = select_random_eligible_item_entry(monster);
        return;
    }
}
