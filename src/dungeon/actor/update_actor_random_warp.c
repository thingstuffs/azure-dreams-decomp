#include "dungeon/actor/effect.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "shared/object_node.h"

#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/state_ids.h"

/* The random warp of an actor: it spins and rises. An actor outside the party is then removed; a party member lands
 * on its new tile. Returns 1 when a party member has landed. */
s32 update_actor_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 tile_mask;
    u8 tile_x;
    u8 tile_y;
    s32 finished;

    switch (body->action_phase) {
    case ACTOR_RANDOM_WARP_BEGIN:
        actor->creature.movement_facing = actor->creature.facing & ANGLE_MASK;
        body->action_phase++;
                /* fall through */
    case ACTOR_RANDOM_WARP_RISE:
        actor->creature.facing += ANGLE_STEP;
        position->velocity_z.v -= WORLD_UNITS(1);

        body->action_timer--;
        if (body->action_timer > 0) {
            return 0;
        }

        position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_timer = 16;

        if (!(actor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            detach_record_and_update_slot_state(actor);
            unlink_entity_node(actor);
            NODE_MARK_REMOVE(actor);
        } else {
            actor->creature.ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                                          tile_center(sprite->tile_y),
                                                                          TERRAIN_FROM_TOP);
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags &= ~ACTOR_UNAVAILABLE;
            body->action_timer = 16;
            body->action_phase++;
        }
        break;
    case ACTOR_RANDOM_WARP_FALL:
        actor->creature.facing += ANGLE_STEP;
        body->action_timer--;
        if (body->action_timer > 0) {
            return 0;
        }

        body->height_offset.value = 0;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        } else {
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(tile_x, tile_y, tile_mask);
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        finished = 1;
        actor->creature.facing = actor->creature.movement_facing;
        return finished;
    }
    return 0;
}
