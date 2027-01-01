/* fallback handler position. */
#include "town/player/sprite_attachment_overlap_box.h"
#include "town/player.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"
#include "town/player/record.h"
#include "shared/sprite_frame_state.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/direction.h"

/* For listed player actions, places the attachment box at the sprite's attachment; one of those actions also needs a
 * listed sub-action. Clears the box when nothing matches or there is no attachment.
 */
void update_overlap_origin_for_player_action(TownPlayerRecord *player, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    void (**key_cursor)();
    void (**match_cursor)();
    void (*entry_key)();

    key_cursor = fallback_position_action_callbacks;
    if (*key_cursor != NULL) {
        do {
            entry_key = player->action_callback;
            if (entry_key == *key_cursor) {
                if (entry_key == invoke_object_state_callback) {
                    match_cursor = fallback_position_sub_callbacks;
                    if (*match_cursor != NULL) {
                        do {
                            if (player->sub_callback == *match_cursor++) {
                                set_overlap_origin_from_sprite_attachment(player, position, sprite);
                                return;
                            }
                        } while (*match_cursor != NULL);
                    }
                } else {
                    set_overlap_origin_from_sprite_attachment(player, position, sprite);
                    return;
                }
            }
            key_cursor++;
        } while (*key_cursor != NULL);
    }
    clear_town_overlap_origin();
}

/* Clears active_attachment_box. */
void clear_town_overlap_origin(void) {
    active_attachment_box = NULL;
}

/*
 * Rotates the attachment point's horizontal offset and uses its vertical offset as height.
 * Publishes the result relative to town_fallback_origin and the supplied vector. Clears the
 * published pointer when no record is found.
 */
void set_overlap_origin_from_sprite_attachment(TownPlayerRecord *player, ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    SpritePartCommand *attachment;
    s32 angle;
    s32 x;
    s32 y;
    s32 height;

    attachment = find_first_sprite_attachment_by_id(
        get_direction_frame_commands(sprite, player->direction_frames, 4), 0);
    if (attachment != NULL) {
        angle = ((u16)player->facing - 3 * ANGLE_QUARTER_TURN) & ANGLE_MASK;
        x = (attachment->offset_x * rcos(angle)) << 5;
        y = (-attachment->offset_x * rsin(angle)) << 5;
        height = attachment->offset_y;
        active_attachment_box = &attachment_overlap_box;
        attachment_overlap_box.x = town_fallback_origin.x + position->x.v + x;
        attachment_overlap_box.y = town_fallback_origin.y + position->y.v + y;
        height <<= 17;
        attachment_overlap_box.z = town_fallback_origin.z + position->z.v + height;
        return;
    }
    active_attachment_box = NULL;
}

/* Passes an indexed byte and the object's signed field to get_sprite_frame_commands. */
SpritePartCommand *get_direction_frame_commands(SpriteFrameState *sprite, u8 *direction_frames, s32 index) {
    return get_sprite_frame_commands(sprite, direction_frames[index], sprite->frame_index, 0);
}

/* Return the source of the indexed frame entry of a frame group in the sprite's bundle. */
SpritePartCommand *get_sprite_frame_commands(SpriteFrameState *sprite, s32 row_index, s32 entry_index, s32 unused) {
    SpriteBundle **bundle = sprite->animation_resource;
    SpriteFrameGroup *rows = (*bundle)->parts.list.groups;
    AnimationFrameEntry *entries = rows[(s16)row_index].entries;
    entries += (s16)entry_index;
    return entries->source.commands;
}
