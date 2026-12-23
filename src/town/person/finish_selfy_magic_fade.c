#include "town/person/effects.h"
#include "town/person_callbacks_api.h"
#include "script_symbols.h"
#include "common.h"
#include "engine/object.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"


// Decrements the countdown and resets the state and color when it expires.
void finish_selfi_magic_fade(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *sprite) {
    if (--object->timer <= 0) {
        set_resident_bitmap_bit(F_selfy_magic_trg);
        object->handler = &D_800CC524;
        object->timer = 0xA;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    }
}
