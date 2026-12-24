#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/item/state.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

/* Updates and returns the state flag using a source index and two thresholds. */
s32 update_actor_proximity_flag(SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result) {
    u32 flags = actor->flags1C;
    s8 source_index;

    if (flags & ACTOR_PLAYER_AWARE) {
        if (flags & ACTOR_BLIND) {
            actor->flags1C = flags & ~ACTOR_PLAYER_AWARE;
            actor->target_tile_x = actor->target_tile_y = 0;
            *result = -1;
            return (actor->flags1C >> 17) & 1;
        }
        source_index = sprite->room_index;
        if (source_index < 0 || source_index != reference_tile_object.room_index) {
            if ((get_tile_chebyshev_distance(&reference_tile_object, sprite) << 16) >= (upper_limit << 16)) {
                actor->target_tile_x = actor->target_tile_y = 0;
                actor->flags1C &= ~ACTOR_PLAYER_AWARE;
                *result = -1;
                return (actor->flags1C >> 17) & 1;
            }
        }
        return (actor->flags1C >> 17) & 1;
    }
    if (!(flags & ACTOR_BLIND)) {
        source_index = sprite->room_index;
        if ((source_index >= 0 && source_index == reference_tile_object.room_index)
            || (get_tile_chebyshev_distance(&reference_tile_object, sprite) << 16) < (lower_limit << 16))
            actor->flags1C |= ACTOR_PLAYER_AWARE;
    }
    return (actor->flags1C >> 17) & 1;
}
