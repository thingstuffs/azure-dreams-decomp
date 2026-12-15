/* Call the handler selects nonzero entry g01123.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_80097264, CL:town/func_80097300.
 */
#include "town/player/call_the_handler_selects_nonzero_entry_g01123.h"
#include "town/player.h"
#include "engine/graphics.h"

/* Call the handler when the record selects a nonzero entry. */
void dispatch_selected_entry_if_nonzero(u8 **entries, TownPlayerRecord *record, SpriteFrameState *sprite) {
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

/* Stores the direction frames and selects the frame using the facing angle. */
void store_entry_and_set_frame(u8 *frames, TownPlayerRecord *record, SpriteFrameState *sprite) {
    record->direction_frames = frames;
    set_sprite_frame_by_view_angle(frames, record->facing, sprite);
}

/* Passes the selected nonzero table value to store_entry_and_set_frame. */
void forward_selected_entry_value(u8 **values, TownPlayerRecord *selector, SpriteFrameState *sprite) {
    u8 *frames = values[selector->sprite_mode];
    if (frames != 0) {
        store_entry_and_set_frame(frames, selector, sprite);
    }
}
