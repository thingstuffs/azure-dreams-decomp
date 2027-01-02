#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/sprite.h"
#include "engine/texture.h"
#include "slus/data.h"

/* Dispatches each occupied slot in mode 1 and clears it. */
void flush_pending_sprite_uploads(void) {
    SpriteFrameState **slot = sprite_resource_pointer_slots;
    s32 slots_left;

    for (slots_left = 4; slots_left > 0; slots_left--, slot++) {
        SpriteFrameState *sprite = *slot;
        if (sprite != NULL) {
            assign_and_upload_sprite_tiles(sprite->source, sprite->animation_resource, SPRITE_TILE_UPLOAD);
            *slot = NULL;
        }
    }
}
