#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/level.h"
#include "dungeon/player/position.h"



/* Store the looked-up dungeon entry index if flag 0x80 is set, or report failure. */
s16 find_flagged_tile_entry(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 entry_index;
    s32 failed;

    entry_index = find_entry_at_tile_coordinates(
        sprite->tile_x,
        sprite->tile_y,
        actor->ground_height);
    player->trap_index = entry_index;

    if (entry_index < 0) {
        failed = 1;
    } else {
        if (floor_objects[entry_index].flags & TRAP_HIDDEN) {
            failed = 0;
        } else {
            player->trap_index = -1;
            failed = 1;
        }
    }
    return failed;
}
