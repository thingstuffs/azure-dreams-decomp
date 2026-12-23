#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/golem_frames.h"
#include "common.h"
#include "dungeon/monster/golem.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"


void update_golem_charged_punch(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 state;
    u16 flags;
    u16 flags3;
    s16 timer;

    state = body->action_phase;
    switch (state) {

    case 0:
        timer = body->action_timer - 1;
        body->action_timer = timer;
        if (timer > 0) {
            return;
        }
        sprite->frameTable = golem_frame_set_4;
        select_sprite_entry(sprite,
            golem_frame_set_4[VIEW_DIRECTION(actor->facing)],
            0);
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        body->action_phase++;
        return;

    case 1:
        flags = sprite->flags;
        if (flags & SPRITE_OFFSCREEN) {
            body->action_phase = 4;
            sprite->flags |= SPRITE_ANIM_DONE;
            if (body->tail.scratch.golem.action.parts.effect_state != 2) {
                return;
            }
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }
        if (sprite->frame_index != 2) {
            return;
        }
        if (!(flags & SPRITE_ANIM_STEPPED)) {
            return;
        }
        play_sound_if_enabled(0x808);
        body->tail.scratch.golem.child = create_randomized_offset_object(body, motion, sprite);
        body->action_phase++;
        return;

    case 2:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = golem_frame_set_1;
        select_sprite_entry(sprite,
            golem_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case 3:
        flags3 = sprite->flags;
        if (flags3 & SPRITE_OFFSCREEN) {
            sprite->frameTable = golem_frame_set_1;
            select_sprite_entry(sprite,
                golem_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        if (!(flags3 & SPRITE_ANIM_DONE)) {
            return;
        }
        sprite->frameTable = golem_direction_frames;
        select_sprite_entry(sprite,
            golem_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->tail.scratch.golem.action.parts.effect_state = 0;
        actor->flags14 &= ~0x40000000;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(8));
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = update_golem_actor_behavior;
        g_dungeon_status.active_actor = 0;
        break;

    case 4:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = golem_direction_frames;
        select_sprite_entry(sprite,
            golem_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->tail.scratch.golem.action.parts.effect_state = 0;
        actor->flags14 &= ~0x40000000;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_POINTS(8));
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_callback.handler = update_golem_actor_behavior;
        g_dungeon_status.active_actor = 0;
        break;
    default:
        return;
    }
}
