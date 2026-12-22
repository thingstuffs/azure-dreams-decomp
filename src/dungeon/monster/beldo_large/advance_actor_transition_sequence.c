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

typedef struct SystemFlagWord { u16 flags; } SystemFlagWord;


#include "dungeon/monster/beldo_large_data.h"
#include "shared/actor_action_flags.h"

/* Advances the actor sequence, then resets its state and updates world objects. */
void advance_actor_transition_sequence(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorRecord *world;
    u8 *anim_table;
    ObjectNodeHeader *object_header;
    ActorRecord *object;
    void *setup_data;
    s32 object_index;
    u16 global_flags;

    switch (body->action_phase) {
    case 0:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        encounter_recovery_flag = 0;
        return;

    case 1:
    {
        if (encounter_recovery_flag == 0) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->frameTable = beldo_large_frame_set_11;
            select_sprite_entry(sprite,
                beldo_large_frame_set_11[VIEW_DIRECTION(actor->facing)],
                0);
        } else {
            if (beldo_large_recovery_ready_flag == 0) {
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            sprite->frameTable = beldo_large_frame_set_11;
            select_sprite_entry(sprite,
                beldo_large_frame_set_11[VIEW_DIRECTION(actor->facing)],
                0);
        }
        return;
    }

    case 2:
        body->action_timer++;
        if ((s16)body->action_timer == 0x11) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer != 0xF) {
            return;
        }
        play_sound_if_enabled(0x804);
        return;

    case 3:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        anim_table = beldo_large_frame_set_3;
        if (sprite->frameTable != anim_table) {
            sprite->frameTable = anim_table;
            select_sprite_entry(sprite,
                anim_table[VIEW_DIRECTION(actor->facing)],
                0);
        }
        if (encounter_recovery_flag != 0) {
            body->action_timer = 0; body->action_phase++;
            return;
        }
        body->action_phase += 2;
        return;

    case 4:
        body->action_timer++;
        if ((s16)body->action_timer < 0x28) {
            return;
        }
        body->action_phase++;
        return;

    case 5:
        world = dungeon_actor_ring_anchor;
        if (world->hp < 2) {
            if (actor->target == world) {
                setup_data = encounter_transition_pool_script;
                body->action_callback.handler = beldo_large_action_resume_address;
                g_dungeon_status.active_actor = 0; g_dungeon_status.activity_counts.parts.pending_action_count++;
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                global_flags = ((SystemFlagWord *)&system_update_flags)->flags;
                ((SystemFlagWord *)&system_update_flags)->flags = global_flags | 8;
                queue_pool_service_script(setup_data);
                actor->pending_turn_updates = 0;
                body->action_phase = 0;

                for (object_index = 0; object_index < 2; object_index++) {
                    object = dungeon_actor_ring_anchor->tail.player.familiars[object_index];
                    if (object != 0) {
                        func_80164BA4(object);
                        object_header = NODE_HEADER(dungeon_actor_ring_anchor->tail.player.familiars[object_index]);
                        *(u32 *)&object_header->update_callback |= 0x80000000;
                    }
                }
                return;
            }
        }
        body->action_callback.handler = beldo_large_action_resume_address;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    default:
        return;
    }
}
