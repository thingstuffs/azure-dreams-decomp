/* Puts a callback into the sprite commands that have flag bit 0x20 set, then clears pending_sprite_part_commands. */
#include "town/player/pending_record_values_g00577.h"
#include "town/player.h"

/* Looks up a table value using the signed low 16 bits of the index. */
AnimationFrameEntry *get_player_sprite_group_entries(s32 index) {
    SpriteFrameGroup *table = (*reference_tile_object.animation_resource)->parts.list.groups;
    index = (s16)index;
    return table[index].entries;
}

/* Walks active records and installs the callback in each command carrying flag 0x20. */
void set_flagged_sprite_part_callbacks(AnimationFrameEntry *records, SpritePartCallback callback)
{
    s32 entryIndex;
    s32 lastEntryFlag;

    s32 i;

    for (i = 0; records[i].duration != 0; i++) {
        entryIndex = 0;
        do {
            /* BYTES: the callback flag is tested in the whole first word; tested as the member it is loaded as a byte. */
            if (*(u32 *)&records[i].source.commands[entryIndex].flags & 0x20) {
                records[i].source.commands[entryIndex].data.callback = callback;
            }
            lastEntryFlag = records[i].source.commands[entryIndex].flags & SPRITE_PART_LAST;
            entryIndex++;
        } while (!lastEntryFlag);
    }
}

/* Set the callback on the flagged sprite commands of the player sprite group picked by the low byte of index,
 * then clear pending_sprite_part_commands. */
void set_player_sprite_group_callback(s32 index, SpritePartCallback callback) {
    SpritePartCommand **pending_state;
    set_flagged_sprite_part_callbacks(get_player_sprite_group_entries(index & 0xFF), callback);
    pending_state = pending_sprite_part_commands;
    *pending_state = 0;
}

/* Sets the callback on every flagged part of one loaded town sprite group and clears pending_sprite_part_commands. */
void set_town_sprite_group_callback(s32 index, SpritePartCallback callback) {
    s32 group_index = (s16)index;
    SpriteFrameGroup *entries;
    entries = (*loaded_town_sprite_bundle_slots[0])->parts.list.groups;

    set_flagged_sprite_part_callbacks(entries[group_index].entries, callback);
    pending_sprite_part_commands[0] = 0;
}
