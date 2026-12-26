#include "common.h"
#include "slus/runtime_directory.h"
#include "engine/graphics.h"
#include "shared/sprite_frame_state.h"

/* Dispatch entries and cursor to a handler selected by state flags and global mode. */
void upload_entry_textures(SpriteFrameState *sprite)
{
    if (sprite->flags & SPRITE_DOUBLE_OFFSETS) {
        upload_eligible_entries_by_mode(sprite->source, sprite->animation_resource);
    } else if (runtime_dispatch_mode_alias[0] == SCENE_CATEGORY_TOWN) {
        upload_entry_textures_narrow(sprite->source, sprite->animation_resource);
    } else {
        upload_entry_textures_wide(sprite->source, sprite->animation_resource);
    }
}
