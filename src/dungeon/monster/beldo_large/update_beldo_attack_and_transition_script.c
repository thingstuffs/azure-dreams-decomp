#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "engine/object.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/monster/beldo_large_frames.h"

#include "dungeon/monster/beldo_large_data.h"
#include "shared/actor_action_flags.h"
#include "shared/game_state.h"
#include "shared/action_log_codes.h"
#include "dungeon/monster/ghosh.h"

/* ActorRecord.action_phase of the attack of the third form. */
enum BeldoStrikePhase {
    BELDO_STRIKE_BEGIN = 0, /* stop and clear the scene flag */
    BELDO_STRIKE_WAIT_SCENE = 1, /* wait for the scripted scene, if one was asked for */
    BELDO_STRIKE_STRIKE = 2, /* do the damage at tick 17 */
    BELDO_STRIKE_FOLLOW_THROUGH = 3, /* advance when the animation loops or ends, or when Beldo is off screen */
    BELDO_STRIKE_WAIT_CUE = 4, /* with a scripted scene, wait 40 more ticks */
    /* Restore turn control and start the transition scene if the target is the player with less than 2 HP. */
    BELDO_STRIKE_FINISH = 5,
};

/* Runs Beldo's attack, then returns to its turn control; if its target is the player and they are left under 2 HP,
 * also starts a scripted scene. */
void update_beldo_attack_and_transition_script(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                               ActorRecord *actor) {
    ActorRecord *player;
    u8 *anim_table;
    ObjectNodeHeader *familiar_node;
    ActorRecord *familiar;
    u8 *script;
    s32 familiar_index;

    switch (body->action_phase) {
    case BELDO_STRIKE_BEGIN:
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        encounter_recovery_flag = 0;
        return;

    case BELDO_STRIKE_WAIT_SCENE:
        if (encounter_recovery_flag == 0) {
            body->action_timer = 0;
            body->action_phase++;
            SELECT_VIEW_FRAMES(sprite, beldo_large_strike_direction_frames, actor->creature.facing);
        } else {
            if (beldo_large_recovery_ready_flag == 0) {
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            SELECT_VIEW_FRAMES(sprite, beldo_large_strike_direction_frames, actor->creature.facing);
        }
        return;

    case BELDO_STRIKE_STRIKE:
        body->action_timer++;
        if (body->action_timer == 17) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer != 15) {
            return;
        }
        play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        return;

    case BELDO_STRIKE_FOLLOW_THROUGH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        anim_table = beldo_final_form_direction_frames;
        if (sprite->frameTable != anim_table) {
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
        }
        if (encounter_recovery_flag != 0) {
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        body->action_phase += 2;
        return;

    case BELDO_STRIKE_WAIT_CUE:
        body->action_timer++;
        if (body->action_timer < 40) {
            return;
        }
        body->action_phase++;
        return;

    case BELDO_STRIKE_FINISH:
        player = &dungeon_player_actor->actor;
        if (player->creature.hp < 2) {
            if (actor->creature.target == player) {
                script = encounter_transition_pool_script;
                body->action_callback.handler = update_beldo_large_turn;
                g_dungeon_status.active_actor = NULL;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                GAME_STATE->log.head.flags |= LOG_SCRIPTED_SCENE;
                queue_pool_service_script(script);
                actor->creature.pending_turn_updates = 0;
                body->action_phase = 0;

                for (familiar_index = 0; familiar_index < 2; familiar_index++) {
                    familiar = dungeon_player_actor->actor.tail.player.familiars[familiar_index];
                    if (familiar != NULL) {
                        clear_actor_action_markers(familiar);
                        familiar_node = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[familiar_index]);
                        *(u32 *)&familiar_node->update_callback |= NODE_CALLBACK_RUNS;
                    }
                }
                return;
            }
        }
        body->action_callback.handler = update_beldo_large_turn;
        g_dungeon_status.active_actor = NULL;
        advance_status_timers(actor);
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    default:
        return;
    }
}
