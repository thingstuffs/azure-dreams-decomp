#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "shared/entity.h"
/* Starts Golem's attack on the tile it faces, with or without checking for a target first. */
#include "dungeon/monster/golem/actor_action_display_g00034.h"
#include "dungeon/monster/golem.h"
#include "dungeon/item/actor_target.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Starts Golem's attack on the faced neighbor if target and height allow. Returns 1 if started, 0 without a fit
 * target, -1 if it has to wait. */
s16 try_golem_front_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *acting_actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    u8 *direction_table;
    ActorRecord *target_actor;
    s32 result;
    s32 accuracy;
    u16 state_flags;

    acting_actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        result = MONSTER_ATTACK_DEFERRED;
        return result;
    }

    target_actor = probe_directional_neighbor(acting_actor, sprite->tile_x,
        sprite->tile_y, acting_actor->creature.facing);
    if (check_entity_interaction_compatibility(((acting_actor)), target_actor) == 0) {
        result = MONSTER_ATTACK_REJECTED;
        return result;
    }

    state_flags = g_dungeon_status.flags;
    if (state_flags & TURN_ACTORS_CHOOSE) {
        result = MONSTER_ATTACK_DEFERRED;
        return result;
    }
    if (!(acting_actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
        if (state_flags & TURN_PLAYER_STEP) {
            result = MONSTER_ATTACK_DEFERRED;
            return result;
        }
    }

    if ((u16)(-get_actor_height_difference(target_actor, acting_actor) + 0x3F) >= 0x7F) {
        result = MONSTER_ATTACK_REJECTED;
        return result;
    }
    if (try_claim_dungeon_action_slot(acting_actor) != 0) {
        result = MONSTER_ATTACK_DEFERRED;
        return result;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(acting_actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(acting_actor) != 0) {
        result = MONSTER_ATTACK_DEFERRED;
    } else {
        body->action_id = ACTOR_STATE_ATTACK;
        accuracy = ACCURACY_NORMAL;
        body->action_phase = 0;
        body->action_callback.handler = 0;
        acting_actor->creature.accuracy = accuracy;
        acting_actor->creature.attack_bonus = 4;
        direction_table = golem_attack_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, acting_actor->creature.facing);
        acting_actor->creature.pending_turn_updates--;
        prepare_directional_attack(acting_actor, sprite, acting_actor->creature.facing, ATTACK_ADJACENT_TILE, 0);
        result = MONSTER_ATTACK_STARTED;
    }
    return result;
}

/* End the path choice and, with the action slot, start Golem's attack on the faced tile with normal accuracy and a
 * bonus of 4. */
void begin_golem_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = 0;
            body->action_callback.handler = 0;
            SELECT_VIEW_FRAMES(sprite, golem_attack_direction_frames, actor->creature.facing);
            actor->creature.accuracy = ACCURACY_NORMAL;
            actor->creature.attack_bonus = 4;
            actor->creature.pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, 0);
        }
    }
}
