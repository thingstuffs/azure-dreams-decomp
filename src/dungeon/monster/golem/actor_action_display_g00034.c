#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "shared/entity.h"
/* Handles actor action attempts and starts the directional display on success. */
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

/* Attempts an actor action and initializes its output and directional display on success. */
s16 attempt_actor_action_and_display(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *acting_actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    u8 *direction_table;
    ActorRecord *target_actor;
    s32 result;
    s32 action_code;
    u16 state_flags;

    acting_actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        result = -1;
        return result;
    }

    target_actor = probe_directional_neighbor(acting_actor, sprite->tile_x,
        sprite->tile_y, acting_actor->facing);
    if (check_entity_interaction_compatibility(((acting_actor)), target_actor) == 0) {
        result = 0;
        return result;
    }

    state_flags = g_dungeon_status.flags;
    if (state_flags & TURN_ACTORS_CHOOSE) {
        result = -1;
        return result;
    }
    if (!(acting_actor->action_flags & ACTOR_ACTION_PENDING)) {
        if (state_flags & TURN_PLAYER_STEP) {
            result = -1;
            return result;
        }
    }

    if ((u16)(-get_actor_height_difference(target_actor, acting_actor) + 0x3F) >= 0x7F) {
        result = 0;
        return result;
    }
    if (try_claim_dungeon_action_slot(acting_actor) != 0) {
        result = -1;
        return result;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(acting_actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    if (try_claim_dungeon_action_slot(acting_actor) != 0) {
        result = -1;
    } else {
        body->action_id = ACTOR_STATE_ATTACK;
        action_code = 0x7C;
        body->action_phase = 0;
        body->action_callback.handler = 0;
        acting_actor->accuracy = action_code;
        acting_actor->attack_bonus = 4;
        direction_table = golem_frame_set;
        sprite->frameTable = direction_table;
        select_sprite_entry(sprite,
            direction_table[VIEW_DIRECTION(acting_actor->facing)],
            0);
        acting_actor->pending_turn_updates--;
        prepare_directional_attack(acting_actor, sprite, acting_actor->facing, 1, 0);
        result = 1;
    }
    return result;
}

/* Update actor action state and directional animation when eligible. */
void begin_golem_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = 0;
            body->action_callback.handler = 0;
            sprite->frameTable = golem_frame_set;
            select_sprite_entry(sprite, golem_frame_set[VIEW_DIRECTION(actor->facing)], 0);
            actor->accuracy = 0x7C;
            actor->attack_bonus = 4;
            actor->pending_turn_updates--;
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        }
    }
}
