
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "records/Rec_D_80082E80.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/monster/kid.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"

typedef struct Ent Ent;

/* Initialize action state and directional animation when the entity status permits. */
void begin_kid_attack_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && (try_claim_dungeon_action_slot(entity) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), position, 8, 0x300);
        if (try_claim_dungeon_action_slot(entity) == 0) {
            u8 *facing_frames;

            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite,
                          facing_frames[VIEW_DIRECTION(entity->facing)],
                          0);
            entity->pending_turn_updates--;
            prepare_directional_attack(entity, sprite, entity->facing, 1, 0);
            body->action_state_flags |= 8;
            entity->accuracy = 0x7C;
            entity->attack_bonus = 0;
        }
    }
}
