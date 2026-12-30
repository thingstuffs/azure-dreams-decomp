#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/*
 * In each type-2 part list not yet marked changed, marks it and sets the low six bits of every part's texture page to
 * 14.
 */
void set_sprite_parts_texture_page(SpritePartList *entries) {
    SpritePartCommand *node;
    AnimationFrameEntry *entry;
    volatile u16 *tpage;
    u32 flags_or_page;

    for (entry = sprite_list_frame_entries(entries); entry < entries->listEnd.entry; entry++) {
        if (entry->kind == ANIM_ENTRY_PARTS) {
            node = entry->source.commands;
            flags_or_page = node->flags;
            if (!(flags_or_page & SPRITE_PART_CHANGED)) {
                node->flags = flags_or_page | SPRITE_PART_CHANGED;
                tpage = &node->tpage;
                do {
                    flags_or_page = (*tpage) & ~0x3F;
                    /* BYTES: the loop that runs once makes the add come before the second store, as in the original. */
                    do {
                        *tpage = flags_or_page;
                    } while (0);
                    *tpage = flags_or_page + 0xE;
                    tpage += sizeof(SpritePartCommand) / sizeof(*tpage);
                } while (!((node++)->flags & SPRITE_PART_LAST));
            }
        }
    }
}
