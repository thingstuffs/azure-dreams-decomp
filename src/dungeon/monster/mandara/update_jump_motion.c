#include "shared/actor_status_flags.h"
#include "dungeon/monster/mandara.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "dungeon/item.h"

typedef struct S_80047784 S_80047784;


struct SpriteFrameState;

#include "dungeon/actor/spend_actor_mp_api.h"

extern u8 mandara_hop_direction_frames[];
extern u8 mandara_landing_direction_frames[];

/* Updates jump motion and animation, then completes the landing. */
void update_mandara_jump_to_tile(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *unit, ActorRecord *actor) {
    u16 distance;
    s32 frames_left;
    s16 next_timer;
    s32 actor_flags;
    s32 state;

    state = action->action_phase;
    switch (state) {
    case 0:
        if (!(unit->flags & 0x6000)) {
            break;
        }
        (unit->frameTable) = mandara_hop_direction_frames;
        select_sprite_entry(
            unit,
            mandara_hop_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        action->action_state_flags |= 8;
        motion->velocity_z.v = 0xFFEE0000;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->unk_A0.value = 0;
        action->action_phase++;

    case 1:
        frames_left = action->action_timer;
        action->unk_90.value -= action->unk_A0.value;
        if (frames_left != 0) {
            {
                s32 target_x = unit->tile_x << 6;
                s32 current_x = motion->x.w.i - 0x20;

                motion->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            }
            {
                s32 target_y = unit->tile_y << 6;
                s32 current_y = motion->y.w.i - 0x20;

                motion->velocity_y.v = ((target_y - current_y) << 16) /
                    action->action_timer;
            }
            action->unk_A0.value += motion->velocity_z.v;
            motion->velocity_z.v += 0x40000;
        }
        action->unk_90.value += action->unk_A0.value;
        if (action->action_timer < 2) {
            action->unk_90.value = 0;
            action->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            action->action_phase++;
        }

    case 2:
        if ((actor->flags1C) & ACTOR_GROUNDED) {
            action->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, unit->tile_x, unit->tile_y);
            (unit->frameTable) = mandara_landing_direction_frames;
            select_sprite_entry(
                unit,
                mandara_landing_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                0);
            action->action_phase++;
        }
    default:
        break;
    }

    next_timer = action->action_timer - 1;
    action->action_timer = next_timer;
    if ((next_timer << 16) <= 0) {
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, unit->tile_x, unit->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        {

            if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
                g_dungeon_status.activity_counts.parts.pending_movement_count--;
            }
        }

        actor_flags = (actor->flags1C);
        if (actor_flags & 0x2000) {
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & 0x410)) {
            if (actor_flags & 0x20000) {

                actor->facing = get_rounded_facing_and_rounding_flag(
                    unit->tile_x, unit->tile_y,
                    reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y, &distance);
            }
        }

        if ((check_actor_floor_trap(unit, actor) << 16) > 0) {
            action->unk_8C.handler = update_mandara_behavior;
            on_actor_status_updated(actor);
        }
    }
}
