#include "common.h"
#include "dungeon/player.h"

extern u8 floor_objects[];

/* Clears a triggered trap's hidden bit unless bit 0x40 protects it, returning 0 when it was hidden. */
s32 reveal_triggered_trap(PlayerRecord *actor, ObjectPosition *unused_position, struct TileObject *unused_sprite, ActorRecord *unused_target) {
    s32 slot;
    u8 *entry;
    s32 result;
    u8 *base;
    u8 flags;

    slot = actor->unk_100;
    result = 1;
    if (slot >= 0) {
        base = floor_objects;

        entry = base + slot * 4;

        flags = entry[3];
        if (!(flags & 0x80)) {
            return 1;
        }
        if (flags & 0x40) {
            result = 0;
            return result;
        }
        entry[3] = flags & 0x7F;
        result = 0;
    }

    return result;
}
