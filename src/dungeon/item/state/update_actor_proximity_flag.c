#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/item/state.h"
extern s16 get_tile_chebyshev_distance(void *, void *);

/* Updates and returns the state flag using a source index and two thresholds. */
s32 update_actor_proximity_flag(SpriteFrameState *source, ActorRecord *state, s32 lower_limit, s32 upper_limit, s8 *result) {
    u32 flags = state->flags1C;
    s8 source_index;

    if (flags & ACTOR_PLAYER_AWARE) {
        if (flags & ACTOR_BLIND) {
            state->flags1C = flags & ~ACTOR_PLAYER_AWARE;
            state->target_tile_y = 0;
            state->target_tile_x = 0;
            *result = -1;
            return (state->flags1C >> 17) & 1;
        }
        source_index = source->room_index;
        if (source_index < 0 || source_index != reference_tile_object.room_index) {
            if ((get_tile_chebyshev_distance(((&reference_tile_object)), source) << 16) >= (upper_limit << 16)) {
                state->target_tile_y = 0;
                state->target_tile_x = 0;
                state->flags1C &= ~ACTOR_PLAYER_AWARE;
                *result = -1;
                return (state->flags1C >> 17) & 1;
            }
        }
        return (state->flags1C >> 17) & 1;
    }
    if (!(flags & ACTOR_BLIND)) {
        source_index = source->room_index;
        if ((source_index >= 0 && source_index == reference_tile_object.room_index)
            || (get_tile_chebyshev_distance(((&reference_tile_object)), source) << 16) < (lower_limit << 16))
            state->flags1C |= ACTOR_PLAYER_AWARE;
    }
    return (state->flags1C >> 17) & 1;
}
