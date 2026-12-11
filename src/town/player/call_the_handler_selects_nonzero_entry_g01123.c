/* Call the handler selects nonzero entry g01123.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_80097264, CL:town/func_80097300.
 */
#include "town/player/call_the_handler_selects_nonzero_entry_g01123.h"
#include "town/player.h"
#include "engine/graphics.h"

/* Call the handler when the record selects a nonzero entry. */
void dispatch_selected_entry_if_nonzero(s32 *entries, TownPlayerRecord *record, SpriteFrameState *sprite) {
    if (entries[record->sprite_mode] != 0) {
        forward_selected_entry_value(entries, record, sprite);
    }
}

/*
 * Selects a sprite frame through the view-relative angle sector and adds two divided by
 * animation_tick_scale to the sprite's frame_ticks.
 */
void set_sprite_frame_by_view_angle(u8 *sourceBytes, s32 selection, SpriteFrameState *sprite) {
    s32 offset;

    offset = view_relative_angle_sector(selection);
    set_sprite_animation_frame(sprite, *(sourceBytes + offset), 0, 0);
    sprite->frame_ticks = sprite->frame_ticks + (2 / (s32)animation_tick_scale);
}

/* Stores the value in the record and forwards it with unk_10 to set_sprite_frame_by_view_angle. */
void store_entry_and_set_frame(s32 value, TownPlayerRecord *record, SpriteFrameState *sprite) {
    u8 *frames = (u8 *)value;

    record->direction_frames = frames;
    set_sprite_frame_by_view_angle(frames, record->facing, sprite);
}

/* Passes the selected nonzero table value to store_entry_and_set_frame. */
void forward_selected_entry_value(s32 *values, TownPlayerRecord *selector, SpriteFrameState *sprite) {
    s32 value = values[selector->sprite_mode];
    if (value != 0) {
        store_entry_and_set_frame(value, selector, sprite);
    }
}
