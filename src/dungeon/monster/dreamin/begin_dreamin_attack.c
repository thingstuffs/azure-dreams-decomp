#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/player/object.h"

extern ActorRecord *prepare_directional_attack(ActorRecord *, SpriteFrameState *, u32, s32, ActorRecord *);

#include "dungeon/monster/dreamin.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"

/* Update actor action state and select its directional animation. */
void begin_dreamin_attack(ActorRecord *action_state, ObjectPosition *update_arg, SpriteFrameState *sprite, ActorRecord *actor) {
    actor->movement_queue_state &= 0x7F;

    if (!(g_dungeon_status.flags & 0x2000) &&
        ((try_claim_dungeon_action_slot(actor) << 0x10) == 0) &&
        (apply_camera_offset_and_select_target(NODE_HEADER(actor), update_arg, 8, 0x300),
         ((try_claim_dungeon_action_slot(actor) << 0x10) == 0))) {
        action_state->unk_8C.handler = 0;
        action_state->action_phase = 0;

        if (action_state->action_state_flags & 0x8000) {
            action_state->action_id = 0x17;
            actor->accuracy = 0x10;
            actor->attack_bonus = 0x10;
        } else {
            action_state->action_id = 0x11;
            actor->accuracy = 0x7C;
            actor->attack_bonus = 0;
        }
        (sprite->frameTable) = dreamin_direction_frames;
        select_sprite_entry(sprite,
                      dreamin_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                      0);
        actor->pending_turn_updates--;

        if (action_state->action_id == 0x11) {
            prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
        }
    }
}
