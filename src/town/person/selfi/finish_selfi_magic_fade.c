#include "town/person/effects.h"
#include "town/person_callbacks_api.h"
#include "script_symbols.h"
#include "common.h"
#include "engine/object.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"

// Counts down, then sets F_selfy_magic_trg, restores the neutral colour and starts the scale animation.
void finish_selfi_magic_fade(TownObjectRecord *object, struct ObjectPosition *unused_position,
                             SpriteFrameState *sprite) {
    if (--object->timer <= 0) {
        set_resident_bitmap_bit(F_selfy_magic_trg);
        object->handler = animate_scale_and_restore;
        object->timer = 10;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    }
}
