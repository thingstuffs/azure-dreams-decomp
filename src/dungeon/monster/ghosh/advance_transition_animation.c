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

struct SpriteFrameState;

/* Advances the dungeon transition animation and resets entry resources when it completes. */
void advance_transition_animation(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *actor) {
    s32 stage;

    stage = state->action_phase;
    switch (stage) {
    case 0:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        state->action_timer = 0;
        state->action_phase = state->action_phase + 1;
        if (!(animation->flags & SPRITE_OFFSCREEN)) {
            break;
        }
    /* fallthrough */
    case 1:
        state->action_timer = 0;
        state->action_phase = state->action_phase + 1;
        animation->frameTable = ghosh_attack_direction_frames;
        select_sprite_entry(animation, ghosh_attack_direction_frames[(((s32)g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
    /* fallthrough */
    case 2:
        state->action_timer = state->action_timer + 1;
        if (state->action_timer == 10 || (animation->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            state->action_timer = 0;
            state->action_phase = state->action_phase + 1;
        }
        if (state->action_timer == 8) {
            play_sound_if_enabled(0x804);
        }
        break;
    case 3:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (dungeon_actor_ring_anchor->hp < 2) {
                s32 entry_index;
                void *effect;

                create_scene_brighten_effect();
                effect = ghosh_player_low_hp_script;
                state->unk_8C.handler = ghosh_action_resume_address;
                g_dungeon_status.active_actor = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count = g_dungeon_status.activity_counts.parts.pending_action_count + 1;
                {
                    u16 *action_flags = &actor->action_flags;
                    *action_flags &= 0x7FFF;
                }
                *&system_update_flags = system_update_flags | 8;
                queue_pool_service_script(effect);
                entry_index = 0;
                actor->pending_turn_updates = 0;
                state->action_phase = 0;
                for (;;) {
                    ActorRecord *entry;

                    entry = dungeon_actor_ring_anchor->tail.player.familiars[entry_index];
                    if (entry != 0) {
                        ObjectNodeHeader *resource_header;

                        clear_actor_action_markers(entry);
                        resource_header = NODE_HEADER(dungeon_actor_ring_anchor->tail.player.familiars[entry_index]);
                        *(u32 *)&resource_header->update_callback |= 0x80000000;
                    }
                    entry_index++;
                    if (entry_index >= 2) {
                        return;
                    }
                }
            } else {
                state->unk_8C.handler = ghosh_action_resume_address;
                g_dungeon_status.active_actor = 0;
                advance_status_timers(actor);
                actor->action_flags = actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        }
        break;
    }
}
