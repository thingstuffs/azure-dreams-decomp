/* fallback handler position. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800991C4, CL:town/func_800992D0, CL:town/func_800992FC. */
#include "town/player/fallback_handler_position_g00541.h"
#include "town/player.h"
#include "engine/graphics.h"
#include "engine/graphics/sprite_attachments.h"
#include "town/player/record.h"
#include "shared/sprite_frame_state.h"

/*
 * Computes and publishes a position offset for a matching primary key, requiring a second key
 * match for invoke_object_state_callback. Clears town_overlap_origin when neither key list
 * matches.
 */
void dispatch_fallback_position(TownPlayerRecord *entry, ObjectPosition *forwarded_a, SpriteFrameState *sprite)
{
    void **key_cursor;
    void **match_cursor;
    void *entry_key;

    key_cursor = fallback_position_action_callbacks;
    if (*key_cursor != 0) {
        do {
            entry_key = entry->action_callback;
            if (entry_key == *key_cursor) {
                if (entry_key == invoke_object_state_callback) {
                    match_cursor = fallback_position_sub_callbacks;
                    if (*match_cursor != 0) {
                        do {
                            if (entry->sub_callback == *match_cursor++) {
                                compute_fallback_position_offset(entry, forwarded_a, sprite);
                                return;
                            }
                        } while (*match_cursor != 0);
                    }
                } else {
                    compute_fallback_position_offset(entry, forwarded_a, sprite);
                    return;
                }
            }
            key_cursor++;
        } while (*key_cursor != 0);
    }
    clear_town_overlap_origin();
}

/* Clears town_overlap_origin. */
void clear_town_overlap_origin(void) {
    town_overlap_origin = 0;
}

/*
 * Rotates the attachment point's horizontal offset and uses its vertical offset as height.
 * Publishes the result relative to town_fallback_origin and the supplied vector. Clears the
 * published pointer when no record is found.
 */
void compute_fallback_position_offset(TownPlayerRecord *object, ObjectPosition *offset, SpriteFrameState *sprite) {
    SpriteAttachmentEntry *attachment;
    s32 angle;
    s32 x;
    s32 y;
    s32 height;

    attachment = find_flagged_record_by_id(
        lookup_entry_by_byte_index(sprite, object->direction_frames, 4), 0);
    if (attachment != 0) {
        angle = ((u16)object->facing - 0xC00) & 0xFFF;
        x = (attachment->offset_x * rcos(angle)) << 5;
        y = (-attachment->offset_x * rsin(angle)) << 5;
        height = attachment->offset_y;
        town_overlap_origin = &computed_position;
        computed_position.x = town_fallback_origin.x + offset->x.v + x;
        computed_position.y = town_fallback_origin.y + offset->y.v + y;
        height <<= 17;
        computed_position.z = town_fallback_origin.z + offset->z.v + height;
        return;
    }
    town_overlap_origin = 0;
}

/* Passes an indexed byte and the object's signed field to get_nested_table_entry_data. */
void *lookup_entry_by_byte_index(SpriteFrameState *object, u8 *values, s32 index) {
    return get_nested_table_entry_data(object, values[index], object->frame_index, 0);
}

/* Return the second word of an indexed entry in the record's nested table. */
void *get_nested_table_entry_data(SpriteFrameState *record, s32 row_index, s32 entry_index, s32 unused) {
    typedef struct {
        s32 unk_00;
        void *data;
    } ResourceEntry;
    ResourceEntry ****table_handle = (ResourceEntry ****)(unsigned long)(u32)record->animation_resource;
    ResourceEntry **rows = **table_handle;
    ResourceEntry *entries = rows[(s16)row_index];
    entries += (s16)entry_index;
    return entries->data;
}
