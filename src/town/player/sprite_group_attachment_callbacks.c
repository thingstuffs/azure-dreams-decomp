/* Install callbacks on sprite commands with SPRITE_PART_CALLBACK and clear the first pending command pointer. */
#include "town/player/sprite_group_attachment_callbacks.h"
#include "town/player.h"

/* Looks up a table value using the signed low 16 bits of the index. */
AnimationFrameEntry *get_player_sprite_group_entries(s32 index) {
    SpriteFrameGroup *table = (*reference_tile_object.animation_resource)->parts.list.groups;
    index = (s16)index;
    return table[index].entries;
}

/* Walks active records and installs the callback in each command with SPRITE_PART_CALLBACK. */
void set_flagged_sprite_part_callbacks(AnimationFrameEntry *records, SpritePartCallback callback) {
    s32 entryIndex;
    s32 lastEntryFlag;

    s32 i;

    for (i = 0; records[i].duration != 0; i++) {
        entryIndex = 0;
        do {
            /* BYTES: the callback flag is tested in the whole first word; tested as the member it is loaded as a byte. */
            if (*(u32 *)&records[i].source.commands[entryIndex].flags & SPRITE_PART_CALLBACK) {
                records[i].source.commands[entryIndex].data.callback = callback;
            }
            lastEntryFlag = records[i].source.commands[entryIndex].flags & SPRITE_PART_LAST;
            entryIndex++;
        } while (!lastEntryFlag);
    }
}

/* Use the low byte of the index to pick the player sprite group, set callbacks on its flagged commands and clear
 * pending_sprite_part_commands[0]. */
void set_player_sprite_group_callback(s32 index, SpritePartCallback callback) {
    SpritePartCommand **pending_state;
    set_flagged_sprite_part_callbacks(get_player_sprite_group_entries(index & 0xFF), callback);
    pending_state = pending_sprite_part_commands;
    *pending_state = NULL;
}

/* Set the callback on flagged parts in the selected town sprite group and clear pending_sprite_part_commands[0]. */
void set_town_sprite_group_callback(s32 index, SpritePartCallback callback) {
    s32 group_index = (s16)index;
    SpriteFrameGroup *entries;
    entries = (*loaded_town_sprite_bundle_slots[0])->parts.list.groups;

    set_flagged_sprite_part_callbacks(entries[group_index].entries, callback);
    pending_sprite_part_commands[0] = NULL;
}
