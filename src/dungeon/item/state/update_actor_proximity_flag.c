#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/item/state.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

/* Updates and returns whether a monster is aware of the player, going by blindness, a shared room and distance. */
s32 update_actor_proximity_flag(SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit,
                                s8 *route_room) {
    u32 flags = actor->creature.state_flags;
    s8 room_index;

    if (flags & ACTOR_PLAYER_AWARE) {
        if (flags & ACTOR_BLIND) {
            actor->creature.state_flags = flags & ~ACTOR_PLAYER_AWARE;
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            *route_room = ROUTE_ROOM_NONE;
            return (actor->creature.state_flags >> 17) & 1;
        }
        room_index = sprite->room_index;
        if (room_index < 0 || room_index != reference_tile_object.room_index) {
            if ((get_tile_chebyshev_distance(&reference_tile_object, sprite) << 16) >= (upper_limit << 16)) {
                actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
                actor->creature.state_flags &= ~ACTOR_PLAYER_AWARE;
                *route_room = ROUTE_ROOM_NONE;
                return (actor->creature.state_flags >> 17) & 1;
            }
        }
        return (actor->creature.state_flags >> 17) & 1;
    }
    if (!(flags & ACTOR_BLIND)) {
        room_index = sprite->room_index;
        if ((room_index >= 0 && room_index == reference_tile_object.room_index) ||
            (get_tile_chebyshev_distance(&reference_tile_object, sprite) << 16) < (lower_limit << 16))
            actor->creature.state_flags |= ACTOR_PLAYER_AWARE;
    }
    return (actor->creature.state_flags >> 17) & 1;
}
