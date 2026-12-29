#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/effect.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

typedef struct Ent Ent;

/* End the path choice and, with the action slot, start Hikewne's attack on the faced tile. Normal accuracy and no
 * bonus are set only after the hit has been worked out. */
void begin_hikewne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(entity) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(entity) == 0) {
            body->action_callback.handler = 0;
            body->action_id = ACTOR_STATE_ATTACK;
            body->action_phase = 0;
            body->action_timer = 0;
            entity->creature.pending_turn_updates--;
            prepare_directional_attack(entity, sprite, entity->creature.facing, ATTACK_ADJACENT_TILE, 0);
            entity->creature.accuracy = ACCURACY_NORMAL;
            entity->creature.attack_bonus = 0;
        }
    }
}
