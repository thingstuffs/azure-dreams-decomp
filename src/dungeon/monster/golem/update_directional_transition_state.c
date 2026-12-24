#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "dungeon/monster/golem_frames.h"



/* ActorRecord.action_phase of the pose that goes with PLAYER_STATE_IDLE_POSE. */
enum GolemIdlePosePhase {
    GOLEM_IDLE_POSE_WAIT_FRAMES = 0, /* wait for the end of the running frames */
    GOLEM_IDLE_POSE_HOLD = 1, /* hold the pose until a button is pressed */
};

/* Updates directional animation and entity state when the transition flags allow. */
void update_directional_transition_state(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite,
    ActorRecord *actor)
{
    GameWork *scene_data = &g_game_work;
    u8 state = entity->action_phase;

    switch (state) {
    case GOLEM_IDLE_POSE_WAIT_FRAMES:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = golem_alt_direction_frames;
            select_sprite_entry(sprite,
                golem_alt_direction_frames[((scene_data->view.camera_rotation.parts.viewAngle +
                    actor->facing + 0x100) >> 9) & 7], 0);
            entity->action_phase++;
        }
        break;
    case GOLEM_IDLE_POSE_HOLD:
    {
        s32 scene_flags = scene_data->buttons;

        /*
         * BUG: Select blocks the Golem idle reservation's release and leaves its normal callback null. The
         * watchdog clears the count after 901 unchanged updates outside Koh's idle. Movement then expects a ready
         * familiar to leave its tile, but this Golem still cannot move while Select blocks completion, so Koh can
         * enter its tile. Found and documented by the Azure Dreams community (adrando.com/guide/bugs.html).
         */
        if (!(scene_flags & 0x100) && (scene_flags & 0xFFFF)) {
            sprite->frameTable = golem_direction_frames;
            select_sprite_entry(sprite,
                golem_direction_frames[((scene_data->view.camera_rotation.parts.viewAngle +
                    actor->facing + 0x100) >> 9) & 7], 0);
            entity->action_callback.handler = update_golem_actor_behavior;
            entity->action_data.halves.high = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
    }
        break;
    }
}
