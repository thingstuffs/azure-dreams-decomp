#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/nyuel.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/nyuel_frames.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"

/* Keeps Nyuel resting while its MP is zero, handling damage, pushes, lifts and turns; then clears its sleep flag and
 * returns to its behavior. */
void wait_nyuel_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *wake_frames;
    s32 direction;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        u8 *rest_frames;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        rest_frames = nyuel_sleep_direction_frames;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = rest_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, rest_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (actor->creature.mp == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }

            if ((actor->creature.hp_delta != 0) &&
                apply_healing_or_begin_recoil(body, position, sprite, NULL)) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (actor->creature.state_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_monster(body, position, sprite, actor);
                return;
            }

            if (actor->creature.pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                ActorRecord *primary_actor;

                primary_actor = primary_actor_record;

                if (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor->creature.previous_actor_header)) !=
                    0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (actor->creature.mp == 0) {
                return;
            }
        }

        wake_frames = nyuel_idle_direction_frames;
        sprite->frameTable = wake_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, wake_frames[direction & DIRECTION_MASK], 0);
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        body->action_callback.handler = update_nyuel_turn;
        break;
    default:
        return;
    }
}
