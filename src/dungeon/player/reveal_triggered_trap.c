#include "common.h"
#include "dungeon/player.h"
#include "shared/dungeon_item_entries.h"


/* Clears a triggered trap's hidden bit unless bit 0x40 protects it, returning 0 when it was hidden. */
s32 reveal_triggered_trap(PlayerRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *unused_target) {
    s32 slot;
    DungeonItemEntry *entry;
    s32 result;
    DungeonItemEntry *base;
    u8 flags;

    slot = actor->trap_index;
    result = 1;
    if (slot >= 0) {
        base = floor_objects;

        entry = base + slot;

        flags = entry->flags;
        if (!(flags & TRAP_HIDDEN)) {
            return 1;
        }
        if (flags & TRAP_STAYS_HIDDEN) {
            result = 0;
            return result;
        }
        entry->flags = flags & ~TRAP_HIDDEN;
        result = 0;
    }

    return result;
}
