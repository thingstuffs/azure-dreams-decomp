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
        if (sprite->flags & SPRITE_OFFSCREEN) {
            action->action_phase = 4;
            sprite->flags |= SPRITE_ANIM_DONE;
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
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        return;

    case 1:
        sprite->frameTable = baloon_attack_strike_direction_frames;
        select_sprite_entry(sprite,
            baloon_attack_strike_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_timer = 0;
        action->action_phase++;
        return;

    case 2:
        {
            s32 duration = 10;
            u16 timer = action->action_timer + 1;

            action->action_timer = timer;
            if ((s16)timer == duration || (sprite->flags & SPRITE_OFFSCREEN)) {
                resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
                action->action_timer = duration;
                action->action_phase++;
                sprite->flags |= SPRITE_ANIM_PAUSED;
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
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            action->action_state_flags |= 8;
            sprite->frameTable = baloon_fall_frames;
            select_sprite_entry(sprite,
                baloon_fall_frames[VIEW_DIRECTION(actor->facing)],
                0);
            return;
        }

        if (action->height_offset.parts.high >= -0x1F) {
            action->height_offset.parts.high -= 4;
            return;
        }
        action->action_phase++;
    /* fallthrough */
    case 4:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        spend_actor_mp(actor, 0x100);
        action->unk_8C.handler = update_baloon_turn_action;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->flags1C |= 0x40000;
        action->action_state_flags |= 8;
        sprite->flags = sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
    }
}
