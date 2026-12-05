#include "script_symbols.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/menu.h"

#include "engine/object/test_resident_bitmap_bit_api.h"                         /* extern */

/* Reset the object counter and select its next state when check 0x99 succeeds. */
void start_effect_when_bookshelf_fell(TownObjectRecord *object) {
    if (test_resident_bitmap_bit(F_bookshelf_fall) != 0) {
        object->unk_90 = 0;
        object->state_callback.as_pm = &advance_effect_ramp_and_spawn_pair;
    }
}
