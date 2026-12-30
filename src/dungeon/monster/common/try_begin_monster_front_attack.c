#include "dungeon/player/object.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/nyuel.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"

typedef struct Ent Ent;
#include "dungeon/data.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Starts the monster's attack against a compatible neighbor within 63 height units; returns 1, 0 if unsuitable,
 * or -1 if busy. */
s16 try_begin_monster_front_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    u8 *direction_table;
    ActorRecord *nearby_actor;
    s16 relative_height;
    u16 turn_flags;

    close_path_choice(actor);
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    nearby_actor = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y,
                                              actor->creature.facing);
    if (check_entity_interaction_compatibility(actor, nearby_actor) == 0) {
        return MONSTER_ATTACK_REJECTED;
    }
    turn_flags = g_dungeon_status.flags;
    if (turn_flags & TURN_ACTORS_CHOOSE) {
        return MONSTER_ATTACK_DEFERRED;
    }
    if (!action_pending(actor)) {
        if (turn_flags & TURN_PLAYER_STEP) {
            return MONSTER_ATTACK_DEFERRED;
        }
    }
    relative_height = -get_actor_height_difference(nearby_actor, actor);
    if (relative_height <= -ATTACK_HEIGHT_REACH || relative_height >= ATTACK_HEIGHT_REACH) {
        return MONSTER_ATTACK_REJECTED;
    }
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return MONSTER_ATTACK_DEFERRED;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(actor) == 0) {
        body->action_id = ACTOR_STATE_ATTACK;
        body->action_phase = ACTOR_QUICK_ATTACK_WIND_UP;
        body->action_callback.handler = NULL;
        actor->creature.accuracy = ACCURACY_NORMAL;
        actor->creature.attack_bonus = 0;
        direction_table = nyuel_attack_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        actor->creature.pending_turn_updates--;
        prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
        return MONSTER_ATTACK_STARTED;
    }
    return MONSTER_ATTACK_DEFERRED;
}
