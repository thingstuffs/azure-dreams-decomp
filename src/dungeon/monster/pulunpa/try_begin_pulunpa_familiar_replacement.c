#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/item.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/pulunpa_direction_frames.h"
#include "shared/actor_property_flags.h"
#include "dungeon/monster/dragon/transition_effect.h"

/*
 * Converts the direction index to an angle by shifting it left nine bits, returning the signed low
 * halfword.
 */
static __inline__ s16 scan_angle(s32 direction) {
    return direction << DIRECTION_SHIFT;
}

/* Starts Pulunpa's familiar replacement if the player and a familiar are both next to it. Returns 1 if started, 0 if
 * not, -1 if it has to wait. */
s32 try_begin_pulunpa_familiar_replacement(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                           ActorRecord *actor) {
    ActorRecord *target = NULL;
    u16 player_near = 0;
    u16 rounding_flag;
    ActorRecord *neighbor;
    SpriteFrameState *target_sprite;
    s32 direction;

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if ((g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) ||
        (has_pending_actor_or_turn_action(actor) != 0)) {
        return MONSTER_ATTACK_DEFERRED;
    }
    for (direction = 0; direction < DIRECTION_COUNT; direction++) {
        neighbor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, scan_angle(direction));
        if (neighbor != NULL) {
            if (neighbor == &dungeon_player_actor->actor) {
                player_near = 1;
            } else if (neighbor->creature.property_flags & ACTOR_PARTY_MEMBER) {
                if (!(neighbor->creature.property_flags & ACTOR_STAND_IN)) {
                    target = neighbor;
                }
            }
        }
    }
    if (target != NULL && player_near) {
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->creature.target = target;
        update_actor_status_and_mp(target);
        body->action_id = PULUNPA_STATE_REPLACE_FAMILIAR;
        body->action_phase = 0;
        body->action_callback.handler = NULL;
        target_sprite = NODE_HEADER(actor->creature.target)->sprite;
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y, target_sprite->tile_x, target_sprite->tile_y, &rounding_flag);
        SELECT_VIEW_FRAMES(sprite, pulunpa_target_facing_frames, actor->creature.facing);
        show_collar_jack_attack_message(actor);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_REJECTED;
}
