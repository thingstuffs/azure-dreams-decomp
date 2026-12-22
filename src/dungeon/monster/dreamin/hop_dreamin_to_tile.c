#include "common.h"
#include "dungeon/monster/action_continuations.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/monster/dreamin.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"


/* Updates airborne movement, landing animation, and actor recovery when the timer expires. */
void hop_dreamin_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u16 direction_aux;
    s32 move_ticks;
    s32 origin_x;
    s32 origin_y;
    s32 height_offset;
    s32 height;
    s32 arc_ticks;
    s32 target_x;
    s16 next_tick;
    s32 actor_flags;
    u16 remaining_ticks;
    s32 phase;
    DungeonGlobalStatus *counter_base;

    phase = body->action_phase;
    switch (phase) {
    case 0:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = dreamin_hop_direction_frames;
        select_sprite_entry(
            sprite,
            dreamin_hop_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        motion->velocity_z.v = 0xFFF00000;
        body->unk_A0.value = 0;
        body->action_phase++;
    /* fallthrough */
    case 1:
        move_ticks = body->unk_A4.halves.low;
        body->height_offset.value =
            body->height_offset.value - body->unk_A0.value;
        if (move_ticks != 0) {
            target_x = sprite->tile_x << 6;
            origin_x = motion->x.w.i - 0x20;
            origin_y = motion->y.w.i - 0x20;
            motion->velocity_x.v =
                ((target_x - origin_x) << 16) /
                move_ticks;
            motion->velocity_y.v =
                (((sprite->tile_y << 6) - origin_y) << 16) /
                (s16)body->unk_A4.halves.low;
            arc_ticks = body->unk_A4.halves.low;
            motion->velocity_z.v += (arc_ticks << 15) + (arc_ticks << 13);
            body->unk_A0.value += motion->velocity_z.v;
        }
        height = body->height_offset.value;
        height_offset = body->unk_A0.value;
        next_tick = body->unk_A4.halves.low - 1;
        height += height_offset;
        body->unk_A4.halves.low = next_tick;
        body->height_offset.value = height;
        if (next_tick < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }
    /* fallthrough */
    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = dreamin_landing_direction_frames;
            select_sprite_entry(
                sprite,
                dreamin_landing_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
    }

    remaining_ticks = body->action_timer - 1;
    body->action_timer = remaining_ticks;
    if ((remaining_ticks << 16) <= 0) {
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);

        counter_base = &g_dungeon_status;
        if (counter_base->activity_counts.parts.pending_movement_count != 0) {
            counter_base->activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->unk_8C.handler = dreamin_action_continuation_address;
            on_actor_status_updated(actor);
        }
    }
}
