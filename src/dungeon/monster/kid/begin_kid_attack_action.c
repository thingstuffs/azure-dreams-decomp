
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/effect.h"
#include "dungeon/monster/kid.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect/camera_follow.h"

typedef struct Ent Ent;

/* Starts the monster's attack in its current frames with gravity off, once it gets the action slot; a pending turn
 * is used up. */
void begin_monster_attack_without_gravity_in_current_frames(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (try_claim_dungeon_action_slot(entity) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (try_claim_dungeon_action_slot(entity) == 0) {
            u8 *facing_frames;

            body->action_id = ACTOR_STATE_ATTACK;
            body->action_callback.handler = 0;
            body->action_phase = 0;
            facing_frames = sprite->frameTable;
            select_sprite_entry(sprite,
                          facing_frames[VIEW_DIRECTION(entity->creature.facing)],
                          0);
            entity->creature.pending_turn_updates--;
            prepare_directional_attack(entity, sprite, entity->creature.facing, ATTACK_ADJACENT_TILE, 0);
            body->action_state_flags |= ACTION_NO_GRAVITY;
            entity->creature.accuracy = ACCURACY_NORMAL;
            entity->creature.attack_bonus = 0;
        }
    }
}
