#include "common.h"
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
extern u8 ghosh_action_resume_address[];

struct SpriteFrameState;
extern void func_8016D11C(void) __attribute__((noreturn));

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
        if (!(animation->flags & 0x8000)) {
            break;
        }
    case 1:
        state->action_timer = 0;
        state->action_phase = state->action_phase + 1;
        animation->frameTable = ghosh_attack_direction_frames;
        select_sprite_entry(animation, ghosh_attack_direction_frames[(((s32)g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
    case 2:
        state->action_timer = state->action_timer + 1;
        if (state->action_timer == 10 || (animation->flags & 0x8000)) {
            resolve_attack_damage_and_effects(actor, animation, actor->facing, 1);
            state->action_timer = 0;
            state->action_phase = state->action_phase + 1;
        }
        if (state->action_timer == 8) {
            play_sound_if_enabled(0x804);
        }
        break;
    case 3:
        if (animation->flags & 0xE000) {
            if (dungeon_actor_ring_anchor->hp < 2) {
                s32 entry_index;
                s32 resource_flag;
                void *effect;

                create_scene_brighten_effect();
                effect = ghosh_player_low_hp_script;
                state->unk_8C.address = ghosh_action_resume_address;
                g_dungeon_status.active_actor = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count = g_dungeon_status.activity_counts.parts.pending_action_count + 1;
                {
                    u16 *action_flags = &actor->action_flags;
                    *action_flags &= 0x7FFF;
                }
                *&system_update_flags = system_update_flags | 8;
                queue_pool_service_script(effect);
                entry_index = 0;
                resource_flag = 0x80000000;
                actor->pending_turn_updates = 0;
                state->action_phase = 0;
                for (;;) {
                    ActorRecord *entry;

                    entry = (&dungeon_actor_ring_anchor->unk_AC.address)[entry_index];
                    if (entry != 0) {
                        ObjectNodeHeader *resource_header;

                        clear_actor_action_markers(entry);
                        resource_header = NODE_HEADER((&dungeon_actor_ring_anchor->unk_AC.address)[entry_index]);
                        *(u32 *)&resource_header->update_callback |= resource_flag;
                    }
                    entry_index++;
                    if (entry_index >= 2) {
                        return;
                    }
                }
            } else {
                state->unk_8C.address = ghosh_action_resume_address;
                g_dungeon_status.active_actor = 0;
                advance_status_timers(actor);
                actor->action_flags = actor->action_flags & 0x7FFF;
            }
        }
        break;
    }
}
