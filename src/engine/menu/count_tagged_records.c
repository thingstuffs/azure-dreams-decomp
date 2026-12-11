#include "common.h"
#include "shared/sprite_part_command.h"

extern int count_tagged_records(SpritePartTexture *commands);

/* Returns the horizontal offset of the list's last display command plus 0x80, or zero for no list. */
s16 read_terminal_tagged_entry_value(SpritePartTexture *entries) {
    s32 entry_index;
    s8 entry_value;

    if (entries == 0) {
        return 0;
    }
    entry_index = count_tagged_records(entries);
    entry_value = entries[entry_index - 1].offset_x;
    return entry_value + 0x80;
}
