
struct ObjectPosition;
#include "common.h"
#include "shared/game_state.h"
#include "engine/audio/data.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"

/* Starts a pending level-up: when the target is the active actor, no action is pending and the player is not
 * stepping, the player enters the level-up state and the target gains a level. Returns 1 while a level-up is pending
 * and any actor is active. */
s32 begin_selected_target_level_up(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *target) {
    if (!(dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING) || g_dungeon_status.active_actor == NULL) {
        return 0;
    }
    if (g_dungeon_status.active_actor == target &&
        (s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0 &&
        !(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
        actor_state->action_id = PLAYER_STATE_LEVEL_UP;
        actor_state->action_phase = 0;
        actor_state->action_callback.handler = NULL;
        start_camera_tracking_if_near(NODE_HEADER(actor_state), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        if (!(target->creature.state_flags & ACTOR_CARRYING)) {
            sprite->frameTable = return_magic_frames;
            set_sprite_animation_frame(sprite, return_magic_frames[VIEW_DIRECTION(target->creature.facing)], 1,
                                       PLAYER_SPRITE_SLOT);
        }
        play_sound_if_enabled(AUDIO_LEVEL_UP);
        if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
            dungeon_music_restart_pending = 1;
            scene_music_hold = SCENE_MUSIC_FREE;
        }
        actor_state->action_timer = 120;
        raise_entity_level(target, LEVEL_UP_SHOW_MESSAGE);
    }
    return 1;
}
