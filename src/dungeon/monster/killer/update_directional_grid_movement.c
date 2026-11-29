#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/killer.h"

extern u8 killer_action_resume_address;
extern u8 killer_defeat_direction_frames[];

/* Updates directional movement, then stops or returns the entity to its grid position. */
void update_directional_grid_movement(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *entity, ActorRecord *source) {
    s16 timer;
    s32 current_x;
    s32 current_y;
    s32 target_x;
    s32 tracked_addr;

    switch (action->action_phase) {
    case 0:
        apply_clamped_actor_value_delta(source);
        motion->velocity_x.v =
            -dir_step_x[(source->movement_facing >> 9) & 7] << 15;
        motion->velocity_y.v =
            -dir_step_y[(source->movement_facing >> 9) & 7] << 15;
        action->action_phase++;

        if (source->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, entity, killer_defeat_direction_frames);
            return;
        }
        if (entity->flags & 0x8000) {
            action->action_timer = 0;
            action->action_phase = 2;
            return;
        }
        if (source->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        action->action_timer = timer;
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case 1:
        motion->velocity_x.v +=
            dir_step_x[(source->movement_facing >> 9) & 7] << 14;
        {
            s16 table_offset;
            u8 *y_table;

            table_offset = (source->movement_facing >> 8) & 0xE;
            y_table = (u8 *)dir_step_y;
            motion->velocity_y.v +=
                *(s16 *)(y_table + table_offset) << 14;
        }
        if (action->action_timer > 0) {
            action->action_timer = action->action_timer - 1;
        } else if (entity->flags & 0x6000) {
            action->action_timer = 0;
        }
        if (action->action_timer != 0) {
            return;
        }
        if (source->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, entity, killer_defeat_direction_frames);
            return;
        }
        action->action_timer = 8;
        action->action_phase++;
        return;

    case 2:
        if (action->action_timer != 0) {
            target_x = entity->tile_x << 6;
            current_x = motion->x.w.i - 0x20;
            current_y = motion->y.w.i - 0x20;
            motion->velocity_x.v =
                ((target_x - current_x) << 15) /
                action->action_timer;
            motion->velocity_y.v =
                (((entity->tile_y << 6) - current_y) << 15) /
                action->action_timer;
        }
        timer = action->action_timer - 1;
        action->action_timer = timer;
        if ((s32)(timer << 16) > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, entity->tile_x, entity->tile_y);

        tracked_addr = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_addr == (s32)((u8 *)source - 0x20)) {
            g_dungeon_status.pending_display_owner = tracked_addr & 0x7FFFFFFF;
        }
        action->unk_8C.address = &killer_action_resume_address;
        return;

    default:
        return;
    }
}
