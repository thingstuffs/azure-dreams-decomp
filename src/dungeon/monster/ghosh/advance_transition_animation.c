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

/* Advances the dungeon transition animation and resets entry resources when it completes. */
void advance_transition_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor) {
    s32 stage;

    stage = body->action_phase;
    switch (stage) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        if (!(animation->flags & SPRITE_OFFSCREEN)) {
            break;
        }
    /* fallthrough */
    case ACTOR_STAGED_ATTACK_START:
        body->action_timer = 0;
        body->action_phase++;
        animation->frameTable = ghosh_attack_direction_frames;
        select_sprite_entry(animation, ghosh_attack_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
    /* fallthrough */
    case ACTOR_STAGED_ATTACK_STRIKE:
        body->action_timer++;
        if (body->action_timer == 10 || (animation->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 8) {
            play_sound_if_enabled(AUDIO_MONSTER_STRIKE_2);
        }
        break;
    case ACTOR_STAGED_ATTACK_FINISH:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (dungeon_actor_ring_anchor->hp < 2) {
                s32 entry_index;
                u8 *effect;

                create_scene_brighten_effect();
                effect = ghosh_player_low_hp_script;
                body->action_callback.handler = update_main_actor_action_and_facing;
                g_dungeon_status.active_actor = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                GAME_STATE->log.head.flags |= LOG_SCRIPTED_SCENE;
                queue_pool_service_script(effect);
                entry_index = 0;
                actor->pending_turn_updates = 0;
                body->action_phase = 0;
                for (;;) {
                    ActorRecord *entry;

                    entry = dungeon_actor_ring_anchor->tail.player.familiars[entry_index];
                    if (entry != 0) {
                        ObjectNodeHeader *resource_header;

                        clear_actor_action_markers(entry);
                        resource_header = NODE_HEADER(dungeon_actor_ring_anchor->tail.player.familiars[entry_index]);
                        *(u32 *)&resource_header->update_callback |= NODE_CALLBACK_RUNS;
                    }
                    entry_index++;
                    if (entry_index >= 2) {
                        return;
                    }
                }
            } else {
                body->action_callback.handler = update_main_actor_action_and_facing;
                g_dungeon_status.active_actor = 0;
                advance_status_timers(actor);
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        }
        break;
    }
}
