
struct ObjectNodeHeader;
#include "shared/actor_action_flags.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/monster/ghosh_frames.h"
#include "shared/game_state.h"
#include "shared/action_log_codes.h"

/* Ends Ghosh's scripted scene: starts a fade, puts Ghosh in phase 1 with its frames and the familiars back into the
 * actor ring. */
void reset_ghosh_and_relink_familiars(void) {
    s32 i;
    ActorRecord *familiar;
    ActorRecord *actor;
    SpriteFrameState *sprite;

    create_fade_message_effect();
    actor = NODE_BODY(ghosh_actor_node);
    sprite = ghosh_actor_node->sprite;
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    GAME_STATE->log.head.flags &= ~(LOG_SCRIPTED_SCENE | LOG_PLAYBACK);
    restore_action_log_data_pointer();
    actor->tail.scratch.ghosh.phase = GHOSH_POST_SCENE_STANCE;
    actor->tail.scratch.ghosh.script_active = GHOSH_SCRIPT_INACTIVE;
    if (sprite->frameTable != ghosh_post_scene_idle_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, ghosh_post_scene_idle_direction_frames, actor->creature.facing);
    }

    for (i = 0; i < 2; i++) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[i];
        if (familiar != NULL) {
            insert_node_before_primary_actor(NODE_HEADER(familiar));
        }
    }
}
