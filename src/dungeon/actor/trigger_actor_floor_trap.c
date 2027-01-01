#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"

/* Springs a still hidden trap at the actor's tile, revealing it unless it stays hidden. Returns 1 if none, else the
 * trap's result. */
s32 trigger_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *actor) {
    s16 entry_index;
    DungeonItemEntry *entries;
    DungeonItemEntry *entry;
    u8 entry_flags;
    s32 result;

    entry_index = find_floor_object_at_tile_and_height(sprite->tile_x, sprite->tile_y, actor->creature.ground_height);
    if (entry_index < 0) {
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    entries = floor_objects;
    entry = entries + entry_index;
    entry_flags = entry->flags;
    if ((entry_flags & TRAP_HIDDEN) == 0) {
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    if ((entry_flags & TRAP_STAYS_HIDDEN) == 0) {
        entry->flags = entry_flags & ~TRAP_HIDDEN;
    }
    result = run_floor_trap_effect(entry->subtype, actor, entry_index, TRAP_TRIGGER_BY_STEP);
    if (result == TRAP_RESULT_PENDING) {
        return TRAP_RESULT_PENDING;
    }
    return (s16)result;
}
