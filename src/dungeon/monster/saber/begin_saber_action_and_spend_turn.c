#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "engine/graphics.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/saber.h"
#include "dungeon/player/object.h"

#include "shared/gpu_packets.h"

/* Clear the actor flag and apply an effect and animation change when allowed. */
void begin_saber_action_and_spend_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *anim_state, ActorRecord *actor) {
    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && (try_claim_dungeon_action_slot(actor) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), position, 8, 0x300);
        if (try_claim_dungeon_action_slot(actor) == 0) {
            body->action_id = SABER_STATE_DIRECTIONAL_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            anim_state->frameTable = saber_frame_set_1;
            select_sprite_entry(anim_state,
                          saber_frame_set_1[VIEW_DIRECTION(actor->facing)],
                          0);
            advance_status_timers(actor);
            actor->pending_turn_updates--;
        }
    }
}
