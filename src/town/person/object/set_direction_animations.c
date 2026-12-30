#include "common.h"

#include "town/system/sprite_animation_hold_and_frame_selection.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/system.h"

/* Store and count the null-terminated direction animations, select the sprite frame for the current heading and
 * reset the frame timer. */
void set_direction_animations(TownObjectRecord *object, SpriteFrameState *sprite, TownAnimationSource *entries) {
    TownAnimationSource *entry_end;
    s16 entry_count;
    s32 sector;

    entry_end = entries;
    object->direction_animations = entry_end;
    entry_count = 0;
    while (entry_end->group != 0) {
        entry_end++;
        entry_count++;
    }
    object->direction_count = entry_count;
    sector = quantize_heading_to_sector(object->heading, entry_count);
    clear_animation_hold_and_select_sprite_frame(object, sprite, object->direction_animations[sector], 0);
    sprite->frame_ticks = 0;
}
