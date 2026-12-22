#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "engine/sprite.h"
#include "slus/data.h"

/* Registers the entry in a nonzero one-based slot and dispatches in mode 2, or mode 3 for slot zero. */
void register_sprite_slot(SpriteFrameState *sprite, s32 index) {
    if (index != 0) {
        index--;
        sprite_resource_pointer_slots[index] = sprite;
        process_sprite_scroll_and_texture_uploads(sprite->source, sprite->animation_resource, 2);
    } else {
        process_sprite_scroll_and_texture_uploads(sprite->source, sprite->animation_resource, 3);
    }
}
