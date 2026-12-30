#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "engine/object.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/system.h"
#include "shared/actor_action_flags.h"
#include "shared/game_state.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/state_ids.h"
#include "shared/direction.h"
#include "shared/audio_commands.h"

struct SpriteFrameState;

/* Runs Ghosh's attack, then returns to its turn routine; if the player is left with less than 2 HP, also starts a
 * scripted scene. */
void update_ghosh_attack_and_low_hp_scene(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor) {
    s32 stage;

    stage = body->action_phase;
    switch (stage) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
    /* fallthrough */
    case ACTOR_STAGED_ATTACK_START:
        body->action_timer = 0;
        body->action_phase++;
        sprite->frameTable = ghosh_attack_direction_frames;
        select_sprite_entry(sprite, ghosh_attack_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
    /* fallthrough */
    case ACTOR_STAGED_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer == 10 || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 8) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        }
        break;
    case ACTOR_STAGED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (dungeon_player_actor->actor.creature.hp < 2) {
                s32 familiar_index;
                u8 *script;

                create_scene_brighten_effect();
                script = ghosh_player_low_hp_script;
                body->action_callback.handler = update_main_actor_action_and_facing;
                g_dungeon_status.active_actor = NULL;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                GAME_STATE->log.head.flags |= LOG_SCRIPTED_SCENE;
                queue_pool_service_script(script);
                familiar_index = 0;
                actor->creature.pending_turn_updates = 0;
                body->action_phase = 0;
                for (;;) {
                    ActorRecord *familiar;

                    familiar = dungeon_player_actor->actor.tail.player.familiars[familiar_index];
                    if (familiar != NULL) {
                        ObjectNodeHeader *familiar_node;

                        clear_actor_action_markers(familiar);
                        familiar_node = NODE_HEADER(dungeon_player_actor->actor.tail.player.familiars[familiar_index]);
                        *(u32 *)&familiar_node->update_callback |= NODE_CALLBACK_RUNS;
                    }
                    familiar_index++;
                    if (familiar_index >= 2) {
                        return;
                    }
                }
            } else {
                body->action_callback.handler = update_main_actor_action_and_facing;
                g_dungeon_status.active_actor = NULL;
                advance_status_timers(actor);
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        }
        break;
    }
}
