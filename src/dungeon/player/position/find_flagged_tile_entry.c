#include "common.h"
#include "dungeon/level.h"
#include "dungeon/player/position.h"



/* Store the looked-up dungeon entry index if flag 0x80 is set, or report failure. */
s16 find_flagged_tile_entry(ActorRecord *body, ObjectPosition *unused, SpriteFrameState *sprite, ActorRecord *lookup_context) {
    s16 entry_index;
    s32 failed;

    entry_index = find_entry_at_tile_coordinates(
        *((u8 *)sprite + 0x24),
        *((u8 *)sprite + 0x25),
        lookup_context->ground_height);
    *(s16 *)((u8 *)body + 0x100) = entry_index;

    if (entry_index < 0) {
        failed = 1;
    } else {
        if (floor_objects[entry_index].flags & 0x80) {
            failed = 0;
        } else {
            *(s16 *)((u8 *)body + 0x100) = -1;
            failed = 1;
        }
    }
    return failed;
}
