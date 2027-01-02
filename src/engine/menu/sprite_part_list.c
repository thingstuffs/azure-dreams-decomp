#include "slus.h"
#include "common.h"
#include "shared/sprite_part_command.h"
#include "engine/menu.h"

/* Returns the horizontal offset of the list's last display command plus 0x80, or zero for no list. */
s16 get_last_glyph_x(SpritePartTexture *entries) {
    s32 entry_count;

    if (entries == NULL) {
        return 0;
    }
    entry_count = count_sprite_part_commands(entries);
    return entries[entry_count - 1].offset_x + 0x80;
}

/* Count the display commands of a list through the first one whose flags have bit 0x80 set (the end of the list). */
int count_sprite_part_commands(SpritePartTexture *commands) {
    int count = 0;
    u8 flags;

    do {
        count++;
        flags = commands++->flags;
    } while (!(flags & SPRITE_PART_LAST));

    return count;
}
