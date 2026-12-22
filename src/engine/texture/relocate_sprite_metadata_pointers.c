#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"

/* Relocates a sprite bundle's embedded and list pointers after it moves (its anchor differs from its address):
 * adds the byte delta to each and records the new anchor; returns the delta, zero if it had not moved. */
s32 relocate_sprite_metadata_pointers(SpriteBundle *bundle)
{
    s32 delta;
    s32 entry_index;
    s32 *cursor;

    delta = 0;
    if (bundle != bundle->anchor) {
        u8 *list = (u8 *)bundle->parts.list;
        delta = (s32)bundle - (s32)bundle->anchor;
        bundle->anchor = bundle;
        /* These addresses can still be file offsets until they are adjusted here. */
        bundle->parts.list = (AnimationFrameEntry **)(list + delta);
        bundle->parts.listEnd = (SpritePartListEntry *)((u8 *)bundle->parts.listEnd + delta);
        bundle->image_data += delta;
        bundle->word_14 += delta;
        bundle->payload_offset += delta;
        cursor = (s32 *)bundle->parts.list;
        for (entry_index = 0; entry_index < bundle->parts.index; entry_index++) {
            *cursor++ += delta;
        }
        for (; (u32)cursor < (u32)bundle->parts.listEnd; cursor += 2) {
            cursor[1] += delta;
        }
    }
    return delta;
}
