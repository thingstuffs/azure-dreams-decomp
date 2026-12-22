#include "dungeon/monster/baloon_frames.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/baloon.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"



/* Advances the actor's hop animation and finishes the action when its timer expires. */
void advance_actor_hop_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    u16 facing_aux;
    s32 y_offset;
    u16 timer_value;
    s32 phase;

    phase = body->action_phase;
    switch (phase) {
    case 0:
        timer_value = body->tail.scratch.baloon.timer + 1;
        body->tail.scratch.baloon.timer = timer_value;
        if ((s16)timer_value < 2) {
            break;
        }
        sprite->frameTable = baloon_hop_frames;
        select_sprite_entry(sprite,
            baloon_hop_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        body->tail.scratch.baloon.timer = 5;
        body->unk_A4.value = 0;
        body->action_phase++;
                        /* fallthrough */
    case 1:
        body->height_offset.value -= body->unk_A4.value;
        if (body->tail.scratch.baloon.timer != 0) {
            position->velocity_x.v =
                (((sprite->tile_x << 6) -
                  ({ position->x.w.i - 0x20; })) << 16) /
                body->tail.scratch.baloon.timer;
            y_offset = position->y.w.i - 0x20;
            position->velocity_y.v =
                (((sprite->tile_y << 6) - y_offset) << 16) /
                body->tail.scratch.baloon.timer;
            body->unk_A4.value =
                (-rsin(body->tail.scratch.baloon.timer * 0x199)) << 10;
        }
        body->height_offset.value += body->unk_A4.value;
        timer_value = body->tail.scratch.baloon.timer - 1;
        body->tail.scratch.baloon.timer = timer_value;
        if ((s16)timer_value < 0) {
            body->height_offset.parts.high = -0x10;
            body->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fallthrough */
    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= 0xFFF7;
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = baloon_landing_direction_frames;
            select_sprite_entry(sprite,
                baloon_landing_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
        break;
        break;
    case 3:
        if (sprite->frameTable != baloon_default_frames) {
            sprite->frameTable = baloon_default_frames;
            select_sprite_entry(sprite,
                baloon_default_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->unk_9E = 0;
        }
        break;
    }

    timer_value = body->action_timer - 1;
    body->action_timer = timer_value;
    if (((s32)timer_value << 16) <= 0) {
        s32 actor_flags;

        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count--;
        }
        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else {
            if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                if (actor_flags & ACTOR_PLAYER_AWARE) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_aux);
                }
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->unk_8C.handler = update_baloon_turn_action;
            on_actor_status_updated(actor);
        }
    }
}
