#include "dungeon/level/tile_flags.h"
#include "dungeon/player/held_item_kind_data.h"
#include "common.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "engine/graphics.h"
#include "dungeon/actor/effect.h"
#include "dungeon/item.h"
#include "dungeon/globals.h"
#include "dungeon/player/object.h"

s32 check_movement_clearance_and_height(u32 move_flags, SpriteFrameState *sprite, ActorRecord *actor, s16 height_offset);

/* Updates actor state and animation when the position checks succeed. */
void try_begin_put_down_carried_object(ActorRecord *state, ObjectPosition *target, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 can_put_down;
    s16 probe_a;
    s16 probe_b;
    s16 probe_c;
    s32 direction_offset;

    can_put_down = 0;
    if (held_item_kind_alias == 0x13) {
        s32 animate_result = check_movement_clearance_and_height(actor->facing, sprite, actor, 0x20);
        animate_result <<= 0x10;
        can_put_down = animate_result > 0;
    } else if ((check_layer_offset_height(((u16)target->x.w.i), ((u16)target->y.w.i), actor->ground_height, actor->facing) << 0x10) == 0) {
        direction_offset = ((u16) actor->facing >> 8) & 0xE;
        if ((find_valid_floor_item_position((s16) (sprite->tile_x + dir_step_x[direction_offset >> 1]),
            (s16) (sprite->tile_y + dir_step_y[direction_offset >> 1]), actor->ground_height,
            &probe_a, &probe_b, &probe_c) << 0x10) != 0) {
            can_put_down = 1;
        }
    }
    if (can_put_down != 0) {
        state->action_id = 0x1F;
        state->action_phase = 0;
        state->unk_8C.handler = 0;
        sprite->frameTable = player_put_down_frames;
        set_sprite_animation_frame(sprite, player_put_down_frames[(((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)) >> 9) & 7], 0, 1);
        g_dungeon_status.activity_counts.parts.pending_action_count = g_dungeon_status.activity_counts.parts.pending_action_count + 1;
        append_packed_action_record(actor, 0x28, 0, 0);
    }
}
