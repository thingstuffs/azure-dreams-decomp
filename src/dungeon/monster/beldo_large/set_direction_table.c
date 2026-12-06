/* Encounter direction tables and timed effect sequences. */
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/monster/beldo_large_frames.h"

extern void beldo_large_action_resume_address(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
extern void create_targeted_ribbon_trail(ActorRecord *source, ObjectPosition *origin, SpriteFrameState *unused,
                                         ObjectPosition *target, s32 input_color_mode);

/*
 * Installs the supplied sprite table and selects its eight-way entry using the input facing
 * relative to the camera.
 */
static __inline__ void set_direction_table(SpriteFrameState *object, ActorRecord *input, u8 *table) {
    u32 direction_index;

    object->frameTable = table;
    direction_index = ((s32)(g_game_work.view.camera_rotation.parts.viewAngle + input->facing + 0x100) >> 9) & 7;
    select_sprite_entry(object, *((u8 *)((u32)direction_index + (unsigned long)table)), 0);
}

/* Advance the timed dungeon object sequence and update its direction table. */
void advance_beldo_large_pose_sequence(ActorRecord *state, ObjectPosition *work,
                   SpriteFrameState *object, ActorRecord *input) {
    u32 state_index;
    state_index = state->action_phase;
    switch (state_index) {
    case 1:
    {
        s32 mode;
        mode = state->unk_AC.parts.mode;
        switch (mode) {
        case 0:
            set_direction_table(object, input, beldo_large_frame_set_6);
            break;
        case 1:
            set_direction_table(object, input, beldo_large_frame_set_17);
            break;
        case 2:
            set_direction_table(object, input, beldo_large_frame_set_18);
            break;
        case 3:
            set_direction_table(object, input, beldo_large_frame_set_6 + 0x18);
            break;
        }
    }
        create_layered_sprite_pulse(work);
        state->action_timer = 6;
        state->action_phase = state->action_phase + 1;
        play_sound_if_enabled(0x703);
        return;

    case 2:
    {
        u16 timer;

        timer = state->action_timer - 1;
        state->action_timer = timer;
        if ((timer << 16) <= 0 || (object->flags & 0xE000))
            goto case0;
        return;
    }

    case 3:
    {
        u16 timer;
        s16 current_timer;

        timer = state->action_timer + 1;
        state->action_timer = timer;
        if ((s16)timer == 1) {
            create_targeted_ribbon_trail(state, work, object, &view_reference_entity, 0);
            current_timer = state->action_timer;
            if (current_timer == (s16)timer) {
                create_targeted_ribbon_trail(state, work, object, &view_reference_entity, current_timer);
                if (state->action_timer == current_timer)
                    create_targeted_ribbon_trail(state, work, object, &view_reference_entity, 2);
            }
        }
        if (state->action_timer == 0xB) {
            state->action_timer = 0;
            state->action_phase = state->action_phase + 1;
        }
        return;
    }

    case 4:
    {
        s32 mode;
        u8 *direction_table;
        u8 *previous_table;

        if (!(object->flags & 0xE000))
            return;
        work->velocity_z.v = 0;
        work->velocity_y.v = 0;
        work->velocity_x.v = 0;
        set_record_integer_tile_center(work, object->tile_x, object->tile_y);
        mode = state->unk_AC.parts.mode;
        switch (mode) {
        case 0:
            previous_table = object->frameTable;
            direction_table = beldo_large_frame_set_2;
            break;
        case 1:
            previous_table = object->frameTable;
            direction_table = beldo_large_frame_set_5;
            break;
        case 2:
            previous_table = object->frameTable;
            direction_table = beldo_large_frame_set_1;
            break;
        case 3:
            previous_table = object->frameTable;
            direction_table = beldo_large_frame_set_2 + 0x18;
            break;
        default:
            goto case0;
        }
        if (previous_table != direction_table) {
            set_direction_table(object, input, direction_table);
        }
        state->action_timer = 0;
        state->action_phase = state->action_phase + 1;
        return;
    }

    case 5:
    {
        u16 timer;

        timer = state->action_timer;
        state->action_timer = timer + 1;
        if ((s16)timer < 0x3C)
            return;
    }

case0:
    case 0:
        state->action_timer = 0;
        state->action_phase = state->action_phase + 1;
        return;

    case 6:
        input->target_tile_y = 0;
        input->target_tile_x = 0;
        state->unk_8C.handler = beldo_large_action_resume_address;
        g_dungeon_status.active_actor = 0;
        input->action_flags = input->action_flags & 0x7FFF;

        return;
    }
}
