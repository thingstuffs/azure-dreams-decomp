#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/animation_views.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "slus/animation_tick_data.h"

/* Select a table entry, set its rate, clear flags 0x6000, and update the object. */
void select_sprite_entry(void *object_data, s16 table_index, s16 entry_index)
{
    SpriteFrameState *object = object_data;
    AnimationFrameEntry *frame;
    select_indirect_table_entry(object, table_index, entry_index);
    frame = object->frame_entry;
    object->frame_ticks = frame->value / animation_tick_scale;
    object->flags &= ~SPRITE_ANIM_DONE;
    upload_entry_textures(object);
}
