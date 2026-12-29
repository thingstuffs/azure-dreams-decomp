#include "common.h"
#include "sdk/libgte.h"
#include "engine/resource.h"
#include "shared/entity.h"
#include "town/player.h"

/* Add a directional step to the vector and scale it down if it exceeds the length limit. */
void accelerate_toward_angle_capped(s16 angle, s32 max_length, ObjectPosition *vector) {
    s32 step_x;
    s32 step_y;
    s32 length;

    step_x = rsin(angle) << 6;
    step_y = rcos(angle) << 6;
    vector->velocity_x.v += step_x;
    vector->velocity_y.v += step_y;
    length = estimate_vector_length(vector->velocity_x.v, vector->velocity_y.v);
    if (max_length < length) {
        vector->velocity_x.v = vector->velocity_x.v / ((length + 0xFFF) / 0x1000) * (max_length / 0x1000);
        vector->velocity_y.v = vector->velocity_y.v / ((length + 0xFFF) / 0x1000) * (max_length / 0x1000);
    }
}
