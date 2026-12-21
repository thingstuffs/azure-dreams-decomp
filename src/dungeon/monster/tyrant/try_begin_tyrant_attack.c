#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/tyrant/try_begin_tyrant_attack.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object.h"
#include "dungeon/player/object/action_state.h"

/* Checks action eligibility and updates the actor state and directional animation on success. */
s32 try_begin_tyrant_attack(ActorRecord *action_state, ObjectPosition *action_id, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */
    ActorRecord *target;
    u16 status_flags;
    u16 state_flag;

    actor->movement_queue_state = actor->movement_queue_state & 0x7F;
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }

    target = probe_directional_neighbor(actor, sprite->tile_x,
        sprite->tile_y, actor->facing);

    if ((action_state->action_state_flags & 0x8000)
        ? target == 0
        : (check_entity_interaction_compatibility(actor, target) << 0x10) == 0) {
        return 0;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & 0x2000) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
        if (status_flags & 8) {
            return -1;
        }
    }

    if ((u16)(-get_actor_height_difference(target, actor) + 0x40) >= 0x81U) {
        return 0;
    }
    if ((try_claim_dungeon_action_slot(actor) << 0x10) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), action_id, 8, 0x300);
    if ((try_claim_dungeon_action_slot(actor) << 0x10) != 0) {
        return -1;
    }
    action_state->action_id = 0x11;
    action_state->action_phase = 0;
    action_state->unk_8C.handler = 0;
    actor->accuracy = 0x7C;
    actor->attack_bonus = 0;
    state_flag = action_state->action_state_flags & 0x8000;
    /* BYTES: retail evidence: the test's operands survive (the arm compiled away); reconstructed as a conditional update of a local nothing reads in the retail build - any dead local set reproduces the bytes (decision 45, docs/evidence/r97_decisions.md) */
    if (state_flag) {
        target = 0;
    }
    (sprite->frameTable) = tyrant_direction_frames;
    select_sprite_entry(sprite,
        tyrant_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
        0);
    actor->pending_turn_updates = actor->pending_turn_updates - 1;
    prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
    return 1;
}
