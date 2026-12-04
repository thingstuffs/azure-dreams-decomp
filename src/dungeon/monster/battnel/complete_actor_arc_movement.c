#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/item.h"

#include "dungeon/data.h"

/* Advance arcing movement toward the destination tile and finalize the landing. */
void complete_actor_arc_movement(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *destination, ActorRecord *entity) {
    u16 query_output;
    s32 frames_left;
    s32 entity_flags;
    s32 phase;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        action->action_state_flags |= 8;
        motion->velocity_z.v = 0xFFEE0000;
        entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->unk_A0.value = 0;
        action->action_phase++;
    case 1:
        frames_left = action->action_timer;
        action->height_offset.value -= action->unk_A0.value;
        if (frames_left != 0) {
            {
                s32 target_x = destination->tile_x << 6;
                s32 current_x = motion->x.w.i - 0x20;

                motion->velocity_x.v = ((target_x - current_x) << 16) / frames_left;
            }
            {
                s32 target_y = destination->tile_y << 6;
                s32 current_y = motion->y.w.i - 0x20;

                motion->velocity_y.v =
                    ((target_y - current_y) << 16) / action->action_timer;
            }
            action->unk_A0.value += motion->velocity_z.v;
            motion->velocity_z.v += 0x40000;
        }

        action->height_offset.value += action->unk_A0.value;
        if (action->action_timer < 2) {
            action->height_offset.value = 0;
            action->action_state_flags &= 0xFFF7;
            entity->flags1C |= ACTOR_GROUNDED;
            action->action_phase++;
        }
    case 2:
        if (entity->flags1C & ACTOR_GROUNDED) {
            action->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, destination->tile_x, destination->tile_y);
            action->action_phase++;
        }
    }

    if (--action->action_timer <= 0) {
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, destination->tile_x, destination->tile_y);
        spend_actor_mp(entity, 4);
        advance_status_timers(entity);

        {
            DungeonGlobalStatus *global_state = &g_dungeon_status;

            if (global_state->activity_counts.parts.pending_movement_count != 0) {
                (*(u16 *)&global_state->activity_counts.parts.pending_movement_count)--;
            }
        }

        entity_flags = entity->flags1C;
        if (entity_flags & 0x2000) {
            if (entity->action_flags & ACTOR_ACTION_PENDING) {
                entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(entity_flags & 0x410)) {
            if (entity_flags & 0x20000) {

                entity->facing = get_rounded_facing_and_rounding_flag(
                    destination->tile_x, destination->tile_y,
                    reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y, &query_output);
            }
        }

        if ((check_actor_floor_trap(destination, entity) << 16) > 0) {
            action->unk_8C.address = battnel_action_resume_address;
            on_actor_status_updated(entity);
        }
    }

    return;
}
