/* Select the player's direction frames by sprite mode and show the frame for the camera angle and facing. */
#include "town/player/sprite_frames_by_mode_and_view_angle.h"
#include "town/player.h"
#include "engine/graphics.h"

/* If the player's sprite mode has direction frames, store them and show the frame for the current facing. */
void dispatch_selected_entry_if_nonzero(u8 **entries, TownPlayerRecord *player, SpriteFrameState *sprite) {
    if (entries[player->sprite_mode] != NULL) {
        set_sprite_mode_direction_frames(entries, player, sprite);
    }
}

/*
 * Selects a sprite frame through the view-relative angle sector and adds two divided by
 * animation_tick_scale to the sprite's frame_ticks.
 */
void set_sprite_frame_by_view_angle(u8 *sourceBytes, s32 facing, SpriteFrameState *sprite) {
    s32 offset;

    offset = view_relative_angle_sector(facing);
    set_sprite_animation_frame(sprite, sourceBytes[offset], 0, 0);
    sprite->frame_ticks += 2 / animation_tick_scale;
}

/* Stores the direction frames and selects the frame using the facing angle. */
void store_entry_and_set_frame(u8 *frames, TownPlayerRecord *player, SpriteFrameState *sprite) {
    player->direction_frames = frames;
    set_sprite_frame_by_view_angle(frames, player->facing, sprite);
}

/* Keeps the direction frames of the current sprite mode and shows the frame for the player's facing; does nothing if
 * the mode has none. */
void set_sprite_mode_direction_frames(u8 **entries, TownPlayerRecord *selector, SpriteFrameState *sprite) {
    u8 *frames = entries[selector->sprite_mode];
    if (frames != NULL) {
        store_entry_and_set_frame(frames, selector, sprite);
    }
}
