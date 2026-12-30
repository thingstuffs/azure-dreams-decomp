#include "common.h"
#include "dungeon/player.h"
#include "shared/dungeon_item_entries.h"

/* Reveals the player's triggered trap unless TRAP_STAYS_HIDDEN keeps it hidden. Returns 0 if the trap was hidden,
 * else 1. */
s32 reveal_triggered_trap(PlayerRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite,
                          ActorRecord *unused_target) {
    s32 slot;
    DungeonItemEntry *entry;
    s32 no_hidden_trap;
    DungeonItemEntry *base;
    u8 flags;

    slot = actor->trap_index;
    no_hidden_trap = 1;
    if (slot >= 0) {
        base = floor_objects;

        entry = base + slot;

        flags = entry->flags;
        if (!(flags & TRAP_HIDDEN)) {
            return 1;
        }
        if (flags & TRAP_STAYS_HIDDEN) {
            no_hidden_trap = 0;
            return no_hidden_trap;
        }
        entry->flags = flags & ~TRAP_HIDDEN;
        no_hidden_trap = 0;
    }

    return no_hidden_trap;
}
