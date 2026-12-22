#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"

/* Relocates a sprite bundle's embedded and list pointers after it moves (its anchor differs from its address):
 * adds the byte delta to each and records the new anchor; returns the delta, zero if it had not moved. */
s32 relocate_sprite_metadata_pointers(void *object_addr)
{
    SpriteBundle *obj = object_addr;
    s32 delta;
    s32 entry_index;
    s32 *cursor;

    delta = 0;
    if (object_addr != obj->anchor) {
        u8 *list = obj->parts.list;
        delta = (s32)object_addr - (s32)obj->anchor;
        obj->anchor = object_addr;
        /* These addresses can still be file offsets until they are adjusted here. */
        obj->parts.list = list + delta;
        obj->parts.listEnd += delta;
        obj->image_data += delta;
        obj->word_14 += delta;
        obj->payload_offset += delta;
        cursor = obj->parts.list;
        for (entry_index = 0; entry_index < obj->parts.index; entry_index++) {
            *cursor++ += delta;
        }
        for (; (u32)cursor < (u32)obj->parts.listEnd; cursor += 2) {
            cursor[1] += delta;
        }
    }
    return delta;
}
