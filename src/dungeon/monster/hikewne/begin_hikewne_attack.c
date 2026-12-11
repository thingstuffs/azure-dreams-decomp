#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "dungeon/effect.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/player/object.h"

typedef struct Ent Ent;
ActorRecord *prepare_directional_attack(ActorRecord *, SpriteFrameState *, u32, s32, ActorRecord *);

/* Clear the entity flag and advance its action state when the checks pass. */
void begin_hikewne_attack(ActorRecord *action_state, ObjectPosition *effect_context, SpriteFrameState *update_context, ActorRecord *entity) {
    entity->movement_queue_state = entity->movement_queue_state & 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && ((try_claim_dungeon_action_slot(entity) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), effect_context, 8, 0x300);
        if ((try_claim_dungeon_action_slot(entity) << 0x10) == 0) {
            action_state->unk_8C.handler = 0;
            action_state->action_id = 0x11;
            action_state->action_phase = 0;
            action_state->action_timer = 0;
            entity->pending_turn_updates = entity->pending_turn_updates - 1;
            prepare_directional_attack(entity, update_context, entity->facing, 1, 0);
            entity->accuracy = 0x7C;
            entity->attack_bonus = 0;
        }
    }
}
