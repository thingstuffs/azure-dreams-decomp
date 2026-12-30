#include "common.h"
#include "shared/actor_status.h"
#include "engine/entity.h"

#include "shared/entity.h"
#include "shared/actor_status_ids.h"

/* Returns an effect value, 0x100 for a zero-valued match, or a type-specific fallback. */
s16 get_entity_effect_value(FamiliarRecord *creature, s32 effect_id) {
    s8 type = effect_id;
    s32 i;

    if (type != STATUS_NONE) {
        for (i = ACTOR_LAST_STATUS_SLOT; i >= 0; i--) {
            if (creature->status[i].type == type) {
                s16 value = creature->status[i].timer;

                if (value != 0) {
                    return value;
                }
                return 0x100;
            }
        }
    }

    if (type == STATUS_DEFEATED) {
        return creature->hp < 1;
    } else if (type == 0xD && creature->property_flags) {
        /* The property flags are read here, but both outcomes are zero. */
        return 0;
    } else {
        return 0;
    }
}
