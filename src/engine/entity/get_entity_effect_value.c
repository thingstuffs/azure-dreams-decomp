#include "common.h"
#include "shared/actor_status.h"
#include "engine/entity.h"

#include "shared/entity.h"

/* Returns an effect value, 0x100 for a zero-valued match, or a type-specific fallback. */
s16 get_entity_effect_value(ActorRecord *actor, s32 effect_id)
{
    s8 type = effect_id;
    s32 i;

    if (type != 0) {
        for (i = 3; i >= 0; i--) {
            if (actor->status[i].type == type) {
                s16 value = actor->status[i].value;

                if (value != 0) {
                    return value;
                }
                return 0x100;
            }
        }
    }

    if (type == 0xE) {
        return actor->hp < 1;
    } else if (type == 0xD && actor->flags14) {
        /* The status flags are read here, but both outcomes are zero. */
        return 0;
    } else {
        return 0;
    }
}
