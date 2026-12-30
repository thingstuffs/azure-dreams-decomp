#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

/* Offsets the texture page and palette words of unprocessed kind-2 part chains and marks them processed. */
void offset_sprite_part_chains(SpritePartList *entries, u16 flagged_tpage_offset, u16 clut_offset, u16 tpage_offset) {
    AnimationFrameEntry *entry;
    SpritePartCommand *part;

    for (entry = sprite_list_frame_entries(entries); entry < entries->listEnd.entry; entry++) {
        if (entry->kind == ANIM_ENTRY_PARTS) {
            part = entry->source.commands;
            if (!(part->flags & SPRITE_PART_CHANGED)) {
                part->flags |= SPRITE_PART_CHANGED;
                do {
                    if (part->flags & SPRITE_PART_OTHER_PAGE) {
                        part->tpage += flagged_tpage_offset;
                    } else {
                        part->tpage += tpage_offset;
                    }
                    if (!(part->flags & SPRITE_PART_CALLBACK)) {
                        part->clut += clut_offset;
                    }
                } while (!((part++)->flags & SPRITE_PART_LAST));
            }
        }
    }
}
