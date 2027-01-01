/* Select a sprite frame and set its tick count. Direct source tables supply the ticks from their first entry. */
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/animation_views.h"
#include "shared/sprite_source.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "slus/animation_tick_data.h"
#include "slus.h"

/* Select the indexed sprite source, copy the first entry's tick count and clear SPRITE_ANIM_DONE. */
void select_sprite_source_entry(void *sprite_alias, void *entry_table, short index) {
    SpriteFrameState *sprite = sprite_alias;
    SpriteSourceEntry *frames = entry_table;
    SpriteSourceEntry *entry;

    sprite->frame_entry = frames + index;
    sprite->frame_index = index;
    sprite->frame_ticks = frames->frame_ticks;
    sprite->flags &= ~SPRITE_ANIM_DONE;
    entry = sprite->frame_entry;
    sprite->source = entry->source;
}

/* Start the sprite on an entry of an animation table: set the frame and its ticks, clear SPRITE_ANIM_DONE and upload
 * its textures. */
void select_sprite_entry(SpriteFrameState *sprite, s16 table_index, s16 entry_index) {
    AnimationFrameEntry *frame;
    set_sprite_group_frame(sprite, table_index, entry_index);
    frame = sprite->frame_entry;
    sprite->frame_ticks = frame->duration / animation_tick_scale;
    sprite->flags &= ~SPRITE_ANIM_DONE;
    upload_entry_textures(sprite);
}

/* Set SPRITE_DOUBLE_OFFSETS on the sprite, then select the sprite entry given by index and offset. */
void select_sprite_entry_with_double_offsets(SpriteFrameState *sprite, short index, short offset) {
    sprite->flags |= SPRITE_DOUBLE_OFFSETS;
    select_sprite_entry(sprite, index, offset);
}
