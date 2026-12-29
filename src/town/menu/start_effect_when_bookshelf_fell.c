#include "script_symbols.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/menu.h"

#include "engine/object/test_resident_bitmap_bit_api.h"

/* Once F_bookshelf_fall is set, zero the tipping speed and switch to advance_effect_ramp_and_spawn_pair. */
void start_effect_when_bookshelf_fell(TownObjectRecord *object) {
    if (test_resident_bitmap_bit(F_bookshelf_fall) != 0) {
        object->work_90 = 0;
        object->state_callback = &advance_effect_ramp_and_spawn_pair;
    }
}
