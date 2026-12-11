#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/animation_views.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "slus/animation_tick_data.h"

/* Entry struct pointed to by S_80047784.unk00; only the leading u16 field is
 * accessed by this function. */

/* Object shared with select_indirect_table_entry (its first parameter). */

/* Select a table entry, set its rate, clear flags 0x6000, and update the object. */
void select_sprite_entry(void *object_data, s16 table_index, s16 entry_index)
{
    SpriteFrameState *object = object_data;
    select_indirect_table_entry(object, table_index, entry_index);
    object->frame_ticks = (*(AnimationFrameEntry **)&object->frame_entry)->value / animation_tick_scale;
    object->flags &= 0x9FFF;
    upload_entry_textures(object);
}
