#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/blume.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/blume/directional_action_frames.h"

typedef struct S_80047784 S_80047784;

/* Sparse views for fields not covered by the existing record types. */




struct SpriteFrameState;
void *find_eligible_actor_at_tile_and_height(ActorRecord *actor, s32 x, s32 y_in, s16 value);
#include "shared/gpu_packets.h"

/* Starts an actor action and selects its directional sprite and adjacent target. */
void begin_actor_directional_target_action(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;

    actor->movement_queue_state = actor->movement_queue_state & 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && ((try_claim_dungeon_action_slot(actor) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), action_context, 8, 0x300);
        if ((try_claim_dungeon_action_slot(actor) << 0x10) == 0) {
            action_state->action_id = 0x17;
            action_state->unk_8C.handler = 0;
            action_state->action_phase = 0;
            (sprite->frameTable) = blume_target_action_direction_frames;
            select_sprite_entry(sprite,
                          *(blume_target_action_direction_frames + (((s32)(g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7)),
                          0);
            advance_status_timers(actor);
            actor->pending_turn_updates = actor->pending_turn_updates - 1;
            direction = (actor->facing >> 9) & 7;
            actor->target =
                find_eligible_actor_at_tile_and_height(actor,
                              (sprite->tile_x + (u16)dir_step_x[direction]) & 0xFFFF,
                              (sprite->tile_y + (u16)dir_step_y[direction]) & 0xFFFF,
                              actor->ground_height);
        }
    }
}
