#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/effect/shade.h"

#include "dungeon/effect/screen.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "shared/actor_property_flags.h"

/* Conditionally apply D_800E1D28 to the target after checking a scaled low-byte value. */
void apply_conditional_target_effect(ActorRecord *target, s32 packedValue, ActorRecord *source) {
    u8 savedPackedValue = packedValue;
    if (try_trigger_target_record_effect(target, ACTOR_ELEMENT_WIND, source) == 0) {
        u32 lowByteQuarter = savedPackedValue;
        lowByteQuarter >>= 2;
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success loses its message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(target, STATUS_WIND_MIRROR, lowByteQuarter + 2) << 16) != 0) {
            adjust_source_value_and_finalize(target, conditional_status_message);
        }
    }
}
