#include "engine/entity.h"
#include "dungeon/level/monster_spawn.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "dungeon/level/experience_data.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/monster_resource_slots.h"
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

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_property_flags.h"
#include "shared/item_ids.h"

/* FloorMonsterSpawn.species can mark an empty table entry. */
#define FLOOR_SPAWN_EMPTY 0 /* Skip this entry without loading or spawning a monster */

/* Modes 0 and 1 place a random monster of the spawn table and raise it to its level, mode 0 only away from the
 * player. From mode 2 on the monster of a fixed entry is made and removed at once. */
void spawn_floor_monster_from_table(s32 spawn_mode) {
    MonsterResourceSlot *resource_slot;
    ActorRecord *monster;
    s16 monster_type;
    s32 mode;
    s32 spawn_level;
    u8 raw_variant;
    s16 attempt;
    s16 distance;
    SpriteFrameState *reference_object;
    s32 fixed_entry_offset;
    s16 spawn_height;
    s32 dx;
    s32 dy;
    u8 tile_x;
    u8 tile_y;
    u32 *limits = NULL;
    u32 *next_limits;
    SpawnFunc spawn_monster;
    ActorRecord *level_monster; /* level_monster is a separate local because the original tests the carried item through it. */

    distance = 256;
    if (dungeon_floor_flags & FLOOR_NO_SPAWNS) {
        return;
    }
    if (g_dungeon_status.monster_count >= FLOOR_MONSTER_LIMIT) {
        return;
    }

    attempt = 0;
    reference_object = &reference_tile_object;
    mode = (s16)spawn_mode;
    fixed_entry_offset = (mode - FLOOR_SPAWN_FIXED_BASE) * sizeof(FloorMonsterSpawn);

    for (; attempt < 0x10; ++attempt) {
        FloorMonsterSpawn *spawn_table;
        s16 entry_offset;

        select_dungeon_spawn_tile(&tile_x, &tile_y);
        if ((s16)find_active_room_at_tile(tile_x, tile_y) < 0) {
            continue;
        }

        if (mode == FLOOR_SPAWN_TIMED) {
            dx = abs(reference_object->tile_x - tile_x);
            dy = abs(reference_object->tile_y - tile_y);
            distance = dx + dy;
        }
        if (distance < 33) {
            continue;
        }

        /* BYTES: The table place is kept in bytes, in a halfword; a plain index or a division by 2 gives other code. */
        entry_offset = (mode < FLOOR_SPAWN_FIXED_BASE)
                           ? ((generate_random_value() & FLOOR_SPAWN_INDEX_MASK) * sizeof(FloorMonsterSpawn))
                           : fixed_entry_offset;
        spawn_table = g_dungeon_status.monster_spawn_table;
        raw_variant = spawn_table[entry_offset / sizeof(FloorMonsterSpawn)].level;
        spawn_level = raw_variant;
        entity_spawn_variant_code = raw_variant;
        monster_type = spawn_table[entry_offset / sizeof(FloorMonsterSpawn)].species;

        if (monster_type == FLOOR_SPAWN_EMPTY) {
            return;
        }
        resource_slot = find_or_retain_sprite_resource_slot(monster_type, MONSTER_SLOT_FLOOR);
        if (resource_slot == NULL) {
            continue;
        }

        spawn_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y), TERRAIN_FROM_TOP);
        spawn_monster = load_monster_code_module(monster_type, resource_slot, MONSTER_MODULE_WAIT);
        monster = spawn_monster(MONSTER_SPAWN_WILD, tile_x, tile_y, spawn_height);
        if (monster == NULL) {
            return;
        }

        retain_spawn_resource(monster_type, MONSTER_SLOT_FLOOR);
        init_monster_from_stats(monster, monster_type);
        monster->creature.town_monster_slot = generate_random_value();
        monster->creature.ai_mode = FAMILIAR_USES_ALL;

        if (mode >= FLOOR_SPAWN_FIXED_BASE) {
            SpriteFrameState *sprite = NODE_HEADER(monster)->sprite;
            update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_OTHER_SIDE_COUNT_MASK);
            detach_record_and_update_slot_state(monster);
            unlink_entity_node(monster);
            NODE_MARK_REMOVE(monster);
            return;
        }

        limits = level_experience_table;
        monster->creature.experience = limits[spawn_level];
        next_limits = limits + 1;
        if ((u32)monster->creature.experience >= next_limits[monster->creature.level]) {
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
                raise_entity_level(monster, LEVEL_UP_NO_MESSAGE);
                next_level_exp = level_thresholds[monster->creature.level];
            } while ((u32)monster->creature.experience >= next_level_exp);
        }
        level_monster = monster;
        if (level_monster->creature.carried_item.kind != ITEM_KIND_NONE) {
            return;
        }
        *(s32 *)&monster->creature.carried_item = choose_water_medal_or_take_healing_herb(monster);
        return;
    }
}
