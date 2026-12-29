#include "common.h"
#include "slus/runtime_directory.h"
#include "engine/graphics.h"
#include "shared/sprite_frame_state.h"

/* Upload the textures of the sprite's parts with the uploader that fits its offset width and the scene. */
void upload_entry_textures(SpriteFrameState *sprite)
{
    if (sprite->flags & SPRITE_DOUBLE_OFFSETS) {
        pack_sprite_textures_for_scene(sprite->source, sprite->animation_resource);
    } else if (runtime_dispatch_mode_alias[0] == SCENE_CATEGORY_TOWN) {
        upload_entry_textures_narrow(sprite->source, sprite->animation_resource);
    } else {
        upload_entry_textures_wide(sprite->source, sprite->animation_resource);
    }
}
