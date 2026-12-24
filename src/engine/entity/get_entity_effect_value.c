#include "common.h"
#include "shared/actor_status.h"
#include "engine/entity.h"

#include "shared/entity.h"

/* Returns an effect value, 0x100 for a zero-valued match, or a type-specific fallback. */
s16 get_entity_effect_value(ActorRecord *actor, s32 effect_id)
{
    s16 result;
    s32 fallback_type;
    s32 effect_type = effect_id;
    s16 saved_id = effect_id;
    s32 effect_index;

    effect_type = (u32)effect_type << 24;
    effect_type >>= 24;
    if (effect_type != 0) {
        for (effect_index = 3; effect_index >= 0; effect_index--) {
            if (actor->status[effect_index].type == effect_type) {
                s16 effect_value = actor->status[effect_index].value;

                if (effect_value != 0) {
                    return effect_value;
                }
                return 0x100;
            }
        }
    }

    fallback_type = (s8)saved_id;
    if (fallback_type == 0xE) {
        result = actor->hp < 1;
    } else if (fallback_type == 0xD) {
        result = 0;
        fallback_type = *((volatile s32 *)&actor->flags14);
    } else {
        result = 0;
    }
    return result;
}
