#include "dungeon/player/object.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"



#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/monster/mandara.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"

/*
 * Starts Mandara's attack against a compatible neighbor within 64 height units and selects its
 * directional sprite; returns 1, 0 if unsuitable, or -1 if busy.
 */
s32 validate_transition_and_update_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 transitioned;
    ActorRecord *neighbor;

    actor->movement_queue_state &= 0x7F;
    transitioned = 0;
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }
    neighbor = probe_directional_neighbor(actor, sprite->tile_x,
                           sprite->tile_y, actor->facing);
    if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
        return 0;
    }
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (g_dungeon_status.flags & 8)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(neighbor, actor) + 0x40) >= 0x81U) {
        return transitioned;
    }

    transitioned = 1;
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }
    apply_camera_offset_and_select_target(NODE_HEADER(actor), position, 8, 0x300);
    if (try_claim_dungeon_action_slot(actor) != 0) {
        return -1;
    }

    body->action_phase = 0;
    body->action_callback.handler = 0;
    if (body->action_state_flags & 0x8000) {
        body->action_id = MANDARA_STATE_CONFUSION_DANCE;
        actor->accuracy = 0x28;
        actor->attack_bonus = 0x10;
    } else {
        body->action_id = ACTOR_STATE_ATTACK;
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
    }

    sprite->frameTable = mandara_direction_frames;
    select_sprite_entry(sprite,
                  mandara_direction_frames[VIEW_DIRECTION(actor->facing)],
                  0);
    actor->pending_turn_updates--;
    prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
    return transitioned;
}
