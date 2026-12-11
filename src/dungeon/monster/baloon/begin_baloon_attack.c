#include "dungeon/monster/baloon_frames.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"
#include "dungeon/monster/baloon.h"

typedef struct Ent Ent;

ActorRecord *prepare_directional_attack(ActorRecord *, SpriteFrameState *, u32, s32, ActorRecord *);

/*
 * Claims an action slot for Baloon, selects directional attack frames, consumes a pending turn,
 * and prepares damage.
 */
void begin_baloon_attack(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->movement_queue_state = entity->movement_queue_state & 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && ((try_claim_dungeon_action_slot(entity) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), action_context, 8, 0x300);
        if ((try_claim_dungeon_action_slot(entity) << 0x10) == 0) {
            action_state->unk_8C.word = 0;
            action_state->action_id = 0x11;
            action_state->action_phase = 0;
            entity->pending_turn_updates = entity->pending_turn_updates - 1;
            action_state->action_state_flags =
                (u16) (action_state->action_state_flags & 0xFFF7);
            entity->flags1C = (entity->flags1C & 0xFFFBFFFF);
            (sprite->frameTable) = baloon_attack_frames;
            select_sprite_entry(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7)
                + baloon_attack_frames), 0);
            prepare_directional_attack(entity, sprite, entity->facing, 1, 0);
            entity->accuracy = 0x7C;
            entity->attack_bonus = 0;
        }
    }
}
