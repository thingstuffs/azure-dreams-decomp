#include "common.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"



/* Process the actor's matching entry if enabled, clearing its enable bit unless retained. */
s32 trigger_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *actor)
{
    s16 entry_index;
    DungeonItemEntry *entries;
    DungeonItemEntry *entry;
    u8 entry_flags;
    s32 result;

    entry_index = (s16)find_entry_at_tile_coordinates(sprite->tile_x, sprite->tile_y, actor->ground_height);
    if (entry_index < 0) {
        return 1;
    }
    entries = floor_objects;
    entry = entries + entry_index;
    entry_flags = entry->flags;
    if ((entry_flags & 0x80) == 0) {
        return 1;
    }
    if ((entry_flags & 0x40) == 0) {
        entry->flags = entry_flags & 0x7F;
    }
    result = call_slot_handler_and_update_status(entry->subtype, actor, entry_index, 0);
    if (result == 0) {
        return 0;
    }
    return (s16)result;
}
