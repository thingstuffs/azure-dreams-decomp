#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/player/object.h"

ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);

/* Clear the entity flag and advance its action when both checks pass. */
void start_actor_attack(ActorRecord *action_state, ObjectPosition *check_arg, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && ((try_claim_dungeon_action_slot(entity) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), check_arg, 8, 0x300);
        if ((try_claim_dungeon_action_slot(entity) << 0x10) == 0) {
            action_state->unk_8C.handler = 0;
            action_state->action_id = 0x11;
            action_state->action_phase = 0;
            entity->pending_turn_updates--;
            prepare_directional_attack(entity, sprite, entity->facing, 1, 0);
            entity->accuracy = 0x80;
            entity->attack_bonus = 0x20;
        }
    }
}

