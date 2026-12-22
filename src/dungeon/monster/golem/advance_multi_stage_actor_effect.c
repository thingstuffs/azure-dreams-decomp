#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/golem_frames.h"
#include "common.h"
#include "dungeon/monster/golem.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/actor_action_flags.h"


void advance_multi_stage_actor_effect(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *incoming_actor)
{
        /* state_work is a local copy of body to match the original. */
    ActorRecord *state_work = body;
    ObjectPosition *entity = motion;
    SpriteFrameState *object = sprite;
    ActorRecord *actor = incoming_actor;
    u8 state;
    u16 flags;
    u16 flags3;
    u16 timer;

    state = state_work->action_phase;
    switch (state) {

    case 0:
        timer = state_work->action_timer - 1;
        state_work->action_timer = timer;
        if ((s16)timer > 0) {
            return;
        }
        object->frameTable = golem_frame_set_4;
        select_sprite_entry(object,
            golem_frame_set_4[VIEW_DIRECTION(actor->facing)],
            0);
        entity->velocity_z.v = 0;
        entity->velocity_y.v = 0;
        entity->velocity_x.v = 0;
        state_work->action_phase++;
        return;

    case 1:
        flags = object->flags;
        if (flags & SPRITE_OFFSCREEN) {
            state_work->action_phase = 4;
            object->flags |= SPRITE_ANIM_DONE;
            if (state_work->tail.scratch.golem.action.parts.effect_state != 2) {
                return;
            }
            resolve_attack_damage_and_effects(actor, object, actor->facing, 1);
            return;
        }
        if (object->frame_index != 2) {
            return;
        }
        if (!(flags & SPRITE_ANIM_STEPPED)) {
            return;
        }
        play_sound_if_enabled(0x808);
        state_work->tail.scratch.golem.child = create_randomized_offset_object(state_work, entity, object);
        state_work->action_phase++;
        return;

    case 2:
        if (!(object->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        object->frameTable = golem_frame_set_1;
        select_sprite_entry(object,
            golem_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        object->flags |= SPRITE_ANIM_PAUSED;
        state_work->action_phase++;
        return;

    case 3:
        flags3 = object->flags;
        if (flags3 & SPRITE_OFFSCREEN) {
            object->frameTable = golem_frame_set_1;
            select_sprite_entry(object,
                golem_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
            object->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        if (!(flags3 & SPRITE_ANIM_DONE)) {
            return;
        }
        object->frameTable = golem_direction_frames;
        select_sprite_entry(object,
            golem_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        state_work->tail.scratch.golem.action.parts.effect_state = 0;
        actor->flags14 &= ~0x40000000;
        entity->velocity_z.v = 0;
        entity->velocity_y.v = 0;
        entity->velocity_x.v = 0;
        set_record_integer_tile_center(entity, object->tile_x, object->tile_y);
        spend_actor_mp(actor, 0x800);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        state_work->action_callback.handler = update_golem_actor_behavior;
        g_dungeon_status.active_actor = 0;
        break;

    case 4:
        if (!(object->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        object->frameTable = golem_direction_frames;
        select_sprite_entry(object,
            golem_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        state_work->tail.scratch.golem.action.parts.effect_state = 0;
        actor->flags14 &= ~0x40000000;
        entity->velocity_z.v = 0;
        entity->velocity_y.v = 0;
        entity->velocity_x.v = 0;
        set_record_integer_tile_center(entity, object->tile_x, object->tile_y);
        spend_actor_mp(actor, 0x800);
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        state_work->action_callback.handler = update_golem_actor_behavior;
        g_dungeon_status.active_actor = 0;
        break;
    default:
        return;
    }
}
