#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "dungeon/monster/golem_frames.h"
#include "shared/pad_state.h"

/* ActorRecord.action_phase of the pose that goes with PLAYER_STATE_IDLE_POSE. */
enum GolemIdlePosePhase {
    GOLEM_IDLE_POSE_WAIT_FRAMES = 0, /* wait for the end of the running frames */
    GOLEM_IDLE_POSE_HOLD = 1, /* hold the pose until a button is held while Select is not */
};

/* After Golem's frames end, holds it in its alternate pose until a button is held without Select, then restores its
 * behavior. */
void update_golem_idle_pose(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                            ActorRecord *actor) {
    GameWork *game_work = &g_game_work;
    u8 state = body->action_phase;

    switch (state) {
    case GOLEM_IDLE_POSE_WAIT_FRAMES:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = golem_sleep_direction_frames;
            select_sprite_entry(sprite,
                                golem_sleep_direction_frames[NEAREST_DIRECTION(
                                    game_work->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
                                0);
            body->action_phase++;
        }
        break;
    case GOLEM_IDLE_POSE_HOLD: {
        s32 held_buttons = game_work->controller.held;

        /*
         * BUG: Select blocks the Golem idle reservation's release and leaves its normal callback null. The
         * watchdog clears the count after 901 unchanged updates outside Koh's idle. Movement then expects a ready
         * familiar to leave its tile, but this Golem still cannot move while Select blocks completion, so Koh can
         * enter its tile. Found and documented by the Azure Dreams community (adrando.com/guide/bugs.html).
         */
        if (!(held_buttons & PAD_SELECT) && (held_buttons & 0xFFFF)) {
            sprite->frameTable = golem_direction_frames;
            select_sprite_entry(sprite,
                                golem_direction_frames[NEAREST_DIRECTION(
                                    game_work->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
                                0);
            body->action_callback.handler = update_golem_turn;
            body->action_data.halves.high = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
    } break;
    }
}
