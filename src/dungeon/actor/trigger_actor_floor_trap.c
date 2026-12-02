#include "common.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"


typedef struct Ctx {
    /* 0x00 */ u8 pad0[0x88];
    /* 0x88 */ s16 unk88;
} Ctx;


/* Process the actor's matching entry if enabled, clearing its enable bit unless retained. */
s32 trigger_actor_floor_trap(SpriteFrameState *actor, ActorRecord *ctx)
{
    s16 entry_index;
    DungeonItemEntry *entries;
    DungeonItemEntry *entry;
    u8 entry_flags;
    s32 result;

    entry_index = (s16)find_entry_at_tile_coordinates(actor->tile_x, actor->tile_y, ctx->ground_height);
    if (entry_index < 0) {
        return 1;
    }
    entries = floor_objects;
    entry = entries + entry_index;
    entry_flags = entry->unk_03;
    if ((entry_flags & 0x80) == 0) {
        return 1;
    }
    if ((entry_flags & 0x40) == 0) {
        entry->unk_03 = entry_flags & 0x7F;
    }
    result = call_slot_handler_and_update_status(entry->unk_00, ctx, entry_index, 0);
    if (result == 0) {
        return 0;
    }
    return (s16)result;
}
