#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/effect/shade.h"

#include "dungeon/effect/screen.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "shared/actor_property_flags.h"

/* Unless a mirror or shield of the target catches the spell, tries to give the target a Wind Mirror for 2 plus a
 * quarter of the low byte of the value. */
void try_apply_wind_mirror_status(ActorRecord *target, s32 packedValue, ActorRecord *source) {
    u8 savedPackedValue = packedValue;
    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WIND, source) == 0) {
        u32 lowByteQuarter = savedPackedValue;
        lowByteQuarter >>= 2;
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success loses its message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(target, STATUS_WIND_MIRROR, lowByteQuarter + 2) << 16) != 0) {
            display_message_after_actor_name(target, wind_mirror_status_message);
        }
    }
}
