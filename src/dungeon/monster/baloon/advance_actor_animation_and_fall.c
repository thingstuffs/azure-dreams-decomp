#include "common.h"
#include "dungeon/monster/baloon.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"


/* Advance the actor animation state, timers, and downward movement. */
void advance_actor_animation_and_fall(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 state;

    state = action->action_phase;
    if ((u32)state >= 5) {
        return;
    }
    switch (state) {
    case 0:
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        if (sprite->flags & 0x8000) {
            action->action_phase = 4;
            sprite->flags |= 0x6000;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        if (action->height_offset.parts.high !=
            (s16)(sample_terrain_surface_height(((u16) motion->x.w.i),
                                ((u16) motion->y.w.i),
                                actor->ground_height - 0x20) -
                  actor->ground_height)) {
            return;
        }
        action->action_phase++;
        sprite->tpage_abr = 0x20;
        sprite->flags = sprite->flags | 0x000C;
        return;

    case 1:
        sprite->frameTable = baloon_attack_strike_direction_frames;
        select_sprite_entry(sprite,
            baloon_attack_strike_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        action->action_timer = 0;
        action->action_phase++;
        return;

    case 2:
        {
            s32 duration = 10;
            u16 timer = action->action_timer + 1;

            action->action_timer = timer;
            if ((s16)timer == duration || (sprite->flags & 0x8000)) {
                resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
                action->action_timer = duration;
                action->action_phase++;
                sprite->flags |= 0x0800;
            }
            if (action->action_timer == 9) {
                play_sound_if_enabled(0x809);
                return;
            }
            return;
        }

    case 3:
        if (action->action_timer > 0) {
            u16 timer = action->action_timer - 1;

            action->action_timer = timer;
            if ((timer << 16) != 0) {
                return;
            }
            sprite->flags &= 0xF7FF;
            action->action_state_flags |= 8;
            sprite->frameTable = baloon_fall_frames;
            select_sprite_entry(sprite,
                baloon_fall_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            return;
        }

        if (action->height_offset.parts.high >= -0x1F) {
            action->height_offset.parts.high -= 4;
            return;
        }
        action->action_phase++;
    case 4:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        spend_actor_mp(actor, 0x100);
        action->unk_8C.address = update_baloon_turn_action;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->flags1C |= 0x40000;
        action->action_state_flags |= 8;
        sprite->flags = sprite->flags & 0xFFF3;
    }
}
