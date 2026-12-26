/* fallback handler position. */
#include "town/player/fallback_handler_position_g00541.h"
#include "town/player.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"
#include "town/player/record.h"
#include "shared/sprite_frame_state.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/direction.h"

/*
 * Computes and publishes a position offset for a matching primary key, requiring a second key
 * match for invoke_object_state_callback. Clears town_overlap_origin when neither key list
 * matches.
 */
void dispatch_fallback_position(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite)
{
    void **key_cursor;
    void **match_cursor;
    void *entry_key;

    key_cursor = fallback_position_action_callbacks;
    if (*key_cursor != 0) {
        do {
            entry_key = player->action_callback;
            if (entry_key == *key_cursor) {
                if (entry_key == invoke_object_state_callback) {
                    match_cursor = fallback_position_sub_callbacks;
                    if (*match_cursor != 0) {
                        do {
                            if (player->sub_callback == *match_cursor++) {
                                compute_fallback_position_offset(player, position, sprite);
                                return;
                            }
                        } while (*match_cursor != 0);
                    }
                } else {
                    compute_fallback_position_offset(player, position, sprite);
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
void compute_fallback_position_offset(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    SpritePartCommand *attachment;
    s32 angle;
    s32 x;
    s32 y;
    s32 height;

    attachment = find_flagged_record_by_id(
        lookup_entry_by_byte_index(sprite, player->direction_frames, 4), 0);
    if (attachment != 0) {
        angle = ((u16)player->facing - 3 * ANGLE_QUARTER_TURN) & ANGLE_MASK;
        x = (attachment->offset_x * rcos(angle)) << 5;
        y = (-attachment->offset_x * rsin(angle)) << 5;
        height = attachment->offset_y;
        town_overlap_origin = &computed_position;
        computed_position.x = town_fallback_origin.x + position->x.v + x;
        computed_position.y = town_fallback_origin.y + position->y.v + y;
        height <<= 17;
        computed_position.z = town_fallback_origin.z + position->z.v + height;
        return;
    }
    town_overlap_origin = 0;
}

/* Passes an indexed byte and the object's signed field to get_nested_table_entry_data. */
void *lookup_entry_by_byte_index(SpriteFrameState *sprite, u8 *direction_frames, s32 index) {
    return get_nested_table_entry_data(sprite, direction_frames[index], sprite->frame_index, 0);
}

/* Return the source of the indexed frame entry of a frame group in the sprite's bundle. */
void *get_nested_table_entry_data(SpriteFrameState *sprite, s32 row_index, s32 entry_index, s32 unused) {
    SpriteBundle **bundle = sprite->animation_resource;
    SpriteFrameGroup *rows = (*bundle)->parts.list.groups;
    AnimationFrameEntry *entries = rows[(s16)row_index].entries;
    entries += (s16)entry_index;
    return entries->source.commands;
}
